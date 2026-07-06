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
            case CPU_CREAR_PROCESO:   // Ejemplo: INIT_PROC desde CPU
                log_info(logger, "CPU_CREAR_PROCESO recibido de CPU %d", cpu->identificador);
                char* path_programa = strdup((char*)paquete->campos[1].dato);
                int prioridad = *(int*)paquete->campos[2].dato;
                crear_proceso(path_programa, prioridad);
                free(path_programa);
                break;

            
            case SYSCALL_SLEEP:
                {
                    int tiempo = *(int*)paquete->campos[1].dato;
                    manejar_syscall_sleep(cpu, tiempo);
                    break;
                }
            case SYSCALL_STDIN:
                {
                    uint32_t dir = *(uint32_t*)paquete->campos[1].dato;
                    uint32_t tam = *(uint32_t*)paquete->campos[2].dato;
                    manejar_syscall_stdin(cpu, dir, tam);
                    break;
                }
            case SYSCALL_STDOUT:
                {
                    uint32_t dir = *(uint32_t*)paquete->campos[1].dato;
                    uint32_t tam = *(uint32_t*)paquete->campos[2].dato;
                    manejar_syscall_stdout(cpu, dir, tam);
                    break;
                }
            case SYSCALL_MUTEX_CREATE:
                {
                    char* nombre = (char*)paquete->campos[1].dato;
                    manejar_syscall_mutex_create(cpu, nombre);
                    break;
                }
            case SYSCALL_MUTEX_LOCK:
                {
                    char* nombre = (char*)paquete->campos[1].dato;
                    manejar_syscall_mutex_lock(cpu, nombre);
                    break;
                }
            case SYSCALL_MUTEX_UNLOCK:
                {
                    char* nombre = (char*)paquete->campos[1].dato;
                    manejar_syscall_mutex_unlock(cpu, nombre);
                    break;
                }
            case SYSCALL_MEM_ALLOC:
                {
                    int id = *(int*)paquete->campos[1].dato;
                    int tam = *(int*)paquete->campos[2].dato;
                    manejar_syscall_mem_alloc(cpu, id, tam);
                    break;
                }
            case SYSCALL_MEM_FREE:
                {
                    int id = *(int*)paquete->campos[1].dato;
                    manejar_syscall_mem_free(cpu, id);
                    break;
                }
            case SYSCALL_EXIT:
                manejar_syscall_exit(cpu);
                break;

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
    pcb->prioridad = prioridad;
    pcb->path_programa = strdup(path_programa);

    char* key = string_itoa(pcb->pid);
    dictionary_put(procesos_por_pid, key, pcb);
    free(key);

    pthread_mutex_lock(&mutex_new);
    list_add(estados->lista_new, pcb);
    pthread_mutex_unlock(&mutex_new);

    log_info(logger, "## %d - Proceso creado y agregado a NEW", pcb->pid);
    sem_post(&sem_new);
}