#include <headers/memoria.h>

int tam_maximo_memoria (){
    int tam_max = 0;
    list_fold(lista_sticks, &tam_max, _sum_tam);
    return tam_max;
}

void* _sum_tam(void* tam_act, void* ptr){
    t_memory_stick* stick = (t_memory_stick*) ptr;
    *(int*)tam_act += stick->tam;
    return tam_act;
}

void inicializar_segmento_memoria(){
    t_segmentos_memoria* segmento = malloc(sizeof(t_segmentos_memoria));
    segmento->tam = tam_maximo_memoria();
    segmento->libre = true;
    list_add(lista_segmentos_memoria, segmento);
}

int ocupar_segmento_libre(t_segmentos_memoria* segmento, int tam){
    t_segmentos_memoria* nuevo_segmento = malloc(sizeof(t_segmentos_memoria));
    nuevo_segmento->tam = tam;
    nuevo_segmento->libre = false;
    int index_segmento = conseguir_index_elemento_lista(lista_segmentos_memoria, segmento);
    list_add_in_index(lista_segmentos_memoria, index_segmento, nuevo_segmento);
    segmento->tam -= tam;
    if (segmento->tam == 0){
        list_remove_element(lista_segmentos_memoria, segmento);
        free(segmento);
    }
    return obtener_inicio_segmento(nuevo_segmento);
}

int conseguir_index_elemento_lista(t_list* lista, void* elem){
    for (int i = 0; i < list_size(lista); i++){
        if (list_get(lista, i) == elem){
            return i;
        }
    }
    return -1;
}

int asignar_segmento(int tam){
    t_list* segmentos_libres = list_filter(lista_segmentos_memoria, _es_segmento_libre);
    t_segmentos_memoria* segmento_asignable;
    switch(configuracion->allocation_strategy){
        case BEST_FIT:
            list_sort(segmentos_libres, _menor_tam);
            break;
        case WORST_FIT:
            list_sort(segmentos_libres, _mayor_tam);
            break;
        default:
            return -1;   
    }
    segmento_asignable = encontrar_segmento_asignable(tam, segmentos_libres);
    if (segmento_asignable == NULL){
        log_error(logger, "No se encontró un segmento asignable para el tamaño solicitado: %d", tam);
        return -1;
    }
    return ocupar_segmento_libre(segmento_asignable, tam);
}

int obtener_inicio_segmento(t_segmentos_memoria* segmento){
    int inicio = 0;
    for (int i = 0; i < list_size(lista_segmentos_memoria); i++){
        t_segmentos_memoria* segmento_actual = list_get(lista_segmentos_memoria, i);
        if (segmento_actual == segmento){
            return inicio;
        }
        inicio += segmento_actual->tam;
    }
    return -1;
}

bool _es_segmento_libre(void* ptr){
    t_segmentos_memoria* segmento = (t_segmentos_memoria*) ptr;
    return segmento->libre;
}

bool _menor_tam(void* ptr1, void* ptr2){
    t_segmentos_memoria* segmento1 = (t_segmentos_memoria*) ptr1;
    t_segmentos_memoria* segmento2 = (t_segmentos_memoria*) ptr2;
    return segmento1->tam < segmento2->tam;
}

bool _mayor_tam(void* ptr1, void* ptr2){
    t_segmentos_memoria* segmento1 = (t_segmentos_memoria*) ptr1;
    t_segmentos_memoria* segmento2 = (t_segmentos_memoria*) ptr2;
    return segmento1->tam > segmento2->tam;
}

t_segmentos_memoria* encontrar_segmento_asignable(int tam, t_list* lista_segmentos_memoria_filtrada){
    bool _es_segmento_asignable(void* ptr){
        t_segmentos_memoria* segmento = (t_segmentos_memoria*) ptr;
        return segmento->tam >= tam;
    }
    return list_find(lista_segmentos_memoria_filtrada, _es_segmento_asignable);
}

void crear_tabla_segmentos(int pid){
    t_tabla_segmentos* tabla = malloc(sizeof(t_tabla_segmentos));
    tabla->pid = pid;
    tabla->segmentos = list_create();
    list_add(lista_tablas_segmentos, tabla);
}

t_tabla_segmentos* obtener_tabla_segmentos(int pid){
    bool _es_pid(void* ptr){
        t_tabla_segmentos* tabla = (t_tabla_segmentos*) ptr;
        return tabla->pid == pid;
    }
    return list_find(lista_tablas_segmentos, _es_pid);
}

void crear_segmento(int pid, int tam, int id){
    t_tabla_segmentos* tabla = obtener_tabla_segmentos(pid);
    if (tabla == NULL){
        log_error(logger, "Error al encontrar la tabla de segmentos del PID %d", pid);
        return;
    }
    t_segmento* segmento = malloc(sizeof(t_segmento));
    segmento->id = id;
    segmento->inicio = asignar_segmento(tam);
    if (segmento->inicio == -1){
        log_error(logger, "Error al asignar el segmento para el PID %d", pid);
        free(segmento);
        return;
    }
    segmento->limite = tam + segmento->inicio;
    list_add(tabla->segmentos, segmento);
}

void eliminar_segmento(int pid, int id_segmento){
    t_tabla_segmentos* tabla = obtener_tabla_segmentos(pid);
    if (tabla == NULL){
        log_error(logger, "Error al encontrar la tabla de segmentos del PID %d", pid);
        return;
    }
    t_segmento* segmento = obtener_segmento_de_tabla_proceso(pid, id_segmento);
    if (segmento == NULL){
        log_error(logger, "Error al encontrar el segmento con ID %d para el PID %d", id_segmento, pid);
        return;
    }
    list_remove_element(tabla->segmentos, segmento);
    t_segmentos_memoria* segmento_memoria = obtener_segmento_memoria(segmento);
    if (segmento_memoria != NULL){
        segmento_memoria->libre = true;
    }
    free(segmento);
}

t_segmento* obtener_segmento_de_tabla_proceso(int pid, int id_segmento){
    t_tabla_segmentos* tabla = obtener_tabla_segmentos(pid);
    if (tabla == NULL){
        log_error(logger, "Error al encontrar la tabla de segmentos del PID %d", pid);
        return NULL;
    }
    bool _es_id_segmento(void* ptr){
        t_segmento* segmento = (t_segmento*) ptr;
        return segmento->id == id_segmento;
    }
    return list_find(tabla->segmentos, _es_id_segmento);
}

t_segmentos_memoria* obtener_segmento_memoria(t_segmento* segmento){
    int inicio_segmento = segmento->inicio;
    int limite_segmento = segmento->limite;
    int fin_segmento = inicio_segmento + limite_segmento;
    int inicio_acumulado = 0;
    for (int i = 0; i < list_size(lista_segmentos_memoria); i++){
        t_segmentos_memoria* segmento_actual = list_get(lista_segmentos_memoria, i);
        int fin_acumulado = inicio_acumulado + segmento_actual->tam;
        if (inicio_segmento == inicio_acumulado && fin_segmento == fin_acumulado){
            return segmento_actual;
        }
        inicio_acumulado = fin_acumulado;
    }
    return NULL;
}

