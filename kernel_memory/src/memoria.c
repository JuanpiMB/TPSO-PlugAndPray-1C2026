#include <headers/memoria.h>

int tam_maximo_memoria (){
    int tam_max = 0;
    list_fold(lista_sticks, &tam_max, _sum_tam_stick);
    return tam_max;
}

int tam_libre_memoria (){
    int tam_libre = 0;
    list_fold(lista_segmentos_libres, &tam_libre, _sum_tam_segmento);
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
        avisar_a_scheduler_de_asignacion_segmento(pid, -1);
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
            avisar_a_scheduler_de_asignacion_segmento(pid, -1);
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
        avisar_a_scheduler_de_asignacion_segmento(pid, -1);
        return -1;
    }
    list_add(obtener_segmentos_de_pid(pid), ocupar_segmento_libre(segmento_asignable, tam, id));
    avisar_a_scheduler_de_asignacion_segmento(pid, 1);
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
    tabla->bloques_segmentos = list_create();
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
            int pid = obtener_pid_por_segmento(segmento_a_compactar);
            leer_en_memoria(segmento_a_compactar->inicio, pid, segmento_a_compactar->tam, LEER_DE_MEMORIA_COMPACTACION);
            segmento_a_compactar->inicio = segmento_inicial->inicio;
            segmento_inicial->inicio = segmento_a_compactar->inicio + segmento_a_compactar->tam;
            sem_wait(&sem_esperar_segmento_compactacion);
            t_pedido_lectura* pedido = (t_pedido_lectura*) list_get(lista_pedidos_lectura_compactacion, 0);
            escribir_en_memoria(segmento_a_compactar->inicio, pedido->datos, pedido->tam, pid);
            sem_post(&sem_pedidos_lectura_compactacion);
        }
        else{
            juntar_segmentos_vecinos(segmento_inicial);
        }
    }
}

int obtener_pid_por_segmento(t_segmento* segmento){
    bool _es_segmento(void* ptr){
        t_segmento* segmento_actual = (t_segmento*) ptr;
        return segmento_actual == segmento;
    }
    bool _es_tabla_con_segmento(void* ptr){
        t_tabla_segmentos* tabla = (t_tabla_segmentos*) ptr;
        return list_any_satisfy(tabla->segmentos, _es_segmento);
    }
    t_tabla_segmentos* tabla = list_find(lista_tablas_segmentos, _es_tabla_con_segmento);
    if (tabla == NULL){
        log_error(logger, "Error al encontrar el PID del segmento con ID %d", segmento->id);
        return -1;
    }
    return tabla->pid;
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
    t_segmento* segmento = malloc(sizeof(t_segmento));//para que persista por fuera de esta funcion
    segmento->id = -1;
    segmento->inicio = tam_maximo_memoria() - tam;
    segmento->tam = tam;
    list_add(lista_segmentos_libres, segmento);//ahora es una lista de punteros
    juntar_segmentos_vecinos(segmento);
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

void escribir_en_memoria(int direccion_fisica, char* datos, int tam, int pid){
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
        enviar_dato_a_stick(stick->socket, datos_a_enviar, direccion_fisica, tam_a_escribir);
        free(datos_a_enviar);
        direccion_fisica += tam_a_escribir;
        datos += tam_a_escribir;
        tam -= tam_a_escribir;
    }
}

void leer_en_memoria(int direccion_fisica, int pid, int tam, int codigo_operacion){
    t_pedido_lectura* pedido = crear_pedido_lectura(tam, pid, obtener_id_segmento_por_direccion_fisica(pid, direccion_fisica));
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
        pedir_dato_a_stick(stick->socket, direccion_fisica, tam_a_leer, pedido->id, codigo_operacion);
        direccion_fisica += tam_a_leer;
        tam -= tam_a_leer;
    }
}

int obtener_id_segmento_por_direccion_fisica(int pid, int direccion_fisica){
    bool _es_segmento_por_direccion_fisica(void* ptr){
        t_segmento* segmento = (t_segmento*) ptr;
        return direccion_fisica >= segmento->inicio && direccion_fisica < (segmento->inicio + segmento->tam);
    }
    t_segmento* segmento = list_find(obtener_segmentos_de_pid(pid), _es_segmento_por_direccion_fisica);
    if (segmento == NULL){
        log_error(logger, "Error al encontrar el segmento para la dirección física %d y el PID %d", direccion_fisica, pid);
        return -1;
    }
    return segmento->id;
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
    t_list* sublista = list_take(lista_sticks, index);
    int inicio = 0;
    inicio = *(int*)list_fold(sublista, &inicio, _sum_tam_stick);
    list_destroy(sublista);
    return inicio;
}

void enviar_dato_a_stick(int socket, char* datos_enviar, int direccion_fisica, int tam){
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = ESCRIBIR_EN_MEMORIA;
    int tipo_codigo = INT;
    int tipo_dato = RAW_BUFFER;
    int tipo_direccion = INT;

    t_raw_buffer* datos_a_enviar = malloc(sizeof(t_raw_buffer));
    datos_a_enviar->tam = tam;
    datos_a_enviar->buffer = datos_enviar;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo);
    list_add(datos, &direccion_fisica);
    list_add(tipos, &tipo_direccion);
    list_add(datos, datos_a_enviar);
    list_add(tipos, &tipo_dato);
    list_add(datos, &tam);
    list_add(tipos, &tipo_direccion);
    enviar_paquete(socket, logger, datos, tipos);
    free(datos_a_enviar);
    list_destroy(datos);
    list_destroy(tipos);
}

void pedir_dato_a_stick(int socket, int direccion_fisica, int tam, int id_pedido, int codigo_operacion){
    t_list* datos = list_create();
    t_list* tipos = list_create();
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
    enviar_paquete(socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

t_pedido_lectura* crear_pedido_lectura(int tam, int pid, int id_segmento){
    t_pedido_lectura* pedido = malloc(sizeof(t_pedido_lectura));
    pedido->id = id_lectura_global++;
    pedido->datos = malloc(tam);
    pedido->tam = tam;
    pedido->pid = pid;
    pedido->bytes_recibidos = 0;
    pedido->id_segmento = id_segmento;
    list_add(lista_pedidos_lectura_io, pedido);
    return pedido;
}

void agregar_datos_a_pedido_lectura(int id_pedido, char* datos_nuevos, int codigo_operacion, int tam_datos_nuevos){
    bool _es_pedido(void* ptr){
        t_pedido_lectura* pedido = (t_pedido_lectura*) ptr;
        return pedido->id == id_pedido;
    }
    t_list* lista_pedidos;
    switch(codigo_operacion){
        case LEER_DE_MEMORIA_IO:
            lista_pedidos = lista_pedidos_lectura_io;
            break;
        case LEER_DE_MEMORIA_SWAP:
            lista_pedidos = lista_pedidos_lectura_swap;
            break;
        case LEER_DE_MEMORIA_COMPACTACION:
            lista_pedidos = lista_pedidos_lectura_compactacion;
            break;
        default:
            return;
    }
    t_pedido_lectura* pedido = list_find(lista_pedidos, _es_pedido);
    if (pedido == NULL){
        log_error(logger, "Error al encontrar el pedido de lectura con ID %d", id_pedido);
        return;
    }

    memcpy(pedido->datos + pedido->bytes_recibidos, datos_nuevos, tam_datos_nuevos);

    pedido->bytes_recibidos += tam_datos_nuevos;

    log_info(logger, "DEBUG: pedido id=%d, pid=%d, bytes_recibidos=%d, tam_esperado=%d, tam_datos_nuevos_recibidos=%d", 
         pedido->id, pedido->pid, pedido->bytes_recibidos, pedido->tam, tam_datos_nuevos);//temporal, demostro un error: DEBUG: pedido id=0, pid=0, bytes_recibidos=16, tam_esperado=8, tam_datos_nuevos_recibidos=8

    if (pedido->bytes_recibidos == pedido->tam){
        log_info(logger, "Pedido de lectura con ID %d completado. Datos recibidos: %.*s", id_pedido, pedido->bytes_recibidos,pedido->datos);
        switch (codigo_operacion)
        {
        case LEER_DE_MEMORIA_IO:
            enviar_datos_a_scheduler(pedido->pid, pedido->datos, pedido->tam);
            break;
        case LEER_DE_MEMORIA_SWAP:
            asignar_bloques_de_swap(id_pedido);
            break;
        case LEER_DE_MEMORIA_COMPACTACION:
            sem_post(&sem_esperar_segmento_compactacion);
            sem_wait(&sem_pedidos_lectura_compactacion);
            break;
        default:
            break;
        }
        
        list_remove_element(lista_pedidos, pedido);
        free(pedido->datos);
        free(pedido);
    }
}

void enviar_datos_a_scheduler(int pid, char* datos, int tam){
    t_list* datos_a_enviar = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = RESPUESTA_LECTURA_IO;
    int tipo_codigo = INT;
    int tipo_pid = INT;
    int tipo_raw = RAW_BUFFER;

    t_raw_buffer buffer_datos;
    buffer_datos.buffer = datos;
    buffer_datos.tam = tam;

    list_add(datos_a_enviar, &codigo_operacion);
    list_add(tipos, &tipo_codigo);
    list_add(datos_a_enviar, &pid);
    list_add(tipos, &tipo_pid);
    list_add(datos_a_enviar, &buffer_datos);
    list_add(tipos, &tipo_raw);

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

void avisar_a_scheduler_de_asignacion_segmento(int pid, int resultado){
    t_list* datos_a_enviar = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = ASIGNACION_SEGMENTO;
    int tipo_int = INT;
    list_add(datos_a_enviar, &codigo_operacion);
    list_add(tipos, &tipo_int);
    list_add(datos_a_enviar, &pid);
    list_add(tipos, &tipo_int);
    list_add(datos_a_enviar, &resultado);
    list_add(tipos, &tipo_int);
    enviar_paquete(kernel_scheduler->socket, logger, datos_a_enviar, tipos);
    list_destroy(datos_a_enviar);
    list_destroy(tipos);
}


void pedir_segmentos_para_mover_a_swap(int pid){
    t_tabla_segmentos* tabla = obtener_tabla_segmentos(pid);
    if (tabla == NULL){
        log_error(logger, "Error al encontrar la tabla de segmentos del PID %d", pid);
        return;
    }
    t_list* segmentos = tabla->segmentos;
    for (int i = 0; i < list_size(segmentos); i++){
        t_segmento* segmento = (t_segmento*) list_get(segmentos, i);
        pedido_de_segmento_para_swap(segmento, pid);
    }
}

void pedido_de_segmento_para_swap(t_segmento* segmento, int pid){
    int tam = segmento->tam;
    int direccion_fisica = segmento->inicio;
    leer_en_memoria(direccion_fisica, pid, tam, LEER_DE_MEMORIA_SWAP);
}


void asignar_bloques_de_swap(int id_pedido){
    bool _es_pedido(void* ptr){
        t_pedido_lectura* pedido = (t_pedido_lectura*) ptr;
        return pedido->id == id_pedido;
    }
    t_pedido_lectura* pedido = list_find(lista_pedidos_lectura_swap, _es_pedido);
    if (pedido == NULL){
        log_error(logger, "Error al encontrar el pedido de lectura con ID %d", id_pedido);
        return;
    }
    t_tabla_segmentos* tabla = obtener_tabla_segmentos(pedido->pid);
    if (tabla == NULL){
        log_error(logger, "Error al encontrar la tabla de segmentos del PID %d", pedido->pid);
        return;
    }
    int cant_bloques = cant_bloques_necesarios_para_segmento(pedido->tam);
    for (int i = 0; i < cant_bloques; i++){
        int bloque = obtener_bloque_libre();
        if (bloque == -1){
            log_error(logger, "No hay bloques libres en swap para el pedido de lectura con ID %d", id_pedido);
            return;
        }
        marcar_bloque_ocupado(bloque);
        t_bloque_segmento* bloque_segmento = crear_bloque(bloque, pedido->pid, pedido->id_segmento, pedido->tam);
        list_add(tabla->bloques_segmentos, bloque_segmento);

        int bytes_restantes = pedido->tam - (i * swap->tam_bloque);
        int tam_a_enviar = (bytes_restantes > swap->tam_bloque) ? swap->tam_bloque : bytes_restantes;

        char* direccion_inicio_lectura = pedido->datos + (i * swap->tam_bloque);

        enviar_parte_segmento_a_swap(direccion_inicio_lectura, bloque, tam_a_enviar);

    }
    eliminar_segmento(pedido->pid, pedido->id_segmento);
return;
}

t_bloque_segmento* crear_bloque(int num_bloque, int pid, int id_segmento, int tam_segmento){
    t_bloque_segmento* bloque = malloc(sizeof(t_bloque_segmento));
    bloque->num_bloque = num_bloque;
    bloque->pid = pid;
    bloque->id_segmento = id_segmento;
    bloque->tam_segmento_original = tam_segmento;
    return bloque;
}

void enviar_parte_segmento_a_swap(char* datos, int num_bloque, int tam){
    int codigo_operacion = PEDIDO_ESCRITURA_SWAP;
    t_list* datos_a_enviar = list_create();
    t_list* tipos = list_create();
    int tipo_codigo = INT;
    int tipo_bloque = INT;
    int tipo_datos = RAW_BUFFER;

    t_raw_buffer* datos_segmento = malloc(sizeof(t_raw_buffer));
    datos_segmento->tam = tam;
    datos_segmento->buffer = datos;

    list_add(datos_a_enviar, &codigo_operacion);
    list_add(tipos, &tipo_codigo);
    list_add(datos_a_enviar, &num_bloque);
    list_add(tipos, &tipo_bloque);
    list_add(datos_a_enviar, datos_segmento);
    list_add(tipos, &tipo_datos);
    enviar_paquete(swap->socket, logger, datos_a_enviar, tipos);
    list_destroy(datos_a_enviar);
    list_destroy(tipos);
}


int cant_bloques_necesarios_para_segmento(int tam_segmento){
    int cant_bloques = tam_segmento / swap->tam_bloque;
    if (tam_segmento % swap->tam_bloque != 0){
        cant_bloques++;
    }
    return cant_bloques;
}

void initialize_bitmap_structs(){
    int cant_bloques = swap->tam_swap / swap->tam_bloque;
    int cant_bytes = cant_bloques / 8;
    if (cant_bloques % 8 != 0){
        cant_bytes++;
    }
    swap->bitmap_data = calloc(cant_bytes, 1);
    if (swap->bitmap_data == NULL) {
        return;
    }
    swap->bitmap_bloques = bitarray_create_with_mode(swap->bitmap_data, cant_bytes, LSB_FIRST);
    if (swap->bitmap_bloques == NULL) {
        free(swap->bitmap_data);
        return;
    }
    return;
}

int obtener_bloque_libre(){
    for (int i = 0; i < swap->tam_swap / swap->tam_bloque; i++){
        if (!bitarray_test_bit(swap->bitmap_bloques, i)){
            return i;
        }
    }
    return -1;
}

int marcar_bloque_ocupado(int bloque){
    if (bloque < 0 || bloque >= swap->tam_swap / swap->tam_bloque){
        return -1;
    }
    bitarray_set_bit(swap->bitmap_bloques, bloque);
    return 0;
}

int marcar_bloque_libre(int bloque){
    if (bloque < 0 || bloque >= swap->tam_swap / swap->tam_bloque){
        return -1;
    }
    bitarray_clean_bit(swap->bitmap_bloques, bloque);
    return 0;
}

void crear_hilo_desuspension(int pid){
    pthread_t hilo_desuspension;
    pthread_create(&hilo_desuspension, NULL, (void*) desuspender_proceso, (void*) (intptr_t) pid);
    pthread_detach(hilo_desuspension);
}

void desuspender_proceso(int pid){
    sem_wait(&mutex_desuspension);
    t_tabla_segmentos* tabla = obtener_tabla_segmentos(pid);
    if (tabla == NULL){
        log_error(logger, "Error al encontrar la tabla de segmentos del PID %d", pid);
        sem_post(&mutex_desuspension);
        return;
    }
    tabla_procesos_desuspendiendose = tabla;
    t_list* segmentos_unicos = obtener_segmentos_unicos_en_bloques(tabla->bloques_segmentos);
    for (int i = 0; i < list_size(segmentos_unicos); i++){
        t_bloque_segmento* bloque_segmento = (t_bloque_segmento*) list_get(segmentos_unicos, i);
        int pid = bloque_segmento->pid;
        int id_segmento = bloque_segmento->id_segmento;
        int tam_segmento_original = bloque_segmento->tam_segmento_original;

        int resultado = asignar_segmento(tam_segmento_original, pid, id_segmento);
        if (resultado == 2){
            log_info(logger, "Se solicitó compactación para el PID %d y el segmento %d", pid, id_segmento);
            hilos_esperando_compactacion++;
            sem_wait(&sem_esperar_compactacion);
            hilos_esperando_compactacion--;
            i--;
            continue;
        }
    }
    for (int i = 0; i < list_size(segmentos_unicos); i++){
        t_bloque_segmento* bloque_segmento = (t_bloque_segmento*) list_get(segmentos_unicos, i);
        t_list* bloques_segmentos = obtener_bloques_de_segmento(bloque_segmento->pid, bloque_segmento->id_segmento);
        for (int j = 0; j < list_size(bloques_segmentos); j++){
            t_bloque_segmento* bloque = (t_bloque_segmento*) list_get(bloques_segmentos, j);
            pedir_bloque_a_swap(bloque->num_bloque);
        }
        list_destroy(bloques_segmentos);
    }
    list_destroy(segmentos_unicos);
}

void pedir_bloque_a_swap(int num_bloque){
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = PEDIDO_LECTURA_SWAP;
    int tipo_codigo = INT;
    int tipo_bloque = INT;
    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo);
    list_add(datos, &num_bloque);
    list_add(tipos, &tipo_bloque);
    enviar_paquete(swap->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

t_list* obtener_segmentos_unicos_en_bloques(t_list* bloques_segmentos){
    t_list* segmentos_unicos = list_create();
    for (int i = 0; i < list_size(bloques_segmentos); i++){
        t_bloque_segmento* bloque_segmento = (t_bloque_segmento*) list_get(bloques_segmentos, i);
        bool _es_segmento_unico(void* ptr){
            t_bloque_segmento* bloque = (t_bloque_segmento*) ptr;
            return bloque->id_segmento == bloque_segmento->id_segmento && bloque->pid == bloque_segmento->pid;
        }
        if (!list_any_satisfy(segmentos_unicos, _es_segmento_unico)){
            list_add(segmentos_unicos, bloque_segmento);
        }
    }
    return segmentos_unicos;
}

t_list* otener_bloques_de_segmento(int pid, int id_segmento){
    t_tabla_segmentos* tabla = obtener_tabla_segmentos(pid);
    if (tabla == NULL){
        log_error(logger, "Error al encontrar la tabla de segmentos del PID %d", pid);
        return NULL;
    }
    bool _es_bloque_de_segmento(void* ptr){
        t_bloque_segmento* bloque = (t_bloque_segmento*) ptr;
        return bloque->id_segmento == id_segmento && bloque->pid == pid;
    }
    return list_filter(tabla->bloques_segmentos, _es_bloque_de_segmento);
}

t_bloque_segmento* obtener_bloque_segmento_segun_num_bloque(int num_bloque, t_list* lista_bloques_segmentos){
    bool _es_bloque(void* ptr){
        t_bloque_segmento* bloque = (t_bloque_segmento*) ptr;
        return bloque->num_bloque == num_bloque;
    }
    return list_find(lista_bloques_segmentos, _es_bloque);
}

t_list* obtener_bloques_de_segmento(int pid, int id_segmento){
    t_tabla_segmentos* tabla = obtener_tabla_segmentos(pid);
    if (tabla == NULL){
        log_error(logger, "Error al encontrar la tabla de segmentos del PID %d", pid);
        return NULL;
    }
    bool _es_bloque_de_segmento(void* ptr){
        t_bloque_segmento* bloque = (t_bloque_segmento*) ptr;
        return bloque->id_segmento == id_segmento && bloque->pid == pid;
    }
    return list_filter(tabla->bloques_segmentos, _es_bloque_de_segmento);
}