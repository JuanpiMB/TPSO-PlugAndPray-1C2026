#include "headers/cpu_handler.h"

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
                log_info(logger, "ENVIO_PCB recibido de CPU %d", cpu->identificador);
                int pid = *(int*)paquete->campos[1].dato;
                int motivo = *(int*)paquete->campos[2].dato;
                recibir_pcb(pid, motivo, cpu);
                break;
            }
            case CPU_CREAR_PROCESO:{   // Ejemplo: INIT_PROC desde CPU
                log_info(logger, "CPU_CREAR_PROCESO recibido de CPU %d", cpu->identificador);
                char* path_programa = strdup((char*)paquete->campos[1].dato);
                int prioridad = *(int*)paquete->campos[2].dato;
                crear_proceso(path_programa, prioridad);
                free(path_programa);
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
    pcb->pid = proximo_pid++;
    pcb->prioridad_actual = prioridad;
    pcb->path_programa = strdup(path_programa);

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
        log_error(logger, "recibir_pcb: PID %d no estaba en EXEC", pid);
        return;
    }

    switch (motivo)
    {
    case MOTIVO_EXIT:
        log_info(logger, "## %d - Finaliza el proceso por EXIT", pcb->pid);
        free(pcb->path_programa);
        free(pcb);
        break;
    case MOTIVO_SYSCALL:
        log_info(logger, "## %d - Proceso desalojado por syscall", pcb->pid);
        break;
    case MOTIVO_INTERRUPCION:
        pthread_mutex_lock(&mutex_ready);
        list_add(estados->lista_ready, pcb);
        pthread_mutex_unlock(&mutex_ready);
        log_info(logger, "## %d - Pasa del estado EXEC al estado READY", pcb->pid);
        sem_post(&sem_ready);
        break;
    case MOTIVO_SEG_FAULT:
        log_info(logger, "## %d - Finaliza el proceso por SEG_FAULT", pcb->pid);
        free(pcb->path_programa);
        free(pcb);
        break;
    default:
        log_error(logger, "recibir_pcb: motivo desconocido (%d) para PID %d", motivo, pcb->pid);
        break;
    }

    cancelar_timer_quantum(cpu);//para cancelar el efecto del quantum sin desalojar
    cpu->ocupado = false;
    sem_post(&sem_cpus_libres);
}