#include <headers/memoria.h>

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