#include <headers/mmu.h>


// int tam_max_segmento;

// En mmu.c — datos de mentira, estructura de verdad:
t_list* tabla_segmentos_local;        // la poblará guardar_contexto; HOY la puebla el test
uint32_t tam_sticks[] = {16, 32, 16}; // lo poblará el contrato con Memory; HOY hardcodeado
int cant_sticks = 3;
int tam_max_segmento = 16; // lo poblará INFO_MEMORIA; HOY fijo

bool leer_memoria_logica(uint32_t dir_logica, uint32_t tamano, void *buffer_destino){
    uint32_t num_segmento;
    uint32_t desplazamiento;
    traducir_direccion(dir_logica, &num_segmento, &desplazamiento);
    //uint32_t dir_base;
    //uint32_t limite;

    /*if (!obtener_base_y_limite(num_segmento, &dir_base, &limite) ||
        !validar_acceso_segmento(desplazamiento, tamano, limite)) {
        log_error(logger, "SEG_FAULT: segmento %u, desplazamiento %u, tamano %u", num_segmento, desplazamiento, tamano);
        motivo_desalojo = MOTIVO_SEG_FAULT;
        desalojar_cpu = true;
        return false;
    }*/

    uint32_t dir_fisica;

    if(!pedir_traduccion(pcb_en_ejecucion->pid, num_segmento, desplazamiento, tamano, &dir_fisica)){
        log_error(logger, "SEG_FAULT: segmento %u, desplazamiento %u, tamano %u", num_segmento, desplazamiento, tamano);
        motivo_desalojo = MOTIVO_SEG_FAULT;
        desalojar_cpu = true;
        return false;
    }

    //dir_fisica = obtener_direccion_fisica(dir_base, desplazamiento);
    uint8_t* datos_leidos = (uint8_t*) buffer_destino;

    bool lectura_anterior = true;

    while(tamano > 0 && lectura_anterior){
        uint32_t num_stick;
        uint32_t stick_offset;
        if (!descomposicion_dir_fisica(dir_fisica, &num_stick, &stick_offset)){
            log_error(logger, "Error al encontrar el stick numero %d de memoria para la dirección física %d", num_stick, dir_fisica);
            return false;
        }

        uint32_t espacio_disponible = tam_sticks[num_stick] - stick_offset;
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
    //uint32_t dir_base;
    //uint32_t limite;

    /*if (!obtener_base_y_limite(num_segmento, &dir_base, &limite) ||
        !validar_acceso_segmento(desplazamiento, tamano, limite)) {
        log_error(logger, "SEG_FAULT: segmento %u, desplazamiento %u, tamano %u", num_segmento, desplazamiento, tamano);
        motivo_desalojo = MOTIVO_SEG_FAULT;
        desalojar_cpu = true;
        return false;
    }*/

    uint32_t dir_fisica;

    if (!pedir_traduccion(pcb_en_ejecucion->pid, num_segmento, desplazamiento, tamano, &dir_fisica)){
        log_error(logger, "SEG_FAULT: segmento %u, desplazamiento %u, tamano %u", num_segmento, desplazamiento, tamano);
        motivo_desalojo = MOTIVO_SEG_FAULT;
        desalojar_cpu = true;
        return false;
    }

    //dir_fisica = obtener_direccion_fisica(dir_base, desplazamiento);
    uint8_t* datos_restantes = (uint8_t*) datos;

    bool escritura_anterior = true;

    while(tamano > 0 && escritura_anterior){
        uint32_t num_stick;
        uint32_t stick_offset;
        if (!descomposicion_dir_fisica(dir_fisica, &num_stick, &stick_offset)){
            log_error(logger, "Error al encontrar el stick numero %d de memoria para la dirección física %d", num_stick, dir_fisica);
            return false;
        }

        uint32_t espacio_disponible = tam_sticks[num_stick] - stick_offset;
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

uint32_t obtener_direccion_fisica(uint32_t dir_base, uint32_t desplazamiento){
    return dir_base + desplazamiento;
}

bool obtener_base_y_limite(uint32_t num_segmento, uint32_t *dir_base, uint32_t *limite){
    bool _es_segmento(void* ptr){
        t_segmento* segmento = (t_segmento*) ptr;
        return segmento->id == num_segmento;
    }
    
    t_segmento* segmento = list_find(tabla_segmentos_local, _es_segmento);
    if (segmento == NULL)return false;

    *dir_base = segmento->inicio;
    *limite = segmento->tam;
    return true;
    // obtener la base y limite del segmento
}

bool descomposicion_dir_fisica(uint32_t dir_fisica, uint32_t* num_stick, uint32_t* desplazamiento){
    uint32_t resto = dir_fisica; // lo que hay que buscar
    for (int i = 0; i < cant_sticks; i++)
    {
        if (resto < tam_sticks[i])//se calcula con los tamaños al no tener guardado en ningun lugar el inicio y final de cada stick
        {
            *num_stick = i;
            *desplazamiento = resto;
            return true;
        }
        resto -= tam_sticks[i];
    }
    return false;
}

bool validar_acceso_segmento(uint32_t desplazamiento, uint32_t tamano, uint32_t limite){
    return (desplazamiento + tamano) <= limite;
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

    list_add(tipos, &tipo_int);
    list_add(tipos, &tipo_uint32);
    list_add(tipos, &tipo_buffer);

    enviar_paquete(memory_stick[num_stick]->socket, logger, datos, tipos);
    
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

    enviar_paquete(memory_stick[num_stick]->socket, logger, datos, tipos);

    list_destroy(datos);
    list_destroy(tipos);
}

bool pedir_traduccion(int pid, uint32_t num_segmento, uint32_t desplazamiento, uint32_t tamano, uint32_t* dir_fisica_resultado){
    int codigo_operacion = PEDIR_TRADUCCION;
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