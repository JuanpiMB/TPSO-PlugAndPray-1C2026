#include <headers/memoria_datos_usuario.h>

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funcion principal para manejar las peticiones del Kernel Scheduler en la memoria de datos y usuario

void manejar_kernel_scheduler_memoria_usuario(t_kernel_scheduler* kernel_scheduler) {

    Paquete* paquete = NULL;
    int codigo_operacion = 0;
    int pid = 0;
    char* pid_str = NULL;
    int tam_segmento = 0;
    int direccion_fisica = 0;
    int id_segmento = 0;

    while(true){

        paquete = recibir_datos(kernel_scheduler->socket, logger);
        if(paquete == NULL){
            log_error(logger, "Error al recibir datos del Kernel Scheduler en socket %d", kernel_scheduler->socket);
        }

        codigo_operacion = *(int*)paquete->campos[0].dato;

        switch (codigo_operacion)
        {
            case CREAR_SEGMENTO:

                pid = *(int*)paquete->campos[1].dato;
                id_segmento = *(int*)paquete->campos[2].dato;
                tam_segmento = *(int*)paquete->campos[3].dato;

                log_info(logger, "Código de operación CREAR_SEGMENTO recibido del kernel scheduler en socket %d: pid=%d, id_segmento=%d, tam_segmento=%d", kernel_scheduler->socket, pid, id_segmento, tam_segmento);

                asignar_segmento(tam_segmento, pid, id_segmento);

                break;

            case ELIMINAR_SEGMENTO:

                pid = *(int*)paquete->campos[1].dato;
                id_segmento = *(int*)paquete->campos[2].dato;

                log_info(logger, "Código de operación ELIMINAR_SEGMENTO recibido del kernel scheduler en socket %d: pid=%d, id_segmento=%d", kernel_scheduler->socket, pid, id_segmento);

                eliminar_segmento(pid, id_segmento);

                break;

            case PONER_SWAP:

                pid = *(int*)paquete->campos[1].dato;

                log_info(logger, "Código de operación PONER_SWAP recibido del kernel scheduler en socket %d: pid=%d", kernel_scheduler->socket, pid);

                pedir_segmentos_para_mover_a_swap(pid_str);

                break;

            case SACAR_SWAP:

                pid = *(int*)paquete->campos[1].dato;

                crear_hilo_desuspension(pid);

                break;


            case PEDIDO_LECTURA_IO:

                pid = *(int*)paquete->campos[1].dato;
                direccion_fisica = *(int*)paquete->campos[2].dato;
                int tam = *(int*)paquete->campos[3].dato;

                leer_en_memoria(direccion_fisica, pid, tam, LEER_DE_MEMORIA_IO, PEDIDO_LECTURA_IO);

                break;

            case PEDIDO_ESCRITURA_IO:

                pid = *(int*)paquete->campos[1].dato;
                direccion_fisica = *(int*)paquete->campos[2].dato;
                tam = *(int*)paquete->campos[3].dato;
                char* datos = (char*)paquete->campos[4].dato;

                escribir_en_memoria(direccion_fisica, datos, tam, pid);

                break;
            
            case COMPACTACION:

                compactacion();
                
                if (memoria_usuario_datos->hilos_esperando_compactacion > 0) {
                    sem_post(&memoria_usuario_datos->sem_esperar_compactacion);
                }

                avisar_fin_de_compactacion_a_scheduler();

                break;

            default:
                log_warning(logger, "Código de operación desconocido recibido del kernel scheduler en socket %d: %d", kernel_scheduler->socket, codigo_operacion);
                break;
        }

    free(pid_str);
    pid_str = NULL;

    eliminar_paquete(paquete);
    paquete = NULL;

    }

    return;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funcion principal para manejar las peticiones de las memory sticks en la memoria de datos y usuario

void* manejar_memory_stick(t_memory_stick* memory_stick) {
    
    while (1) {
        Paquete* paquete = recibir_datos(memory_stick->socket, logger);
        if (paquete == NULL) {
            protocolo_desconexion_memory_stick(memory_stick);
            return NULL;
        }

        int codigo_operacion = *(int*)paquete->campos[0].dato;

        switch (codigo_operacion)
        {
            case ENVIO_TAM:

                int tam = *(int*)paquete->campos[1].dato;

                memory_stick->tam = tam;

                agregar_segmento_libre(tam);

                enviar_tam_a_scheduler(tam);
                envio_mstick_a_cpus(memory_stick->tam);

                log_info(logger, "Recibido tamaño de memory stick: %d bytes en socket %d", tam, memory_stick->socket);

                break;

            case LEER_DE_MEMORIA_IO:

                char* datos = (char*)paquete->campos[1].dato;
                int id_pedido = *(int*)paquete->campos[2].dato;
                int tam_datos = *(int*)paquete->campos[3].dato;

                agregar_datos_a_pedido_lectura(id_pedido, datos, tam_datos, LEER_DE_MEMORIA_IO);

                log_info(logger, "Recibidos datos de lectura de memory stick en socket %d para el pedido con ID %d", memory_stick->socket, id_pedido);

                break;

            case LEER_DE_MEMORIA_SWAP:

                char* datos_swap = (char*)paquete->campos[1].dato;
                int id_pedido_swap = *(int*)paquete->campos[2].dato;
                int tam_datos_swap = *(int*)paquete->campos[3].dato;

                agregar_datos_a_pedido_lectura(id_pedido_swap, datos_swap, tam_datos_swap, LEER_DE_MEMORIA_SWAP);

                log_info(logger, "Recibidos datos de lectura de memory stick en socket %d para el pedido con ID %d", memory_stick->socket, id_pedido_swap);

                break;

            case LEER_DE_MEMORIA_COMPACTACION:

                char* datos_compactacion = (char*)paquete->campos[1].dato;
                int id_pedido_compactacion = *(int*)paquete->campos[2].dato;
                int tam_datos_compactacion = *(int*)paquete->campos[3].dato;

                agregar_datos_a_pedido_lectura(id_pedido_compactacion, datos_compactacion, tam_datos_compactacion, LEER_DE_MEMORIA_COMPACTACION);

                log_info(logger, "Recibidos datos de lectura de memory stick en socket %d para el pedido con ID %d", memory_stick->socket, id_pedido_compactacion);

                break;

            default:
                log_warning(logger, "Código de operación desconocido recibido de la memory stick en socket %d: %d", memory_stick->socket, codigo_operacion);
                break;
        }
        eliminar_paquete(paquete);
    }
}


//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funcion principal para manejar las peticiones de la swap en la memoria de datos y usuario

void* manejar_swap(t_swap* swap) {
    while (1) {
        Paquete* paquete = recibir_datos(swap->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos de la swap en socket %d", swap->socket);
            close(swap->socket);
            free(swap);
            return NULL;
        }

        int codigo_operacion = *(int*)paquete->campos[0].dato;

        switch (codigo_operacion)
        {
            case ENVIO_TAM_SWAP:

                swap->tam_swap = *(int*)paquete->campos[1].dato;
                swap->tam_bloque = *(int*)paquete->campos[2].dato;

                initialize_bitmap_structs();

                log_info(logger, "Recibido tamaño de swap: %d bytes y tamaño de bloque: %d bytes en socket %d", swap->tam_swap, swap->tam_bloque, swap->socket);

                break;
            case PEDIDO_LECTURA_SWAP:

                int num_bloque = *(int*)paquete->campos[1].dato;
                char* datos_bloque = (char*)paquete->campos[2].dato;

                t_bloque_segmento* bloque_segmento = obtener_bloque_segmento_segun_num_bloque(num_bloque, memoria_usuario_datos->tabla_proceso_desuspendiendose->bloques_segmentos);
                if (bloque_segmento == NULL){
                    break;
                }

                int pid = bloque_segmento->pid;
                int id_segmento = bloque_segmento->id_segmento;
                int tam_segmento_original = bloque_segmento->tam_segmento_original;
                
                t_list* bloques_del_segmento = obtener_bloques_de_segmento(pid, id_segmento);

                int indice = obtener_index_lista(bloques_del_segmento, bloque_segmento);

                list_destroy(bloques_del_segmento);

                if (indice == -1){
                    log_error(logger, "Error al encontrar el bloque de segmento con número de bloque %d en la lista de bloques del segmento con ID %d del PID %d", num_bloque, id_segmento, pid);
                    break;
                }

                int offset = indice * swap->tam_bloque;
                int bytes_restantes = tam_segmento_original - offset;
                int tam_a_escribir = (bytes_restantes > swap->tam_bloque) ? swap->tam_bloque : bytes_restantes;

                char* pid_str_swap = string_itoa(pid);

                t_contexto_proceso* contexto = dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str_swap);
                if (contexto == NULL) {
                    log_error(logger, "No se encontró el contexto para PID %d en la memoria de datos y usuario", pid);
                    free(pid_str_swap);
                    break;
                }
                
                t_segmento* segmento = obtener_segmento(id_segmento, contexto->tabla_segmentos->segmentos);
                if (segmento == NULL){
                    log_error(logger, "Error al encontrar el segmento con ID %d para el PID %d", id_segmento, pid);
                    break;
                }

                int direccion_fisica = segmento->inicio + offset;

                escribir_en_memoria(direccion_fisica, datos_bloque, tam_a_escribir, pid);

                marcar_bloque_libre(num_bloque);

                int ultimo_indice = list_size(memoria_usuario_datos->tabla_proceso_desuspendiendose->bloques_segmentos) - 1;

                t_bloque_segmento* ultimo_bloque = list_get(memoria_usuario_datos->tabla_proceso_desuspendiendose->bloques_segmentos, ultimo_indice);
                if (ultimo_bloque->num_bloque == num_bloque){
                    log_info(logger, "Todos los bloques del segmento con ID %d del PID %d han sido recibidos desde swap y escritos en memoria", id_segmento, pid);

                    list_clean_and_destroy_elements(memoria_usuario_datos->tabla_proceso_desuspendiendose->bloques_segmentos, free);
                    memoria_usuario_datos->tabla_proceso_desuspendiendose = NULL;

                    pthread_mutex_unlock(&memoria_usuario_datos->mutex_desuspension);
                }

                log_info(logger, "Bloque %d del segmento con ID %d del PID %d recibido desde swap y escrito en memoria en la dirección física %d", num_bloque, id_segmento, pid, direccion_fisica);

                break;

            default:
                log_warning(logger, "Código de operación desconocido recibido de la swap en socket %d: %d", swap->socket, codigo_operacion);
                break;
        }
    }
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones de inicialización y manejo de estructuras de memoria de datos y usuario

t_memoria_usuario_datos* memoria_usuario_datos = NULL;

void inicializar_memoria_usuario_datos() {

    memoria_usuario_datos = malloc(sizeof(t_memoria_usuario_datos));

    memoria_usuario_datos->lista_sticks = list_create();
    memoria_usuario_datos->lista_cpus = list_create();
    memoria_usuario_datos->lista_segmentos_libres = list_create();
    memoria_usuario_datos->lista_pedidos_lectura_io = list_create();
    memoria_usuario_datos->lista_pedidos_lectura_swap = list_create();
    memoria_usuario_datos->lista_pedidos_lectura_compactacion = list_create();

    memoria_usuario_datos->swap = NULL;

    memoria_usuario_datos->id_lectura_global = 0;
    memoria_usuario_datos->hilos_esperando_compactacion = 0;

    memoria_usuario_datos->tabla_proceso_desuspendiendose = NULL;

    pthread_mutex_init(&memoria_usuario_datos->mutex_desuspension, NULL);

    sem_init(&memoria_usuario_datos->sem_esperar_compactacion, 0, 0);
    sem_init(&memoria_usuario_datos->sem_esperar_segmento_compactacion, 0, 0);
    sem_init(&memoria_usuario_datos->sem_pedidos_lectura_compactacion, 0, 0);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones para manejo de Segmentacion

int tam_maximo_memoria (){

    int tam_max = 0;

    list_fold(memoria_usuario_datos->lista_sticks, &tam_max, _sum_tam_stick);

    return tam_max;
}

int tam_libre_memoria (){

    int tam_libre = 0;

    list_fold(memoria_usuario_datos->lista_segmentos_libres, &tam_libre, _sum_tam_segmento);

    return tam_libre;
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

void agregar_segmento_libre(int tam){

    t_segmento* segmento = malloc(sizeof(t_segmento));

    segmento->id = -1;
    segmento->inicio = tam_maximo_memoria() - tam;
    segmento->tam = tam;

    list_add(memoria_usuario_datos->lista_segmentos_libres, segmento);
    
    juntar_segmentos_vecinos(segmento);
}

t_segmento* obtener_segmento(int id_segmento, t_list* lista_segmentos){

    bool _es_segmento(void* ptr){
        t_segmento* segmento = (t_segmento*) ptr;
        return segmento->id == id_segmento;
    }

    return list_find(lista_segmentos, _es_segmento);
}

t_segmento* encontrar_segmento_asignable(int tam, t_list* lista_segmentos_libres){

    bool _es_segmento_asignable(void* ptr){
        t_segmento* segmento = (t_segmento*) ptr;
        return segmento->tam >= tam;
    }

    return list_find(lista_segmentos_libres, _es_segmento_asignable);
}

t_segmento* ocupar_segmento_libre(t_segmento* segmento_libre, int tam, int id){

    t_segmento* nuevo_segmento_ocupado = malloc(sizeof(t_segmento));

    nuevo_segmento_ocupado->inicio = segmento_libre->inicio;
    nuevo_segmento_ocupado->tam = tam;
    nuevo_segmento_ocupado->id = id;

    segmento_libre->inicio += tam;
    segmento_libre->tam -= tam;
    if (segmento_libre->tam == 0){
        list_remove_element(memoria_usuario_datos->lista_segmentos_libres, segmento_libre);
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

            list_sort(memoria_usuario_datos->lista_segmentos_libres, _menor_tam);

            break;

        case WORST_FIT:

            list_sort(memoria_usuario_datos->lista_segmentos_libres, _mayor_tam);

            break;

        default:
            return -1;   
    }

    segmento_asignable = encontrar_segmento_asignable(tam, memoria_usuario_datos->lista_segmentos_libres);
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

    char* pid_str = string_itoa(pid);
    
    pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

    t_contexto_proceso* contexto = dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str);

    pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

    if (contexto == NULL){
        log_error(logger, "No se encontró el contexto para PID %d en la memoria de datos y usuario", pid);
        free(pid_str);
        return -1;
    }

    pthread_mutex_lock(&contexto->mutex_contexto);

    list_add(contexto->tabla_segmentos->segmentos, ocupar_segmento_libre(segmento_asignable, tam, id));

    pthread_mutex_unlock(&contexto->mutex_contexto);

    free(pid_str);

    return 1;
}

void juntar_segmentos_vecinos(t_segmento* segmento){

    bool _es_vecino(void* ptr){

        t_segmento* segmento_actual = (t_segmento*) ptr;

        return (segmento_actual->inicio + segmento_actual->tam == segmento->inicio) ||
               (segmento->inicio + segmento->tam == segmento_actual->inicio);
    }

    t_list* lista_segmentos_vecinos = list_filter(memoria_usuario_datos->lista_segmentos_libres, _es_vecino);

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

    remover_y_eliminar_elementos_de_sublista(lista_segmentos_vecinos, memoria_usuario_datos->lista_segmentos_libres);

    list_destroy(lista_segmentos_vecinos);
}

void eliminar_segmento(int pid, int id_segmento){

    char* pid_str = string_itoa(pid);

    t_contexto_proceso* contexto = dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str);
    if (contexto == NULL){
        log_error(logger, "Error al encontrar el contexto del PID %d", pid);
        free(pid_str);
        return;
    }

    t_tabla_segmentos* tabla = contexto->tabla_segmentos;

    t_segmento* segmento_eliminar = obtener_segmento(id_segmento, tabla->segmentos);
    if (segmento_eliminar == NULL){
        log_error(logger, "Error al encontrar el segmento con ID %d para el PID %d", id_segmento, pid);
        return;
    }

    list_remove_element(tabla->segmentos, segmento_eliminar);

    segmento_eliminar->id = -1;

    list_add(memoria_usuario_datos->lista_segmentos_libres, segmento_eliminar);

    juntar_segmentos_vecinos(segmento_eliminar);
}

t_segmento* obtener_segmento_por_inicio(int inicio, t_list* lista_segmentos){

        bool _es_segmento_por_inicio(void* ptr_segmento){
        t_segmento* segmento = (t_segmento*) ptr_segmento;
        return segmento->inicio == inicio;
        }
         
        return list_find(lista_segmentos, _es_segmento_por_inicio);
}


t_info_busqueda obtener_info_por_inicio(int inicio) {

    t_info_busqueda resultado = { .contexto = NULL, .segmento = NULL };

    t_list* contextos = dictionary_elements(memoria_instrucciones_contextos->diccionario_contextos_ejecucion);

    for (int i = 0; i < list_size(contextos); i++) {
        t_contexto_proceso* contexto_actual = list_get(contextos, i);
        
        t_list* segmentos = contexto_actual->tabla_segmentos->segmentos; 

        t_segmento* segmento_encontrado = obtener_segmento_por_inicio(inicio, segmentos);
        if (segmento_encontrado != NULL) {
            resultado.contexto = contexto_actual;
            resultado.segmento = segmento_encontrado;
            break; 
        }
    }
    
    list_destroy(contextos);
    return resultado;
}

void compactacion(){

    int tam_lista = list_size(memoria_usuario_datos->lista_segmentos_libres);
    if (tam_lista == 0 || tam_lista == 1){
        return;
    }

    list_sort(memoria_usuario_datos->lista_segmentos_libres, _menor_inicio);

    pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

    while(list_size(memoria_usuario_datos->lista_segmentos_libres) > 1){

        t_segmento* segmento_inicial = (t_segmento*) list_get(memoria_usuario_datos->lista_segmentos_libres, 0);

        int limite = segmento_inicial->inicio + segmento_inicial->tam;

        t_info_busqueda info_segmento_a_compactar = obtener_info_por_inicio(limite);

        t_segmento* segmento_a_compactar = info_segmento_a_compactar.segmento;

        t_contexto_proceso* contexto_a_compactar = info_segmento_a_compactar.contexto;

        if(info_segmento_a_compactar.segmento == NULL){
            juntar_segmentos_vecinos(segmento_inicial);
            continue;
        }

        int pid = contexto_a_compactar->pid;

        leer_en_memoria(segmento_a_compactar->inicio, pid, segmento_a_compactar->tam, LEER_DE_MEMORIA_COMPACTACION, LEER_DE_MEMORIA_COMPACTACION);
        
        segmento_a_compactar->inicio = segmento_inicial->inicio;
        segmento_inicial->inicio = segmento_a_compactar->inicio + segmento_a_compactar->tam;
        
        sem_wait(&memoria_usuario_datos->sem_esperar_segmento_compactacion);
        
        t_pedido_lectura* pedido = (t_pedido_lectura*) list_remove(memoria_usuario_datos->lista_pedidos_lectura_compactacion, 0);
        
        escribir_en_memoria(segmento_a_compactar->inicio, pedido->datos, pedido->tam, pid);

        free(pedido->datos);
        free(pedido);
        
        sem_post(&memoria_usuario_datos->sem_pedidos_lectura_compactacion);
    }

    pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);
}


//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones sobre memoria fisica de los sticks

int obtener_inicio_stick(t_memory_stick* stick){

    int index = obtener_index_lista(memoria_usuario_datos->lista_sticks, stick);
    if(index == 0){
        return 0;
    }

    t_list* sublista = list_take(memoria_usuario_datos->lista_sticks, index);

    int inicio = 0;
    inicio = *(int*)list_fold(sublista, &inicio, _sum_tam_stick);

    list_destroy(sublista);

    return inicio;
}

t_memory_stick* obtener_stick_por_direccion_fisica(int direccion_fisica){

    bool _es_stick_por_direccion_fisica(void* ptr){

        t_memory_stick* stick = (t_memory_stick*) ptr;

        int stick_inicio = obtener_inicio_stick(stick);

        return direccion_fisica >= stick_inicio && direccion_fisica < (stick_inicio + stick->tam);
    }

    return list_find(memoria_usuario_datos->lista_sticks, _es_stick_por_direccion_fisica);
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

void leer_en_memoria(int direccion_fisica, int pid, int tam, int codigo_operacion, int tipo_lectura){

    t_pedido_lectura* pedido = crear_pedido_lectura(tam, pid, obtener_id_segmento_por_direccion_fisica(pid, direccion_fisica), tipo_lectura);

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
    
    char* pid_str = string_itoa(pid);

    t_contexto_proceso* contexto = dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str);
    if (contexto == NULL){
        log_error(logger, "Error al encontrar el contexto del PID %d", pid);
        return -1;
    }

    t_segmento* segmento = list_find(contexto->tabla_segmentos->segmentos, _es_segmento_por_direccion_fisica);
    if (segmento == NULL){
        log_error(logger, "Error al encontrar el segmento para la dirección física %d y el PID %d", direccion_fisica, pid);
        return -1;
    }

    return segmento->id;
}

t_pedido_lectura* crear_pedido_lectura(int tam, int pid, int id_segmento, int tipo_lectura){

    t_pedido_lectura* pedido = malloc(sizeof(t_pedido_lectura));

    pedido->id = memoria_usuario_datos->id_lectura_global++;
    pedido->datos = malloc(tam);
    pedido->tam = tam;
    pedido->pid = pid;
    pedido->id_segmento = id_segmento;
    pedido->bytes_recibidos = 0;

    switch(tipo_lectura){

        case LEER_DE_MEMORIA_IO:

            list_add(memoria_usuario_datos->lista_pedidos_lectura_io, pedido);

            break;

        case LEER_DE_MEMORIA_SWAP:

            list_add(memoria_usuario_datos->lista_pedidos_lectura_swap, pedido);

            break;

        case LEER_DE_MEMORIA_COMPACTACION:

            list_add(memoria_usuario_datos->lista_pedidos_lectura_compactacion, pedido);

            break;
            
        default:
            free(pedido->datos);
            free(pedido);
            return NULL;
    }

    return pedido;
}

void agregar_datos_a_pedido_lectura(int id_pedido, char* datos_nuevos, int tam_datos_nuevos,int codigo_operacion){

    bool _es_pedido(void* ptr){
        t_pedido_lectura* pedido = (t_pedido_lectura*) ptr;
        return pedido->id == id_pedido;
    }

    t_list* lista_pedidos;

    switch(codigo_operacion){

        case LEER_DE_MEMORIA_IO:

            lista_pedidos = memoria_usuario_datos->lista_pedidos_lectura_io;

            break;

        case LEER_DE_MEMORIA_SWAP:

            lista_pedidos = memoria_usuario_datos->lista_pedidos_lectura_swap;

            break;

        case LEER_DE_MEMORIA_COMPACTACION:

            lista_pedidos = memoria_usuario_datos->lista_pedidos_lectura_compactacion;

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

    if (pedido->bytes_recibidos == pedido->tam){

        log_info(logger, "Pedido de lectura con ID %d completado. Datos recibidos: %s", id_pedido, pedido->datos);

        switch (codigo_operacion)
        {

        case LEER_DE_MEMORIA_IO:

            enviar_datos_a_scheduler(id_pedido, pedido->datos);

            break;

        case LEER_DE_MEMORIA_SWAP:

            asignar_bloques_de_swap(id_pedido);

            break;

        case LEER_DE_MEMORIA_COMPACTACION:

            sem_post(&memoria_usuario_datos->sem_esperar_segmento_compactacion);

            sem_wait(&memoria_usuario_datos->sem_pedidos_lectura_compactacion);

            break;
            
        default:
            break;
        }
        
        list_remove_element(lista_pedidos, pedido);
        free(pedido->datos);
        free(pedido);
    }
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones auxiliares de calculos/condiciones para la memoria de datos y usuario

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

bool _menor_inicio(void* ptr1, void* ptr2){

    t_segmento* segmento1 = (t_segmento*) ptr1;
    t_segmento* segmento2 = (t_segmento*) ptr2;

    return segmento1->inicio < segmento2->inicio;
}

bool no_es_null(void* ptr){
    return ptr != NULL;
}

int obtener_index_lista(t_list* lista, void* elemento){

    for (int i = 0; i < list_size(lista); i++){

        if (list_get(lista, i) == elemento){
            return i;
        }
    }

    return -1;
}

void remover_y_eliminar_elementos_de_sublista(t_list* sublista, t_list* lista){
    void _remover_de_lista(void* elemento){
        list_remove_element(lista, elemento);
        free(elemento);
    }
    list_iterate(sublista, _remover_de_lista);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones de swap

void pedir_segmentos_para_mover_a_swap(char* pid){

    pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

    t_contexto_proceso* contexto = dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid);
    if (contexto == NULL){
        log_error(logger, "Error al encontrar el contexto del PID %d", atoi(pid));
        return;
    }

    pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

    for (int i = 0; i < list_size(contexto->tabla_segmentos->segmentos); i++){
        t_segmento* segmento = (t_segmento*) list_get(contexto->tabla_segmentos->segmentos, i);
        pedido_de_segmento_para_swap(segmento, atoi(pid));
    }
}

void pedido_de_segmento_para_swap(t_segmento* segmento, int pid){
    int tam = segmento->tam;
    int direccion_fisica = segmento->inicio;

    leer_en_memoria(direccion_fisica, pid, tam, LEER_DE_MEMORIA_SWAP, LEER_DE_MEMORIA_SWAP);
}


void asignar_bloques_de_swap(int id_pedido){

    bool _es_pedido(void* ptr){
        t_pedido_lectura* pedido = (t_pedido_lectura*) ptr;
        return pedido->id == id_pedido;
    }

    t_pedido_lectura* pedido = list_find(memoria_usuario_datos->lista_pedidos_lectura_swap, _es_pedido);
    if (pedido == NULL){
        log_error(logger, "Error al encontrar el pedido de lectura con ID %d", id_pedido);
        return;
    }

    char *pid_str = string_itoa(pedido->pid);
    
    t_contexto_proceso* contexto = dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str);
    free(pid_str);
    if (contexto == NULL){
        log_error(logger, "Error al encontrar el contexto del PID %d", pedido->pid);
        return;
    }

    if (contexto->tabla_segmentos == NULL){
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

        list_add(contexto->tabla_segmentos->bloques_segmentos, bloque_segmento);

        int bytes_restantes = pedido->tam - (i * memoria_usuario_datos->swap->tam_bloque);
        
        int tam_a_enviar = (bytes_restantes > memoria_usuario_datos->swap->tam_bloque) ? memoria_usuario_datos->swap->tam_bloque : bytes_restantes;

        char* direccion_inicio_lectura = pedido->datos + (i * memoria_usuario_datos->swap->tam_bloque);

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

    t_list* datos_a_enviar = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = PEDIDO_ESCRITURA_SWAP;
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

    enviar_paquete(memoria_usuario_datos->swap->socket, logger, datos_a_enviar, tipos);

    list_destroy(datos_a_enviar);
    list_destroy(tipos);
}


int cant_bloques_necesarios_para_segmento(int tam_segmento){
    int cant_bloques = tam_segmento / memoria_usuario_datos->swap->tam_bloque;
    if (tam_segmento % memoria_usuario_datos->swap->tam_bloque != 0){
        cant_bloques++;
    }
    return cant_bloques;
}

void initialize_bitmap_structs(){
    int cant_bloques = memoria_usuario_datos->swap->tam_swap / memoria_usuario_datos->swap->tam_bloque;
    int cant_bytes = cant_bloques / 8;
    if (cant_bloques % 8 != 0){
        cant_bytes++;
    }
    memoria_usuario_datos->swap->bitmap_data = calloc(cant_bytes, 1);
    if (memoria_usuario_datos->swap->bitmap_data == NULL) {
        return;
    }
    memoria_usuario_datos->swap->bitmap_bloques = bitarray_create_with_mode(memoria_usuario_datos->swap->bitmap_data, cant_bytes, LSB_FIRST);
    if (memoria_usuario_datos->swap->bitmap_bloques == NULL) {
        free(memoria_usuario_datos->swap->bitmap_data);
        return;
    }
    return;
}

int obtener_bloque_libre(){
    for (int i = 0; i < memoria_usuario_datos->swap->tam_swap / memoria_usuario_datos->swap->tam_bloque; i++){
        if (!bitarray_test_bit(memoria_usuario_datos->swap->bitmap_bloques, i)){
            return i;
        }
    }
    return -1;
}

int marcar_bloque_ocupado(int bloque){
    if (bloque < 0 || bloque >= memoria_usuario_datos->swap->tam_swap / memoria_usuario_datos->swap->tam_bloque){
        return -1;
    }
    bitarray_set_bit(memoria_usuario_datos->swap->bitmap_bloques, bloque);
    return 0;
}

int marcar_bloque_libre(int bloque){
    if (bloque < 0 || bloque >= memoria_usuario_datos->swap->tam_swap / memoria_usuario_datos->swap->tam_bloque){
        return -1;
    }
    bitarray_clean_bit(memoria_usuario_datos->swap->bitmap_bloques, bloque);
    return 0;
}

void crear_hilo_desuspension(int pid){
    pthread_t hilo_desuspension;
    pthread_create(&hilo_desuspension, NULL, (void*) desuspender_proceso, (void*) (intptr_t) pid);
    pthread_detach(hilo_desuspension);
}

void desuspender_proceso(int pid){

    pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

    char* pid_str = string_itoa(pid);

    t_contexto_proceso* contexto = dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str);
    free(pid_str);
    pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

    if (contexto == NULL){
        log_error(logger, "Error al encontrar el contexto del PID %d", pid);
        return;
    }
    pthread_mutex_lock(&memoria_usuario_datos->mutex_desuspension);

    memoria_usuario_datos->tabla_proceso_desuspendiendose = contexto->tabla_segmentos;

    t_list* segmentos_unicos = obtener_segmentos_unicos_en_bloques(contexto->tabla_segmentos->bloques_segmentos);

    for (int i = 0; i < list_size(segmentos_unicos); i++){

        t_bloque_segmento* bloque_segmento = (t_bloque_segmento*) list_get(segmentos_unicos, i);

        int pid = bloque_segmento->pid;
        int id_segmento = bloque_segmento->id_segmento;
        int tam_segmento_original = bloque_segmento->tam_segmento_original;

        int resultado = asignar_segmento(tam_segmento_original, pid, id_segmento);

        if (resultado == 2){
            log_info(logger, "Se solicitó compactación para el PID %d y el segmento %d", pid, id_segmento);
            memoria_usuario_datos->hilos_esperando_compactacion++;
            sem_wait(&memoria_usuario_datos->sem_esperar_compactacion);
            memoria_usuario_datos->hilos_esperando_compactacion--;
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

    enviar_paquete(memoria_usuario_datos->swap->socket, logger, datos, tipos);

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

t_bloque_segmento* obtener_bloque_segmento_segun_num_bloque(int num_bloque, t_list* lista_bloques_segmentos){
    bool _es_bloque(void* ptr){
        t_bloque_segmento* bloque = (t_bloque_segmento*) ptr;
        return bloque->num_bloque == num_bloque;
    }
    return list_find(lista_bloques_segmentos, _es_bloque);
}

t_list* obtener_bloques_de_segmento(int pid, int id_segmento){
    char* pid_str = string_itoa(pid);

    pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

    t_tabla_segmentos* tabla = ((t_contexto_proceso*) dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str))->tabla_segmentos;
    free(pid_str);

    pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

    bool _es_bloque_de_segmento(void* ptr){
        t_bloque_segmento* bloque = (t_bloque_segmento*) ptr;
        return bloque->id_segmento == id_segmento && bloque->pid == pid;
    }
    
    return list_filter(tabla->bloques_segmentos, _es_bloque_de_segmento);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones de envio y recepcion de datos entre la memoria de datos y usuario y las CPUs

void enviar_datos_segmento(int socket, t_segmento* segmento, t_log* logger) {

    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = DEVOLVER_DATOS_SEGMENTO;
    int tipo_codigo_operacion = INT;
    int tipo_inicio_segmento = INT;
    int tipo_tam_segmento = INT;

    int inicio_segmento = segmento->inicio;
    int tam_segmento = segmento->tam;


    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);


    list_add(datos, &inicio_segmento);
    list_add(tipos, &tipo_inicio_segmento);


    list_add(datos, &tam_segmento);
    list_add(tipos, &tipo_tam_segmento);

    enviar_paquete(socket, logger, datos, tipos);

    list_destroy(datos);
    list_destroy(tipos);
}

void envio_mstick_a_cpus(int tam){

    int cant_cpus = list_size(memoria_instrucciones_contextos->lista_cpus);

    for(int i = 0; i < cant_cpus; i++){
        t_cpu* cpu = list_get(memoria_instrucciones_contextos->lista_cpus, i);

        enviar_mstick_con_tamaño(cpu->socket, tam);
    }
}

void enviar_mstick_con_tamaño(int socket, int tam_stick){
    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = AVISO_NUEVA_MEMORY_STICK;
    int tipo_codigo_operacion = INT;
    int tipo_tam = INT;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);

    list_add(datos, &tam_stick);
    list_add(tipos, &tipo_tam);

    enviar_paquete(socket, logger, datos, tipos);

    list_destroy(datos);
    list_destroy(tipos);
}

void enviar_tam_max_segmento(int socket){
    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = ENVIAR_TAM_MAX_SEGMENTO;
    int tipo_codigo_operacion = INT;
    int tipo_tam_max_segmento = INT;

    int tam_max_segmento = configuracion->segment_max_size;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);

    list_add(datos, &tam_max_segmento);
    list_add(tipos, &tipo_tam_max_segmento);

    enviar_paquete(socket, logger, datos, tipos);
    
    list_destroy(datos);
    list_destroy(tipos);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones de envio y recepcion de datos entre la memoria de datos y usuario y los Sticks de memoria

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

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones de envio y recepcion de datos entre la memoria de datos y usuario y el Kernel Scheduler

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

    enviar_paquete(memoria_usuario_datos->kernel_scheduler->socket, logger, datos_a_enviar, tipos);

    list_destroy(datos_a_enviar);
    list_destroy(tipos);
}

void avisar_a_scheduler_de_compactacion(){
    t_list* datos_a_enviar = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = COMPACTACION;
    int tipo_codigo = INT;

    list_add(datos_a_enviar, &codigo_operacion);
    list_add(tipos, &tipo_codigo);

    enviar_paquete(memoria_usuario_datos->kernel_scheduler->socket, logger, datos_a_enviar, tipos);
    
    list_destroy(datos_a_enviar);
    list_destroy(tipos);
}

void avisar_fin_de_compactacion_a_scheduler() {
    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = FIN_COMPACTACION;
    int tipo_codigo = INT;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo);

    enviar_paquete(memoria_usuario_datos->kernel_scheduler->socket, logger, datos, tipos);

    list_destroy(datos);
    list_destroy(tipos);
}

void enviar_tam_a_scheduler(int tam) {
    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = AMPLIACION_TAM;
    TipoDato tipo_codigo_operacion = INT;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);

    list_add(datos, &tam);
    list_add(tipos, &tipo_codigo_operacion);

    enviar_paquete(memoria_usuario_datos->kernel_scheduler->socket, logger, datos, tipos);

    list_destroy(datos);
    list_destroy(tipos);
}

void protocolo_desconexion_memory_stick(t_memory_stick* memory_stick) {

    log_info(logger, "Desconexión de la memory stick en socket %d", memory_stick->socket);

    close(memory_stick->socket);
    free(memory_stick);

    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = DESCONEXION_MEMORY_STICK;
    TipoDato tipo_codigo_operacion = INT;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);

    enviar_paquete(memoria_usuario_datos->kernel_scheduler->socket, logger, datos, tipos);
    
    list_destroy(datos);
    list_destroy(tipos);
}