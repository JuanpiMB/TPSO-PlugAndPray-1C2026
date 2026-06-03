#include <headers/cpu_handler.h>

void* manejar_cpu(t_cpu* cpu) {
    sem_post(&sem_cpus_libres);
    while (1) {
        Paquete* paquete = recibir_datos(cpu->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos de la CPU en socket %d", cpu->socket);
            close(cpu->socket);
            free(cpu);
            return NULL;
        }
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion)
        {
            case CPU_CREAR_PROCESO:
                log_info(logger, "Código de operación CPU_CREAR_PROCESO recibido de la CPU en socket %d", cpu->socket);
                char* path_programa = (char*)paquete->campos[1].dato;
                int prioridad = *(int*)paquete->campos[2].dato;
                crear_proceso(path_programa, prioridad);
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
                log_warning(logger, "Código de operación desconocido recibido de la CPU en socket %d: %d", cpu->socket, codigo_operacion);
                break;
        }
        eliminar_paquete(paquete);
        
    }
}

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