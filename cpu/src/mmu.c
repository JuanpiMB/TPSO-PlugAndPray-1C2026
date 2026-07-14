#include <headers/mmu.h>

// int tam_max_segmento;

// En mmu.c — datos de mentira, estructura de verdad:
t_list* tabla_segmentos_local;        // la poblará guardar_contexto; HOY la puebla el test
uint32_t tam_sticks[] = {16, 32, 16}; // lo poblará el contrato con Memory; HOY hardcodeado
int cant_sticks = 3;
int tam_max_segmento = 16; // lo poblará INFO_MEMORIA; HOY fijo

bool leer_memoria(uint32_t dir_logica, uint32_t tamano, void *buffer_destino){
    return false;
}

bool escribir_memoria(uint32_t dir_logica, void *datos, uint32_t tamano){
    return false;
}

void traducir_direccion(uint32_t dir_logica, uint32_t *num_segmento, uint32_t *desplazamiento_segmento){
    *num_segmento = dir_logica / tam_max_segmento;
    *desplazamiento_segmento = dir_logica % tam_max_segmento;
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

bool validar_acceso(uint32_t desplazamiento, uint32_t tamano, uint32_t limite){
    return (desplazamiento + tamano) <= limite;
}

bool acceso_cruzado_sticks(uint32_t dir_fisica, uint32_t tamano){
    int stick_inicio;
    int stick_fin;
    uint32_t desplazamiento;
    descomposicion_dir_fisica(dir_fisica, &stick_inicio, &desplazamiento);
    descomposicion_dir_fisica(dir_fisica + tamano - 1, &stick_fin, &desplazamiento); // dir_fisica + tamaño -1 nos ubicaria en el proximo stick
    return stick_inicio != stick_fin;
}