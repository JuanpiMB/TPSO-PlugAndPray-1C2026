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
            default:
                log_warning(logger, "Código de operación desconocido recibido de la CPU en socket %d: %d", cpu->socket, codigo_operacion);
                break;
        }
    }
}

void crear_proceso(char* path_programa, int prioridad) {
    t_pcb* pcb = malloc(sizeof(t_pcb));
    pcb->pid = proximo_pid++;
    pcb->prioridad = prioridad;
    pcb->path_programa = strdup(path_programa);

    pthread_mutex_lock(&mutex_new);
    list_add(estados->lista_new, pcb);
    pthread_mutex_unlock(&mutex_new);

    log_info(logger, "## %d - Proceso creado y agregado a NEW", pcb->pid);
    sem_post(&sem_new);
}