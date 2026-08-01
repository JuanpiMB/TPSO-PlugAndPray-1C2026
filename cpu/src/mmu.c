#include <headers/mmu.h>


int tam_max_segmento;

static t_list* memory_sticks = NULL;// en orden de conexión; índice == id
static pthread_mutex_t mutex_memory_sticks = PTHREAD_MUTEX_INITIALIZER;
static int siguiente_indice_stick = 0;
static pthread_mutex_t mutex_indice_stick = PTHREAD_MUTEX_INITIALIZER;

void inicializar_memory_sticks() {
    memory_sticks = list_create();
}

void conectar_siguiente_memory_stick(int tam) {
    pthread_mutex_lock(&mutex_indice_stick);
    int indice = siguiente_indice_stick;

    if (indice >= list_size(configuracion->ip_memory_sticks)) {
        log_error(logger, "Kernel Memory avisó una stick #%d, pero cpu.config solo tiene %d configuradas",
                  indice, list_size(configuracion->ip_memory_sticks));
        pthread_mutex_unlock(&mutex_indice_stick);
        return;
    }

    siguiente_indice_stick++;
    pthread_mutex_unlock(&mutex_indice_stick);

    char* ip = list_get(configuracion->ip_memory_sticks, indice);
    char* puerto = list_get(configuracion->puerto_memory_sticks, indice);

    t_memory_stick* nueva = conectarse_a_memory_stick(ip, puerto);
    if (nueva == NULL) {
        log_error(logger, "No se pudo conectar a la Memory Stick #%d (%s:%s)", indice, ip, puerto);
        return;
    }
    nueva->id = indice;
    nueva->tam = (uint32_t) tam;

    if (!generar_hilo_memory_stick((void*) nueva)) {
        // generar_hilo_memory_stick ya liberó `nueva` si falló; no la agregamos a la lista
        log_error(logger, "No se pudo iniciar el hilo de escucha para la Memory Stick #%d", indice);
        return;
    }

    pthread_mutex_lock(&mutex_memory_sticks);
    list_add(memory_sticks, nueva);
    pthread_mutex_unlock(&mutex_memory_sticks);

    log_info(logger, "Memory Stick #%d conectada (%s:%s), tamaño=%d", indice, ip, puerto, tam);
}

t_memory_stick* obtener_memory_stick(int indice) {
    pthread_mutex_lock(&mutex_memory_sticks);
    t_memory_stick* stick = list_get(memory_sticks, indice);
    pthread_mutex_unlock(&mutex_memory_sticks);
    return stick;
}

bool leer_memoria_logica(uint32_t dir_logica, uint32_t tamano, void *buffer_destino){
    uint32_t num_segmento;
    uint32_t desplazamiento;
    traducir_direccion(dir_logica, &num_segmento, &desplazamiento);

    uint32_t dir_fisica;

    if(!pedir_traduccion(pcb_en_ejecucion->pid, num_segmento, desplazamiento, tamano, &dir_fisica)){
        log_error(logger, "SEG_FAULT: segmento %u, desplazamiento %u, tamano %u", num_segmento, desplazamiento, tamano);
        motivo_desalojo = MOTIVO_SEG_FAULT;
        desalojar_cpu = true;
        return false;
    }

    uint8_t* datos_leidos = (uint8_t*) buffer_destino;

    bool lectura_anterior = true;

    while(tamano > 0 && lectura_anterior){
        uint32_t num_stick;
        uint32_t stick_offset;
        if (!descomposicion_dir_fisica(dir_fisica, &num_stick, &stick_offset)){
            log_error(logger, "Error al encontrar el stick numero %d de memoria para la dirección física %d", num_stick, dir_fisica);
            return false;
        }

        uint32_t espacio_disponible = obtener_memory_stick(num_stick)->tam - stick_offset;;
        uint32_t tam_a_leer;
        if (espacio_disponible >= tamano) tam_a_leer = tamano;
        if (espacio_disponible < tamano) tam_a_leer = espacio_disponible;

        destino_lectura_compartido = datos_leidos;
        pedir_lectura(num_stick, stick_offset, tam_a_leer);
        sem_wait(&lectura_devuelta);
        lectura_anterior = resultado_lectura_memoria;
        if (lectura_anterior) log_info(logger, "MMU: leeria %u bytes en stick %d, offset %u", tam_a_leer, num_stick, stick_offset);
        if (!lectura_anterior) log_error(logger, "MMU: error leyendo %u bytes en stick %d, offset %u", tam_a_leer, num_stick, stick_offset);
        
        dir_fisica += tam_a_leer;
        datos_leidos += tam_a_leer;
        tamano -= tam_a_leer;
    }
    return lectura_anterior;
}

bool escribir_memoria_logica(uint32_t dir_logica, void *datos, uint32_t tamano){
    uint32_t num_segmento;
    uint32_t desplazamiento;
    traducir_direccion(dir_logica, &num_segmento, &desplazamiento);

    uint32_t dir_fisica;

    if (!pedir_traduccion(pcb_en_ejecucion->pid, num_segmento, desplazamiento, tamano, &dir_fisica)){
        log_error(logger, "SEG_FAULT: segmento %u, desplazamiento %u, tamano %u", num_segmento, desplazamiento, tamano);
        motivo_desalojo = MOTIVO_SEG_FAULT;
        desalojar_cpu = true;
        return false;
    }

    uint8_t* datos_restantes = (uint8_t*) datos;

    bool escritura_anterior = true;

    while(tamano > 0 && escritura_anterior){
        uint32_t num_stick;
        uint32_t stick_offset;
        if (!descomposicion_dir_fisica(dir_fisica, &num_stick, &stick_offset)){
            log_error(logger, "Error al encontrar el stick numero %d de memoria para la dirección física %d", num_stick, dir_fisica);
            return false;
        }

        uint32_t espacio_disponible = obtener_memory_stick(num_stick)->tam - stick_offset;
        uint32_t tam_a_escribir;
        if (espacio_disponible >= tamano) tam_a_escribir = tamano;
        if (espacio_disponible < tamano) tam_a_escribir = espacio_disponible;

        enviar_datos_a_memory_stick(num_stick, datos_restantes, stick_offset, tam_a_escribir);
        sem_wait(&escritura_devuelta);
        escritura_anterior = resultado_escritura_memoria;
        if (escritura_anterior) log_info(logger, "MMU: escribio %u bytes en stick %d, offset %u", tam_a_escribir, num_stick, stick_offset);
        if (!escritura_anterior) log_error(logger, "MMU: error escribiendo %u bytes en stick %d, offset %u", tam_a_escribir, num_stick, stick_offset);

        dir_fisica += tam_a_escribir;
        datos_restantes += tam_a_escribir;
        tamano -= tam_a_escribir;
    }
    return escritura_anterior;
}

void traducir_direccion(uint32_t dir_logica, uint32_t *num_segmento, uint32_t *desplazamiento_segmento){
    *num_segmento = dir_logica / tam_max_segmento;
    *desplazamiento_segmento = dir_logica % tam_max_segmento;
}

bool descomposicion_dir_fisica(uint32_t dir_fisica, uint32_t* num_stick, uint32_t* desplazamiento){
    uint32_t resto = dir_fisica;
    pthread_mutex_lock(&mutex_memory_sticks);
    int cant = list_size(memory_sticks);
    for (int i = 0; i < cant; i++)
    {
        t_memory_stick* stick = list_get(memory_sticks, i);
        if (resto < stick->tam)
        {
            *num_stick = i;
            *desplazamiento = resto;
            pthread_mutex_unlock(&mutex_memory_sticks);
            return true;
        }
        resto -= stick->tam;
    }
    pthread_mutex_unlock(&mutex_memory_sticks);
    return false;
}

void enviar_datos_a_memory_stick(uint32_t num_stick, uint8_t *datos_a_escribir, uint32_t dir_fisica, uint32_t tam_a_escribir){
    int codigo_operacion = ESCRIBIR_EN_MEMORIA;
    TipoDato tipo_int = INT;
    TipoDato tipo_uint32 = UINT32;
    TipoDato tipo_buffer = RAW_BUFFER;

    t_raw_buffer buffer;
    buffer.buffer = datos_a_escribir;
    buffer.tam = tam_a_escribir;

    t_list* datos = list_create();
    t_list* tipos = list_create();

    //orden: [codigo operacion, direccion fisica, buffer]
    list_add(datos, &codigo_operacion);
    list_add(datos, &dir_fisica);
    list_add(datos, &buffer);
    list_add(datos, &tam_a_escribir);

    list_add(tipos, &tipo_int);
    list_add(tipos, &tipo_uint32);
    list_add(tipos, &tipo_buffer);
    list_add(tipos, &tipo_uint32);

    enviar_paquete(obtener_memory_stick(num_stick)->socket, logger, datos, tipos);
    
    list_destroy(datos);
    list_destroy(tipos);    
}

void pedir_lectura(uint32_t num_stick, uint32_t stick_offset, uint32_t cant_lectura){
    int codigo_operacion = LEER_DE_MEMORIA_CPU;
    TipoDato tipo_int = INT;
    TipoDato tipo_uint32 = UINT32;
    t_list* datos = list_create();
    t_list* tipos = list_create();

    list_add(datos, &codigo_operacion);
    list_add(datos, &stick_offset);
    list_add(datos, &cant_lectura);

    list_add(tipos, &tipo_int);
    list_add(tipos, &tipo_uint32);
    list_add(tipos, &tipo_uint32);

    enviar_paquete(obtener_memory_stick(num_stick)->socket, logger, datos, tipos);

    list_destroy(datos);
    list_destroy(tipos);
}

bool pedir_traduccion(int pid, uint32_t num_segmento, uint32_t desplazamiento, uint32_t tamano, uint32_t* dir_fisica_resultado){
    int codigo_operacion = PEDIDO_DATOS_SEGMENTO;
    TipoDato tipo_int = INT;
    TipoDato tipo_uint32 = UINT32;
    t_list* datos = list_create();
    t_list* tipos = list_create();

    list_add(datos, &codigo_operacion);
    list_add(datos, &pid);
    list_add(datos, &num_segmento);
    list_add(datos, &desplazamiento);
    list_add(datos, &tamano);

    list_add(tipos, &tipo_int);
    list_add(tipos, &tipo_int);
    list_add(tipos, &tipo_uint32);
    list_add(tipos, &tipo_uint32);
    list_add(tipos, &tipo_uint32);

    enviar_paquete(kernel_memory->socket, logger, datos, tipos);

    list_destroy(datos);
    list_destroy(tipos);

    sem_wait(&traduccion_devuelta);
    if (!resultado_traduccion_memoria) return false;  // Kernel Memory avisó SEG_FAULT
    *dir_fisica_resultado = dirfisica_resultado_compartido;
    return true;
}