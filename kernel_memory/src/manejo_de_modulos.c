#include <headers/manejo_de_modulos.h>

// Funcion principal para manejar las peticiones de la CPU en la memoria de instrucciones y contextos

void manejar_peticiones_cpu(t_cpu* cpu) {

    Paquete* paquete = NULL;
    int pid = 0;
    char* pid_str = NULL;
    t_contexto_proceso* contexto = NULL;
    t_segmento* segmento = NULL;
    int id_segmento = 0;
    log_info(logger, "Envio de memory sticks a cpu");
    enviar_msticks_a_cpu(cpu);
    enviar_tam_max_segmento(cpu->socket);

    while(cpu->conectada){       

        paquete = recibir_datos(cpu->socket, logger);
        if(paquete == NULL){
            desconectar_cpu(cpu);
            return;
        }

        int codigo_operacion = *(int*)paquete->campos[0].dato;

        switch (codigo_operacion)
        {
            case PEDIDO_INSTRUCCION:

                pid = *(int*)paquete->campos[1].dato;
                int pc = *(int*)paquete->campos[2].dato;

                pid_str = string_itoa(pid);

                pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                contexto = dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str);
                if (contexto == NULL) {
                    log_error(logger, "Error de contexto para proceso con PID %d en CPU socket %d", pid, cpu->socket);
                    pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);
                    abortar_proceso_memoria(pid, pid_str, cpu->socket);
                    break;
                }

                pthread_mutex_lock(&contexto->mutex_contexto);

                pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                char* instruccion = obtener_instruccion(contexto, pc);
                if(instruccion == NULL){
                    log_error(logger, "Instrucción no encontrada para proceso con PID %d en CPU socket %d", pid, cpu->socket);
                    pthread_mutex_unlock(&contexto->mutex_contexto);
                    abortar_proceso_memoria(pid, pid_str, cpu->socket);
                    break;
                }

                pthread_mutex_unlock(&contexto->mutex_contexto);

                log_info(logger, "## PID: %d - Obtener instruccion: %d - Instruccion: %s", pid, pc, instruccion);

                enviar_instruccion(cpu->socket, instruccion);

                break;
            
            case PEDIDO_CONTEXTO:

                pid = *(int*)paquete->campos[1].dato;

                pid_str = string_itoa(pid);

                pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                contexto = dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str);
                if (contexto == NULL) {
                    log_error(logger, "Error de contexto para proceso con PID %d", pid);
                    pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);
                    abortar_proceso_memoria(pid, pid_str, cpu->socket);
                    break;
                }

                pthread_mutex_lock(&contexto->mutex_contexto);

                pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                enviar_contexto(contexto, cpu->socket, logger);
                log_info(logger, "Contexto enviado %s", pid_str);
                pthread_mutex_unlock(&contexto->mutex_contexto);

                break;

            case ACTUALIZAR_CONTEXTO:

                pid = *(int*)paquete->campos[1].dato;
                pid_str = string_itoa(pid);

                pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                contexto = dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str);
                if (contexto == NULL) {
                    log_error(logger, "Error de contexto para proceso con PID %d", pid);
                    pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);
                    abortar_proceso_memoria(pid, pid_str, cpu->socket);
                    break;
                }

                pthread_mutex_lock(&contexto->mutex_contexto);

                pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                actualizar_contexto(paquete, contexto);

                pthread_mutex_unlock(&contexto->mutex_contexto);

                log_info(logger, "Contexto de proceso con PID %d actualizado desde CPU socket %d", pid, cpu->socket);

                break;

            case PEDIDO_DATOS_SEGMENTO:

                pid = *(int*)paquete->campos[1].dato;
                id_segmento = *(int*)paquete->campos[2].dato;

                pid_str = string_itoa(pid);

                pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                t_contexto_proceso* contexto = dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str);
                if (contexto == NULL) {
                    log_error(logger, "Error de contexto para proceso con PID %d", pid);
                    pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);
                    abortar_proceso_memoria(pid, pid_str, cpu->socket);
                    break;
                }
                
                pthread_mutex_lock(&contexto->mutex_contexto);

                pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                segmento = obtener_segmento(id_segmento, contexto->tabla_segmentos->segmentos);
                if (segmento == NULL) {
                    log_error(logger, "No se encontró el segmento con ID %d para PID %d en la memoria de datos y usuario", id_segmento, pid);
                    pthread_mutex_unlock(&contexto->mutex_contexto);
                    abortar_proceso_memoria(pid, pid_str, cpu->socket);
                    break;
                }

                enviar_datos_segmento(cpu->socket, segmento, logger);

                pthread_mutex_unlock(&contexto->mutex_contexto);

                break;
            case AVISO_NUEVA_MEMORY_STICK:
                log_info(logger, "Recibida respuesta de cpu de envio de memory stick");
                break;
            default:
                log_warning(logger, "Código de operación desconocido recibido de la CPU en socket %d: %d", cpu->socket, codigo_operacion);
        }

        if (pid_str != NULL) {
            free(pid_str);
            pid_str = NULL;
        }
        if (paquete != NULL) {
            eliminar_paquete(paquete);
            paquete = NULL;
        }
    }
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funcion principal para manejar las peticiones del Kernel Scheduler en la memoria de datos y usuario

void manejar_peticiones_kernel_scheduler(t_kernel_scheduler* kernel_scheduler) {

    Paquete* paquete = NULL;
    int codigo_operacion = 0;
    int pid = 0;
    char* pid_str = NULL;
    int tam_segmento = 0;
    int direccion_fisica = 0;
    int id_segmento = 0;
    char* path_programa = NULL;
    t_contexto_proceso* contexto = NULL;

    while(true){

        paquete = recibir_datos(kernel_scheduler->socket, logger);
        if(paquete == NULL){
            desconectar_kernel_scheduler(kernel_scheduler);
            return;
        }

        codigo_operacion = *(int*)paquete->campos[0].dato;

        switch (codigo_operacion)
        {
            case CREAR_PROCESO:

                log_info(logger, "Código de operación CREAR_PROCESO recibido del kernel scheduler en socket %d", kernel_scheduler->socket);

                pid = *(int*)paquete->campos[1].dato;
                path_programa = (char*)paquete->campos[2].dato;
                
                contexto = crear_contexto_proceso(pid, path_programa);
                if (contexto == NULL) {
                    log_error(logger, "Error al crear contexto para PID %d", pid);
                    enviar_confirmacion_proceso_creado(kernel_scheduler->socket, pid, false);
                    break;
                }

                pid_str = string_itoa(pid);

                pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                dictionary_put(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str, contexto);

                pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                log_info(logger, "## PID: %d - Proceso Creado", pid);

                enviar_confirmacion_proceso_creado(kernel_scheduler->socket, pid, true);
                
                loggear_estado_contextos();

                break;

            case ELIMINAR_PROCESO:

                pid = *(int*)paquete->campos[1].dato;

                pid_str = string_itoa(pid);

                eliminar_proceso(pid_str);

                loggear_estado_de_memoria();

                loggear_estado_contextos();

                break;

            case CREAR_SEGMENTO:

                pid = *(int*)paquete->campos[1].dato;
                id_segmento = *(int*)paquete->campos[2].dato;
                tam_segmento = *(int*)paquete->campos[3].dato;

                
                int resultado_segmento = asignar_segmento(tam_segmento, pid, id_segmento);

                if(resultado_segmento == 0){
                    log_info(logger, "## PID: %d - Segmento Creado %d - Tamaño: %d", pid, id_segmento, tam_segmento);
                    avisar_a_scheduler_de_asignacion_segmento(pid, resultado_segmento);
                }
                else if(resultado_segmento == -1){
                    log_error(logger, "No hay suficiente espacio libre en memoria para el tamaño solicitado: %d", tam_segmento);
                    avisar_a_scheduler_de_asignacion_segmento(pid, resultado_segmento);
                }
                else if(resultado_segmento == 2){
                    log_info(logger, "Se solicitó compactación para el PID %d y el segmento %d", pid, id_segmento);
                }

                loggear_estado_de_memoria();

                loggear_estado_contextos();

                break;

            case ELIMINAR_SEGMENTO:

                pid = *(int*)paquete->campos[1].dato;
                id_segmento = *(int*)paquete->campos[2].dato;

                int resultado = eliminar_segmento(pid, id_segmento);
                
                loggear_estado_de_memoria();

                loggear_estado_contextos();

                enviar_eliminacion_segmento(pid, resultado);

                break;

            case PONER_SWAP:

                pid = *(int*)paquete->campos[1].dato;

                pid_str = string_itoa(pid);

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

                leer_en_memoria(direccion_fisica, pid, tam, LEER_DE_MEMORIA_IO, LEER_DE_MEMORIA_IO);

                break;

            case PEDIDO_ESCRITURA_IO:

                pid = *(int*)paquete->campos[1].dato;
                direccion_fisica = *(int*)paquete->campos[2].dato;
                tam = *(int*)paquete->campos[3].dato;
                char* datos = (char*)paquete->campos[4].dato;

                escribir_en_memoria(direccion_fisica, datos, tam, pid);

                avisar_fin_escritura_io(pid);

                break;
            
            case COMPACTACION:

                log_info(logger, "Kernel desalojo cpus para compactación");

                compactacion();
                
                if (memoria_usuario_datos->hilos_esperando_compactacion > 0) {
                    sem_post(&memoria_usuario_datos->sem_esperar_compactacion);
                }

                avisar_fin_de_compactacion_a_scheduler();

                loggear_estado_de_memoria();

                break;

            default:
                log_warning(logger, "Código de operación desconocido recibido del kernel scheduler en socket %d: %d", kernel_scheduler->socket, codigo_operacion);
                break;
        }

        if (pid_str != NULL) {
            free(pid_str);
            pid_str = NULL;
        }
        if (paquete != NULL) {
            eliminar_paquete(paquete);
            paquete = NULL;
        }

    }

    return;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funcion principal para manejar las peticiones de las memory sticks en la memoria de datos y usuario

void* manejar_peticiones_memory_stick(t_memory_stick* memory_stick) {
    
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
                log_info(logger, "## Memory Stick de tamaño %d Conectada", memory_stick->tam);
                enviar_tam_a_scheduler(tam);
                
                envio_mstick_a_cpus(memory_stick->tam);

                loggear_estado_de_memoria();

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
                
            case CONFIRMACION_ESCRITURA:{
                log_info(logger, "Recibida confirmacion de escritura de memory stick en socket %d", memory_stick->socket);
                sem_post(&memoria_usuario_datos->sem_esperar_escritura);
                break;
            }

            default:
                log_warning(logger, "Código de operación desconocido recibido de la memory stick en socket %d: %d", memory_stick->socket, codigo_operacion);
                break;
        }
        eliminar_paquete(paquete);
    }
}


//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funcion principal para manejar las peticiones de la swap en la memoria de datos y usuario

void* manejar_peticiones_swap(t_swap* swap) {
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

                free(pid_str_swap);

                if (contexto == NULL) {
                    log_error(logger, "No se encontró el contexto para PID %d en la memoria de datos y usuario", pid);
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

