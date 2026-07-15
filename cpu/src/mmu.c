#include <headers/mmu.h>

// int tam_max_segmento;

// En mmu.c — datos de mentira, estructura de verdad:
t_list* tabla_segmentos_local;        // la poblará guardar_contexto; HOY la puebla el test
uint32_t tam_sticks[] = {16, 32, 16}; // lo poblará el contrato con Memory; HOY hardcodeado
int cant_sticks = 3;
int tam_max_segmento = 16; // lo poblará INFO_MEMORIA; HOY fijo

bool leer_memoria(uint32_t dir_logica, uint32_t tamano, void *buffer_destino){
    uint32_t num_segmento;
    uint32_t desplazamiento;
    traducir_direccion(dir_logica, &num_segmento, &desplazamiento);
    uint32_t dir_base;
    uint32_t limite;

    if (!obtener_base_y_limite(num_segmento, &dir_base, &limite) ||
        !validar_acceso_segmento(desplazamiento, tamano, limite)) {
        log_error(logger, "SEG_FAULT: segmento %u, desplazamiento %u, tamano %u", num_segmento, desplazamiento, tamano);
        motivo_desalojo = MOTIVO_SEG_FAULT;
        desalojar_cpu = true;
        return false;
    }

    uint32_t dir_fisica;
    dir_fisica = obtener_direccion_fisica(dir_base, desplazamiento);
    uint8_t* datos_leidos = (uint8_t*) buffer_destino;

    while(tamano > 0){
        int num_stick;
        uint32_t stick_offset;
        if (!descomposicion_dir_fisica(dir_fisica, &num_stick, &stick_offset)){
            log_error(logger, "Error al encontrar el stick numero %d de memoria para la dirección física %d", num_stick, dir_fisica);
            return false;
        }

        uint32_t espacio_disponible = tam_sticks[num_stick] - stick_offset;
        uint32_t tam_a_leer;
        if (espacio_disponible >= tamano) tam_a_leer = tamano;
        if (espacio_disponible < tamano) tam_a_leer = espacio_disponible;

        //Envio de los datos leidos al buffer destino
        // TODO contrato con stick: pedir tam_a_leer bytes al stick num_stick desde stick_offset,
        //      esperar la respuesta, y copiar los bytes recibidos a datos_leidos:
        //      memcpy(datos_leidos, bytes_recibidos, tam_a_leer);
        log_info(logger, "MMU: leeria %u bytes en stick %d, offset %u", tam_a_leer, num_stick, stick_offset);
        dir_fisica += tam_a_leer;
        datos_leidos += tam_a_leer;
        tamano -= tam_a_leer;
    }
    return true;
}

bool escribir_memoria(uint32_t dir_logica, void *datos, uint32_t tamano){
    uint32_t num_segmento;
    uint32_t desplazamiento;
    traducir_direccion(dir_logica, &num_segmento, &desplazamiento);
    uint32_t dir_base;
    uint32_t limite;

    if (!obtener_base_y_limite(num_segmento, &dir_base, &limite) ||
        !validar_acceso_segmento(desplazamiento, tamano, limite)) {
        log_error(logger, "SEG_FAULT: segmento %u, desplazamiento %u, tamano %u", num_segmento, desplazamiento, tamano);
        motivo_desalojo = MOTIVO_SEG_FAULT;
        desalojar_cpu = true;
        return false;
    }

    uint32_t dir_fisica;
    dir_fisica = obtener_direccion_fisica(dir_base, desplazamiento);
    uint8_t* datos_restantes = (uint8_t*) datos;

    while(tamano > 0){
        int num_stick;
        uint32_t stick_offset;
        if (!descomposicion_dir_fisica(dir_fisica, &num_stick, &stick_offset)){
            log_error(logger, "Error al encontrar el stick numero %d de memoria para la dirección física %d", num_stick, dir_fisica);
            return false;
        }

        uint32_t espacio_disponible = tam_sticks[num_stick] - stick_offset;
        uint32_t tam_a_escribir;
        if (espacio_disponible >= tamano) tam_a_escribir = tamano;
        if (espacio_disponible < tamano) tam_a_escribir = espacio_disponible;

        //char* datos_a_enviar = malloc(tam_a_escribir);
        //memcpy(datos_a_enviar, datos_restantes, tam_a_escribir);
        //enviar_dato_a_memory_stick(memory_stick->socket, datos_a_enviar, dir_fisica);
        //free(datos_a_enviar);
        log_info(logger, "MMU: escribiria %u bytes en stick %d, offset %u", tam_a_escribir, num_stick, stick_offset);
        dir_fisica += tam_a_escribir;
        datos_restantes += tam_a_escribir;
        tamano -= tam_a_escribir;
    }
    return true;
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

bool descomposicion_dir_fisica(uint32_t dir_fisica, int* num_stick, uint32_t* desplazamiento){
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

void enviar_dato_a_memory_stick(int socket, Paquete* paquete,int dir_fisica){
    
}