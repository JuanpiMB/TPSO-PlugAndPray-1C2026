#include <headers/memoria_datos_usuario.h>

// Funcion principal para manejar las peticiones de la CPU en la memoria de datos y usuario

void manejar_cpu_memoria_usuario(t_cpu* cpu) {

    Paquete* paquete = NULL;
    int codigo_operacion = 0;
    int pid = 0;
    char* pid_str = NULL;
    int id_segmento = 0;
    t_contexto_proceso* contexto = NULL;
    t_segmento* segmento = NULL;

    while(cpu->conectada){

        paquete = recibir_datos(cpu->socket, logger);
        if(paquete == NULL){
            log_error(logger, "Error al recibir datos de la CPU en socket %d", cpu->socket);
            goto desconexion_de_cpu;
        }

        codigo_operacion = *(int*)paquete->campos[0].dato;

        switch (codigo_operacion)
        {
            case PEDIDO_DATOS_SEGMENTO:

                pid = *(int*)paquete->campos[1].dato;
                id_segmento = *(int*)paquete->campos[2].dato;

                pid_str = string_itoa(pid);

                pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                t_contexto_proceso* contexto = dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str);
                if (contexto == NULL) {
                    log_error(logger, "No se encontró el contexto para PID %d en la memoria de datos y usuario", pid);
                    pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);
                    goto limpieza_paquete;
                }
                
                pthread_mutex_lock(&contexto->mutex_contexto);

                pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                segmento = obtener_segmento(id_segmento, contexto->tabla_segmentos->segmentos);
                if (segmento == NULL) {
                    log_error(logger, "No se encontró el segmento con ID %d para PID %d en la memoria de datos y usuario", id_segmento, pid);
                    pthread_mutex_unlock(&contexto->mutex_contexto);
                    goto limpieza_paquete;
                }

                enviar_datos_segmento(cpu->socket, segmento, logger);

                pthread_mutex_unlock(&contexto->mutex_contexto);

                break;

            case PEDIDO_TRADUCCION_LOGICA:
                
                pid = *(int*)paquete->campos[1].dato;
                id_segmento = *(int*)paquete->campos[2].dato;
                int direccion_fisica = *(int*)paquete->campos[3].dato;

                break;

            default:
                log_error(logger, "Codigo de operacion desconocido %d recibido de la CPU en socket %d", codigo_operacion, cpu->socket);
                break;
        }

        free(pid_str);
        pid_str = NULL;

        eliminar_paquete(paquete);
        paquete = NULL;
    }
    return;

    desconexion_de_cpu:

        list_remove_element(memoria_instrucciones_contextos->lista_cpus, cpu);

        log_info(logger, "CPU desconectada en socket %d", cpu->socket);

        close(cpu->socket);
        free(cpu);

        return;

    limpieza_paquete:
        eliminar_paquete(paquete);
        paquete = NULL;

}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funcion principal para manejar las peticiones del Kernel Scheduler en la memoria de datos y usuario

void manejar_kernel_scheduler_memoria_usuario(t_kernel_scheduler* kernel_scheduler) {

    Paquete* paquete = NULL;
    int codigo_operacion = 0;
    int pid = 0;
    char* pid_str = NULL;

    while(true){

        paquete = recibir_datos(kernel_scheduler->socket, logger);
        if(paquete == NULL){
            log_error(logger, "Error al recibir datos del Kernel Scheduler en socket %d", kernel_scheduler->socket);
            goto desconexion_kernel_scheduler;
        }

        codigo_operacion = *(int*)paquete->campos[0].dato;

        switch (codigo_operacion)
        {
            case CREAR_SEGMENTO:

                break;

            case ELIMINAR_SEGMENTO:

                break;

            case PONER_SWAP:

                break;

            case SACAR_SWAP:

                break;

            case PEDIDO_LECTURA_IO:

                break;

            case PEDIDO_ESCRITURA_IO:

                break;
            
            case COMPACTACION:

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
    
    juntar_segmentos_vecinos(&segmento);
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

        leer_en_memoria(segmento_a_compactar->inicio, pid, segmento_a_compactar->tam, LEER_DE_MEMORIA_COMPACTACION);
        
        segmento_a_compactar->inicio = segmento_inicial->inicio;
        segmento_inicial->inicio = segmento_a_compactar->inicio + segmento_a_compactar->tam;
        
        sem_wait(&sem_esperar_segmento_compactacion);
        
        t_pedido_lectura* pedido = (t_pedido_lectura*) list_remove(memoria_usuario_datos->lista_pedidos_lectura_compactacion, 0);
        
        escribir_en_memoria(segmento_a_compactar->inicio, pedido->datos, pedido->tam, pid);

        free(pedido->datos);
        free(pedido);
        
        sem_post(&sem_pedidos_lectura_compactacion);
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

    t_contexto_proceso* contexto = obtener_contexto_proceso(pid);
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

    pedido->id = id_lectura_global++;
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

    enviar_paquete(kernel_scheduler->socket, logger, datos_a_enviar, tipos);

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

    enviar_paquete(kernel_scheduler->socket, logger, datos_a_enviar, tipos);
    
    list_destroy(datos_a_enviar);
    list_destroy(tipos);
}