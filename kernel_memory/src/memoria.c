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
    if (tam > configuracion->segment_max_size){
        log_error(logger, "El tamaño solicitado (%d) supera el tamaño máximo de segmento (%d)", tam, configuracion->segment_max_size);
        return -1;
    }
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
        if (chequear_si_hay_suficiente_espacio(tam)){
            avisar_a_scheduler_de_compactacion();
            return 2;
            }
        else{
            log_error(logger, "No hay suficiente espacio libre en memoria para el tamaño solicitado: %d", tam);
        }
        return -1;
    }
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

void agregar_segmento_libre(int tam){
    t_segmento segmento;
    segmento.id = -1;
    segmento.inicio = tam_maximo_memoria() - tam;
    segmento.tam = tam;
    list_add(lista_segmentos_libres, &segmento);
    juntar_segmentos_vecinos(&segmento);
}

int obtener_inicio_direccion_logica(t_direccion_logica* direccion_logica, int pid){
    t_segmento* segmento = obtener_segmento_de_tabla_proceso(pid, direccion_logica->numero_segmento);
    if (segmento == NULL){
        log_error(logger, "Error al encontrar el segmento con ID %d para el PID %d", direccion_logica->numero_segmento, pid);
        return -1;
    }
    return segmento->inicio + direccion_logica->desplazamiento;

}

t_memory_stick* obtener_stick_por_direccion_fisica(int direccion_fisica){
    bool _es_stick_por_direccion_fisica(void* ptr){
        t_memory_stick* stick = (t_memory_stick*) ptr;
        int stick_inicio = obtener_inicio_stick(stick);
        return direccion_fisica >= stick_inicio && direccion_fisica < (stick_inicio + stick->tam);
    }
    return list_find(lista_sticks, _es_stick_por_direccion_fisica);
}

int bytes_hasta_el_final_de_stick(t_memory_stick* stick, int direccion_fisica){
    return (obtener_inicio_stick(stick) + stick->tam) - direccion_fisica;
}

void escribir_en_memoria(t_direccion_logica* direccion_logica, char* datos, int tam, int pid){
    int direccion_fisica = obtener_inicio_direccion_logica(direccion_logica, pid);
    if (direccion_fisica == -1) {
        return; 
    }
    while(tam > 0){
        t_memory_stick* stick = obtener_stick_por_direccion_fisica(direccion_fisica);
        if (stick == NULL){
            log_error(logger, "Error al encontrar el stick de memoria para la dirección física %d", direccion_fisica);
            return;
        }
        int tam_a_escribir = bytes_hasta_el_final_de_stick(stick, direccion_fisica);
        if (tam_a_escribir > tam){
            tam_a_escribir = tam;
        }
        char* datos_a_enviar = malloc(tam_a_escribir);
        memcpy(datos_a_enviar, datos, tam_a_escribir);
        enviar_dato_a_stick(stick->socket, datos_a_enviar, direccion_fisica);
        free(datos_a_enviar);
        direccion_fisica += tam_a_escribir;
        datos += tam_a_escribir;
        tam -= tam_a_escribir;

    }
}

void leer_en_memoria(t_direccion_logica* direccion_logica, int pid, int tam){
    int direccion_fisica = obtener_inicio_direccion_logica(direccion_logica, pid);
    if (direccion_fisica == -1) {
        return;
    }
    t_pedido_lectura* pedido = crear_pedido_lectura(tam);
    while(tam > 0){
        t_memory_stick* stick = obtener_stick_por_direccion_fisica(direccion_fisica);
        if (stick == NULL){
            log_error(logger, "Error al encontrar el stick de memoria para la dirección física %d", direccion_fisica);
            return;
        }
        int tam_a_leer = bytes_hasta_el_final_de_stick(stick, direccion_fisica);
        if (tam_a_leer > tam){
            tam_a_leer = tam;
        }
        pedir_dato_a_stick(stick->socket, direccion_fisica, tam_a_leer, pedido->id);
        direccion_fisica += tam_a_leer;
        tam -= tam_a_leer;
    }
}

int obtener_index_lista(t_list* lista, void* elemento){
    for (int i = 0; i < list_size(lista); i++){
        if (list_get(lista, i) == elemento){
            return i;
        }
    }
    return -1;
}

int obtener_inicio_stick(t_memory_stick* stick){
    int index = obtener_index_lista(lista_sticks, stick);
    if(index == 0){
        return 0;
    }
    t_list* sublista = list_take(lista_sticks, index - 1);
    int inicio = *(int*)list_fold(sublista, &inicio, _sum_tam_stick);
    list_destroy(sublista);
    return inicio;
}

void enviar_dato_a_stick(int socket, char* datos_enviar, int direccion_fisica){
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = ESCRIBIR_EN_MEMORIA;
    int tipo_codigo = INT;
    int tipo_dato = CHAR_PTR;
    int tipo_direccion = INT;
    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo);
    list_add(datos, &direccion_fisica);
    list_add(tipos, &tipo_direccion);
    list_add(datos, datos_enviar);
    list_add(tipos, &tipo_dato);
    enviar_paquete(socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

void pedir_dato_a_stick(int socket, int direccion_fisica, int tam, int id_pedido){
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = LEER_DE_MEMORIA;
    int tipo_codigo = INT;
    int tipo_direccion = INT;
    int tipo_tam = INT;
    int tipo_id = INT;
    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo);
    list_add(datos, &direccion_fisica);
    list_add(tipos, &tipo_direccion);
    list_add(datos, &tam);
    list_add(tipos, &tipo_tam);
    list_add(datos, &id_pedido);
    list_add(tipos, &tipo_id);
    list_add(tipos, &tipo_tam);
    enviar_paquete(socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

t_pedido_lectura* crear_pedido_lectura(int tam){
    t_pedido_lectura* pedido = malloc(sizeof(t_pedido_lectura));
    pedido->id = id_lectura_global++;
    pedido->datos = string_new();
    pedido->tam = tam;
    list_add(lista_pedidos_lectura, pedido);
    return pedido;
}

void agregar_datos_a_pedido_lectura(int id_pedido, char* datos){
    bool _es_pedido(void* ptr){
        t_pedido_lectura* pedido = (t_pedido_lectura*) ptr;
        return pedido->id == id_pedido;
    }
    t_pedido_lectura* pedido = list_find(lista_pedidos_lectura, _es_pedido);
    if (pedido == NULL){
        log_error(logger, "Error al encontrar el pedido de lectura con ID %d", id_pedido);
        return;
    }
    string_append(&pedido->datos, datos);
    if (string_length(pedido->datos) == pedido->tam){
        log_info(logger, "Pedido de lectura con ID %d completado. Datos recibidos: %s", id_pedido, pedido->datos);
        enviar_datos_a_scheduler(id_pedido, pedido->datos);
        list_remove_element(lista_pedidos_lectura, pedido);
        free(pedido->datos);
        free(pedido);
    }
}

void enviar_datos_a_scheduler(int pid, char* datos){
    t_list* datos_a_enviar = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = PEDIDO_LECTURA_IO;
    int tipo_codigo = INT;
    int tipo_pid = INT;
    int tipo_datos = CHAR_PTR;
    list_add(datos_a_enviar, &codigo_operacion);
    list_add(tipos, &tipo_codigo);
    list_add(datos_a_enviar, &pid);
    list_add(tipos, &tipo_pid);
    list_add(datos_a_enviar, datos);
    list_add(tipos, &tipo_datos);
    enviar_paquete(kernel_scheduler->socket, logger, datos_a_enviar, tipos);
    list_destroy(datos_a_enviar);
    list_destroy(tipos);
}

bool chequear_si_hay_suficiente_espacio(int tam){
    int tam_libre = tam_libre_memoria();
    if (tam_libre >= tam){
        return true;
    }
    else{
        return false;
    }
}

void avisar_a_scheduler_de_compactacion(){
    t_list* datos_a_enviar = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = COMPACTACION;
    int tipo_codigo = INT;
    list_add(datos_a_enviar, &codigo_operacion);
    list_add(tipos, &tipo_codigo);
    enviar_paquete(kernel_scheduler->socket, logger, datos_a_enviar, tipos);
    list_destroy(datos_a_enviar);
    list_destroy(tipos);
}

t_direccion_logica* crear_direccion_logica(int dir_logica){
    t_direccion_logica* direccion_logica = malloc(sizeof(t_direccion_logica));
    direccion_logica->numero_segmento = dir_logica / configuracion->segment_max_size;
    direccion_logica->desplazamiento = dir_logica % configuracion->segment_max_size;
    return direccion_logica;
}