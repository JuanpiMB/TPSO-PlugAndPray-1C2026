#include <headers/cpu_handler.h>

pthread_mutex_t mutex_pid;

/**
 * Hilo que atiende los mensajes de una CPU ya conectada.
 * La CPU ya fue agregada a la lista global en conexion.c.
 */
void* manejar_cpu(t_cpu* cpu) {
    log_info(logger, "Manejando conexión con CPU %d en socket %d", cpu->identificador, cpu->socket);
    
    while (1) {
        Paquete* paquete = recibir_datos(cpu->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos de la CPU %d en socket %d", cpu->identificador, cpu->socket);
            // Eliminar la CPU de la lista
            pthread_mutex_lock(&mutex_cpus);
            list_remove_element(lista_cpus, cpu);
            pthread_mutex_unlock(&mutex_cpus);
            close(cpu->socket);
            free(cpu);
            return NULL;
        }
        
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion) {
            case ENVIO_PCB:{
                int pid = *(int*)paquete->campos[1].dato;
                int motivo = *(int*)paquete->campos[2].dato;
                
                log_info(logger, "ENVIO_PCB recibido de CPU %d", cpu->identificador);
                recibir_pcb(pid, motivo, cpu);
                break;
            }
            case SYSCALL_INIT_PROC: {
                int pid = *(int*)paquete->campos[1].dato;
                char* path_programa = strdup((char*)paquete->campos[2].dato);
                int prioridad = atoi((char*)paquete->campos[3].dato);
                
                log_info(logger, "SYSCALL_INIT_PROC recibido de CPU %d - PID: %d", cpu->identificador, pid);
                crear_proceso(path_programa, prioridad);
                free(path_programa);

                t_pcb* pcb_llamador = buscar_pcb_activo(pid);
                if (pcb_llamador != NULL) {
                    log_info(logger, "## %d - Pasa del estado EXEC al estado READY", pid);
                    encolar_en_ready(pcb_llamador);
                } else {
                    log_error(logger, "SYSCALL_INIT_PROC: no se encontró el PCB del proceso llamador (PID %d)", pid);
                }

                liberar_cpu(cpu);
                break;
            }
            case SYSCALL_EXIT: {
                int pid = *(int*)paquete->campos[1].dato;
                log_info(logger, "SYSCALL_EXIT recibido de CPU %d - PID: %d", cpu->identificador, pid);
                
                t_pcb* pcb = buscar_y_remover_de_exec(pid);
                if (pcb == NULL) {
                    log_error(logger, "SYSCALL_EXIT: PID %d no encontrado en EXEC", pid);
                } else {
                    mutex_liberar_todos(pid);
                    enviar_eliminar_proceso(pcb->pid);
                    free(pcb->path_programa);
                    free(pcb);
                }
                liberar_cpu(cpu);
                break;
            }
            case SYSCALL_MUTEX_CREATE: {
                int pid = *(int*)paquete->campos[1].dato;
                char* nombre_mutex = strdup((char*)paquete->campos[2].dato);
                log_info(logger, "SYSCALL_MUTEX_CREATE recibido de CPU %d - PID: %d, Mutex: %s", cpu->identificador, pid, nombre_mutex);

                t_pcb* pcb = buscar_y_remover_de_exec(pid);
                if (pcb == NULL) {
                    log_error(logger, "SYSCALL_MUTEX_CREATE: PID %d no encontrado en EXEC", pid);
                    free(nombre_mutex);
                    break;
                }

                mutex_crear(nombre_mutex, pid);
                free(nombre_mutex); // mutex_crear ya se guardó su propia copia

                pthread_mutex_lock(&mutex_exec);
                list_add(estados->lista_exec, pcb);
                pthread_mutex_unlock(&mutex_exec);
                pthread_mutex_lock(&cpu->mutex_envio);
                enviar_pcb(pcb, cpu->socket, logger);
                pthread_mutex_unlock(&cpu->mutex_envio);

                break;
            }
            case SYSCALL_MUTEX_LOCK: {
                int pid = *(int*)paquete->campos[1].dato;
                char* nombre_mutex = strdup((char*)paquete->campos[2].dato);
                log_info(logger, "SYSCALL_MUTEX_LOCK recibido de CPU %d - PID: %d, Mutex: %s", cpu->identificador, pid, nombre_mutex);

                t_pcb* pcb = buscar_y_remover_de_exec(pid);

                if (pcb == NULL) {
                    log_error(logger, "SYSCALL_MUTEX_LOCK: PID %d no encontrado en EXEC", pid);
                    free(nombre_mutex);
                    break;
                }

                t_resultado_lock resultado = mutex_tomar(nombre_mutex, pcb);
                free(nombre_mutex);

                if (resultado != MUTEX_ENCOLADO) {
                    encolar_en_ready(pcb); // tomado o inexistente: sigue su curso
                }
                // si quedó ENCOLADO, mutex_tomar ya lo guardó en la cola internamente
                
                liberar_cpu(cpu);
                break;
            }
            case SYSCALL_MUTEX_UNLOCK: {
                int pid = *(int*)paquete->campos[1].dato;
                char* nombre_mutex = strdup((char*)paquete->campos[2].dato);
                log_info(logger, "SYSCALL_MUTEX_UNLOCK recibido de CPU %d - PID: %d, Mutex: %s", cpu->identificador, pid, nombre_mutex);

                t_pcb* pcb = buscar_y_remover_de_exec(pid);
                if (pcb == NULL) {
                    log_error(logger, "SYSCALL_MUTEX_UNLOCK: PID %d no encontrado en EXEC", pid);
                    free(nombre_mutex);
                    break;
                }

                bool ok;
                t_pcb* siguiente = mutex_liberar(nombre_mutex, pcb, &ok);
                free(nombre_mutex);

                if (siguiente != NULL) {
                    encolar_en_ready(siguiente);
                }

                pthread_mutex_lock(&mutex_exec);
                list_add(estados->lista_exec, pcb);
                pthread_mutex_unlock(&mutex_exec);
                pthread_mutex_lock(&cpu->mutex_envio);
                enviar_pcb(pcb, cpu->socket, logger);
                pthread_mutex_unlock(&cpu->mutex_envio);

                break;
            }
            case SYSCALL_MEM_ALLOC: {
                int pid = *(int*)paquete->campos[1].dato;
                int id_segmento = atoi((char*)paquete->campos[2].dato);
                int tamano = atoi((char*)paquete->campos[3].dato);
                log_info(logger, "SYSCALL_MEM_ALLOC recibido de CPU %d - PID: %d", cpu->identificador, pid);

                t_pcb* pcb = buscar_y_remover_de_exec(pid);
                if (pcb == NULL) {
                    log_error(logger, "SYSCALL_MEM_ALLOC: PID %d no encontrado en EXEC", pid);
                    break;
                }

                agregar_pedido_mem_alloc(pid, pcb, cpu);
                enviar_mem_alloc_km(pid, id_segmento, tamano);
                liberar_cpu(cpu);
                break;
            }
            case SYSCALL_MEM_FREE: {
                int pid = *(int*)paquete->campos[1].dato;
                //int id_segmento = atoi((char*)paquete->campos[2].dato);
                log_info(logger, "SYSCALL_MEM_FREE recibido de CPU %d - PID: %d", cpu->identificador, pid);
                break;
            }
            case SYSCALL_SLEEP: {
                int pid = *(int*)paquete->campos[1].dato;
                int tiempo = atoi((char*)paquete->campos[2].dato);
                log_info(logger, "SYSCALL_SLEEP recibido de CPU %d - PID: %d, Tiempo: %d", cpu->identificador, pid, tiempo);

                t_pcb* pcb = buscar_y_remover_de_exec(pid);
                if (pcb == NULL) {
                    log_error(logger, "SYSCALL_SLEEP: PID %d no encontrado en EXEC", pid);
                    break;
                }

                /*pthread_mutex_lock(&mutex_block);
                list_add(estados->lista_block, pcb);
                pthread_mutex_unlock(&mutex_block);
                log_info(logger, "## %d - Pasa del estado EXEC al estado BLOCKED", pcb->pid);
                */

                ingresar_proceso_a_block(pcb);

                bool enviado = envio_paquete_io_sleep(pid, tiempo);
                if (!enviado) {
                    log_error(logger, "Envio de Syscall Sleep a la IO: %d Fallido", io_sleep->socket);
                }

                liberar_cpu(cpu);
                break;
            }
            case SYSCALL_STDOUT: {
                int pid = *(int*)paquete->campos[1].dato;
                int direccion_fisica = *(int*)paquete->campos[2].dato;
                int tamano = *(int*)paquete->campos[3].dato;
                log_info(logger, "SYSCALL_STDOUT recibido de CPU %d - PID: %d", cpu->identificador, pid);

                t_pcb* pcb = buscar_y_remover_de_exec(pid);
                if (pcb == NULL) {
                    log_error(logger, "SYSCALL_STDOUT: PID %d no encontrado en EXEC", pid);
                    break;
                }

                /*pthread_mutex_lock(&mutex_block);
                list_add(estados->lista_block, pcb);
                pthread_mutex_unlock(&mutex_block);
                log_info(logger, "## %d - Pasa del estado EXEC al estado BLOCKED", pcb->pid);*/

                ingresar_proceso_a_block(pcb);

                envio_pedido_lectura_KM(pid, direccion_fisica, tamano);
                
                liberar_cpu(cpu);
                break;
            }
            case SYSCALL_STDIN: {
                int pid = *(int*)paquete->campos[1].dato;
                int direccion_fisica = *(int*)paquete->campos[2].dato;
                int tamano = *(int*)paquete->campos[3].dato;
                log_info(logger, "SYSCALL_STDIN recibido de CPU %d - PID: %d", cpu->identificador, pid);

                t_pcb* pcb = buscar_y_remover_de_exec(pid);
                if (pcb == NULL) {
                    log_error(logger, "SYSCALL_STDIN: PID %d no encontrado en EXEC", pid);
                    break;
                }

                /*pthread_mutex_lock(&mutex_block);
                list_add(estados->lista_block, pcb);
                pthread_mutex_unlock(&mutex_block);
                log_info(logger, "## %d - Pasa del estado EXEC al estado BLOCKED", pcb->pid);*/

                ingresar_proceso_a_block(pcb);

                agregar_pedido_stdin(pid, direccion_fisica, tamano);
                envio_paquete_io_stdin(pid, tamano);

                liberar_cpu(cpu);
                break;
            }
            default:
                log_warning(logger, "Código de operación desconocido de CPU %d: %d", cpu->identificador, codigo_operacion);
                break;
        }
        eliminar_paquete(paquete);
    }
    return NULL;
}

/**
 * Crea un nuevo proceso (PCB) y lo agrega a la cola de NEW.
 * @param path_programa Ruta al archivo de instrucciones.
 * @param prioridad Prioridad del proceso (0 = máxima).
 */
void crear_proceso(char* path_programa, int prioridad) {
    t_pcb* pcb = malloc(sizeof(t_pcb));
    pthread_mutex_lock(&mutex_pid);
    pcb->pid = proximo_pid++;
    pthread_mutex_unlock(&mutex_pid);
    pcb->prioridad = prioridad;
    pcb->prioridad_efectiva = prioridad;
    pcb->path_programa = strdup(path_programa);
    sem_init(&pcb->contexto_creado, 0, 0);

    char* pid = string_itoa(pcb->pid);
    dictionary_put(diccionario_pcb, pid, pcb);
    free(pid);

    pthread_mutex_lock(&mutex_new);
    list_add(estados->lista_new, pcb);
    pthread_mutex_unlock(&mutex_new);

    log_info(logger, "## %d - Proceso creado y agregado a NEW", pcb->pid);
    sem_post(&sem_new);
}

void recibir_pcb(int pid, int motivo, t_cpu* cpu){
    t_pcb* pcb = buscar_y_remover_de_exec(pid);

    if (pcb == NULL) return;

    switch (motivo)
    {
    case MOTIVO_INTERRUPCION:
        log_info(logger, "## %d - Pasa del estado EXEC al estado READY", pcb->pid);
        encolar_en_ready(pcb);
        break;
    case MOTIVO_SEG_FAULT:
        log_info(logger, "## %d - Finaliza el proceso por SEG_FAULT", pcb->pid);
        free(pcb->path_programa);
        free(pcb);
        break;
    case MOTIVO_DESALOJO_POR_PRIORIDAD:
        log_info(logger, "## %d - Pasa del estado EXEC al estado READY (Desalojo por prioridad)", pcb->pid);
        encolar_en_ready(pcb);
        break;
    case MOTIVO_COMPACTACION: {
        log_info(logger, "## %d - Pasa del estado EXEC al estado READY (Desalojo por compactación)", pcb->pid);
        encolar_en_ready_al_principio(pcb);

        pthread_mutex_lock(&mutex_compactacion_pendiente);
        cpus_pendientes_compactacion--;
        bool todas_confirmadas = (cpus_pendientes_compactacion == 0);
        pthread_mutex_unlock(&mutex_compactacion_pendiente);

        if (todas_confirmadas) {
            avisar_a_kernel_memory_de_compactacion();
        }
        break;
    }
    default:
        log_error(logger, "recibir_pcb: motivo desconocido (%d) para PID %d", motivo, pcb->pid);
        break;
    }

    liberar_cpu(cpu);
}

void enviar_eliminar_proceso(int pid){
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int tipo_int = INT;
    int codigo_operacion = ELIMINAR_PROCESO;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_int);
    list_add(datos, &pid);
    list_add(tipos, &tipo_int);

    enviar_paquete(kernel_memory->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

t_pcb* buscar_y_remover_de_exec(int pid) {
    t_pcb* pcb = NULL;

    pthread_mutex_lock(&mutex_exec);
    for (int i = 0; i < list_size(estados->lista_exec); i++) {
        t_pcb* candidato = list_get(estados->lista_exec, i);
        if (candidato->pid == pid) {
            pcb = list_remove(estados->lista_exec, i);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_exec);

    if (pcb == NULL) {
        log_error(logger, "buscar_y_remover_de_exec: PID %d no estaba en EXEC", pid);
        return NULL;
    }

    return pcb;
}

void liberar_cpu(t_cpu* cpu) {
    cancelar_timer_quantum(cpu);
    cpu->ocupado = false;
    cpu->pid_actual = -1;
    sem_post(&sem_cpus_libres);
}

bool envio_paquete_io_sleep(int pid, int tiempo){
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int tipo_int = INT;
    bool resultado;
    int codigo_operacion = IO_SLEEP;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_int);
    list_add(datos, &pid);
    list_add(tipos, &tipo_int);
    list_add(datos, &tiempo);
    list_add(tipos, &tipo_int);

    resultado = enviar_paquete(io_sleep->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
    return resultado;
}

void envio_paquete_io_stdout(int pid, char* mensaje, int tamano){
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int tipo_int = INT;
    int tipo_buffer = RAW_BUFFER;
    int codigo_operacion = IO_STDOUT;

    t_raw_buffer raw;
    raw.buffer = mensaje;
    raw.tam = tamano;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_int);
    list_add(datos, &pid);
    list_add(tipos, &tipo_int);
    list_add(datos, &raw);
    list_add(tipos, &tipo_buffer);

    enviar_paquete(io_stdout->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

void envio_pedido_lectura_KM(int pid, int dir_fisica, int tamano){
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int tipo_int = INT;
    int codigo_operacion = PEDIDO_LECTURA_IO;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_int);
    list_add(datos, &pid);
    list_add(tipos, &tipo_int);
    list_add(datos, &dir_fisica);
    list_add(tipos, &tipo_int);
    list_add(datos, &tamano);
    list_add(tipos, &tipo_int);

    enviar_paquete(kernel_memory->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

void envio_paquete_io_stdin(int pid, int tamano){
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int tipo_int = INT;
    int codigo_operacion = IO_STDIN;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_int);
    list_add(datos, &pid);
    list_add(tipos, &tipo_int);
    list_add(datos, &tamano);
    list_add(tipos, &tipo_int);

    enviar_paquete(io_stdin->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

void enviar_mem_alloc_km(int pid, int id_segmento, int tamano){
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int tipo_int = INT;
    int codigo_operacion = CREAR_SEGMENTO;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_int);
    list_add(datos, &pid);
    list_add(tipos, &tipo_int);
    list_add(datos, &id_segmento);
    list_add(tipos, &tipo_int);
    list_add(datos, &tamano);
    list_add(tipos, &tipo_int);

    enviar_paquete(kernel_memory->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}