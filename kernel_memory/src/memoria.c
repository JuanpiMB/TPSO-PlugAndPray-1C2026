#include <headers/memoria.h>

int tam_maximo_memoria (){
    int tam_max = 0;
    list_fold(lista_sticks, &tam_max, _sum_tam_stick);
    return tam_max;
}

int tam_libre_memoria (){
    int tam_libre = 0;
    list_fold(lista_segmentos_libres, &tam_libre, _sum_tam_segmento);
    list_destroy(lista_segmentos_libres);
    return tam_libre;
}

t_list* obtener_segmentos_de_pid(int pid){
    return obtener_tabla_segmentos(pid)->segmentos;
}

void* _sum_tam_stick(void* tam_act, void* ptr){
    t_memory_stick* stick = (t_memory_stick*) ptr;
    *(int*)tam_act += stick->tam;
    return tam_act;
}

void* _sum_tam_segmento(void* tam_act, void* ptr){
    t_segmento* segmento = (t_segmento*) ptr;
    *(int*)tam_act += segmento->tam;
    return tam_act;
}

void inicializar_segmento_memoria(){
    t_segmento* segmento = malloc(sizeof(t_segmento));
    segmento->id = -1;
    segmento->inicio = 0;
    segmento->tam = tam_maximo_memoria();
    list_add(lista_segmentos_libres, segmento);
}

t_segmento* ocupar_segmento_libre(t_segmento* segmento_libre, int tam, int id){
    t_segmento* nuevo_segmento_ocupado = malloc(sizeof(t_segmento));
    nuevo_segmento_ocupado->inicio = segmento_libre->inicio;
    nuevo_segmento_ocupado->tam = tam;
    nuevo_segmento_ocupado->id = id;
    segmento_libre->inicio += tam;
    segmento_libre->tam -= tam;
    if (segmento_libre->tam == 0){
        list_remove_element(lista_segmentos_libres, segmento_libre);
        free(segmento_libre);
    }
    return nuevo_segmento_ocupado;
}

int asignar_segmento(int tam, int pid, int id){
    t_segmento* segmento_asignable;
    switch(configuracion->allocation_strategy){
        case BEST_FIT:
            list_sort(lista_segmentos_libres, _menor_tam);
            break;
        case WORST_FIT:
            list_sort(lista_segmentos_libres, _mayor_tam);
            break;
        default:
            return -1;   
    }
    segmento_asignable = encontrar_segmento_asignable(tam, lista_segmentos_libres);
    if (segmento_asignable == NULL){
        log_error(logger, "No se encontró un segmento asignable para el tamaño solicitado: %d", tam);
        return -1;
    }
    list_destroy(lista_segmentos_libres);
    list_add(obtener_segmentos_de_pid(pid), ocupar_segmento_libre(segmento_asignable, tam, id));
    return 1;
}

bool _menor_tam(void* ptr1, void* ptr2){
    t_segmento* segmento1 = (t_segmento*) ptr1;
    t_segmento* segmento2 = (t_segmento*) ptr2;
    return segmento1->tam < segmento2->tam;
}

bool _mayor_tam(void* ptr1, void* ptr2){
    t_segmento* segmento1 = (t_segmento*) ptr1;
    t_segmento* segmento2 = (t_segmento*) ptr2;
    return segmento1->tam > segmento2->tam;
}

t_segmento* encontrar_segmento_asignable(int tam, t_list* lista_segmentos_libres){
    bool _es_segmento_asignable(void* ptr){
        t_segmento* segmento = (t_segmento*) ptr;
        return segmento->tam >= tam;
    }
    return list_find(lista_segmentos_libres, _es_segmento_asignable);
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

void eliminar_segmento(int pid, int id_segmento){
    t_tabla_segmentos* tabla = obtener_tabla_segmentos(pid);
    if (tabla == NULL){
        log_error(logger, "Error al encontrar la tabla de segmentos del PID %d", pid);
        return;
    }
    t_segmento* segmento_eliminar = obtener_segmento_de_tabla_proceso(pid, id_segmento);
    if (segmento_eliminar == NULL){
        log_error(logger, "Error al encontrar el segmento con ID %d para el PID %d", id_segmento, pid);
        return;
    }
    list_remove_element(tabla->segmentos, segmento_eliminar);
    segmento_eliminar->id = -1;
    list_add(lista_segmentos_libres, segmento_eliminar);
    juntar_segmentos_vecinos(segmento_eliminar);
}

void juntar_segmentos_vecinos(t_segmento* segmento){
    bool _es_vecino(void* ptr){
        t_segmento* segmento_actual = (t_segmento*) ptr;
        return (segmento_actual->inicio + segmento_actual->tam == segmento->inicio) ||
               (segmento->inicio + segmento->tam == segmento_actual->inicio);
    }
    t_list* lista_segmentos_vecinos = list_filter(lista_segmentos_libres, _es_vecino);
    int cant_vecinos = list_size(lista_segmentos_vecinos);
    if (cant_vecinos == 0){
        list_destroy(lista_segmentos_vecinos);
        return;
    }
    list_sort(lista_segmentos_vecinos, _menor_inicio);
    int tam_acum;
    tam_acum = *(int*)list_fold(lista_segmentos_vecinos, &tam_acum, _sum_tam_segmento);
    if (segmento->inicio > ((t_segmento*)list_get(lista_segmentos_vecinos,0))->inicio){
        segmento->inicio = ((t_segmento*)list_get(lista_segmentos_vecinos,0))->inicio;
    }
    else{
        segmento->inicio = segmento->inicio;
    }
    segmento->tam += tam_acum;
    remover_y_eliminar_elementos_de_sublista(lista_segmentos_vecinos, lista_segmentos_libres);
    list_destroy(lista_segmentos_vecinos);
}

void remover_y_eliminar_elementos_de_sublista(t_list* sublista, t_list* lista){
    void _remover_de_lista(void* elemento){
        list_remove_element(lista, elemento);
        free(elemento);
    }
    list_iterate(sublista, _remover_de_lista);
}

bool _menor_inicio(void* ptr1, void* ptr2){
    t_segmento* segmento1 = (t_segmento*) ptr1;
    t_segmento* segmento2 = (t_segmento*) ptr2;
    return segmento1->inicio < segmento2->inicio;
}

t_segmento* obtener_segmento_de_tabla_proceso(int pid, int id_segmento){
    bool _es_id_segmento(void* ptr){
        t_segmento* segmento = (t_segmento*) ptr;
        return segmento->id == id_segmento;
    }
    return list_find(obtener_segmentos_de_pid(pid), _es_id_segmento);
}

void compactacion(){
    int tam_lista = list_size(lista_segmentos_libres);
    if (tam_lista == 0 || tam_lista == 1){
        return;
    }
    list_sort(lista_segmentos_libres, _menor_inicio);
    while(list_size(lista_segmentos_libres) > 1){
        t_segmento* segmento_inicial = (t_segmento*) list_get(lista_segmentos_libres, 0);
        int limite = segmento_inicial->inicio + segmento_inicial->tam;
        t_segmento* segmento_a_compactar = obtener_segmento_de_tabla_proceso_por_inicio(limite);
        if (segmento_a_compactar != NULL){
            segmento_a_compactar->inicio = segmento_inicial->inicio;
            segmento_inicial->inicio = segmento_a_compactar->inicio + segmento_a_compactar->tam;
        }
        else{
            juntar_segmentos_vecinos(segmento_inicial);
        }
    }
}

t_segmento* obtener_segmento_de_tabla_proceso_por_inicio(int inicio){
    void* _obtener_segmento_por_inicio(void* ptr){
        t_tabla_segmentos* tabla = (t_tabla_segmentos*) ptr;
        return obtener_segmento_por_inicio(&inicio, tabla);
    }
    t_list* lista_segmento_o_null = list_map(lista_tablas_segmentos, _obtener_segmento_por_inicio);
    t_segmento* segmento = list_find(lista_segmento_o_null, no_es_null);
    return segmento;
}

t_segmento* obtener_segmento_por_inicio(void* inicio_act, t_tabla_segmentos* tabla){
    bool _es_inicio(void* ptr_segmento){
        t_segmento* segmento = (t_segmento*) ptr_segmento;
        return segmento->inicio == *(int*)inicio_act;
    }
    return list_find(tabla->segmentos, _es_inicio);
}

bool no_es_null(void* ptr){
    return ptr != NULL;
}