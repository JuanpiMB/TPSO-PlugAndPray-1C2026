#include "headers/cpu_handler.h"
#include <utils/utils.h> 

/**
 * Maneja la conexión con una CPU.
 * - Registra la CPU en la lista global y la marca como disponible.
 * - Queda a la espera de mensajes (syscalls, interrupciones, etc.).
 * - Si la conexión se cae, limpia los recursos.
 */


void* manejar_cpu(t_cpu* cpu) {
    // 1. Agrego la CPU a la lista global y libero semáforo de CPUs disponibles
    pthread_mutex_lock(&mutex_cpus);
    list_add(lista_cpus, cpu);
    pthread_mutex_unlock(&mutex_cpus);
    
    sem_post(&sem_cpus_libres);   // Avisa al planificador que hay una CPU libre
    log_info(logger, "## CPU %d Conectada", cpu->identificador);
    
    //Bucle principal de atención a mensajes de la CPU
    while (1) {
        Paquete* paquete = recibir_datos(cpu->socket, logger);
        if (paquete == NULL) {
            // La CPU se desconectó o hubo error
            log_error(logger, "Error al recibir datos de la CPU en socket %d", cpu->socket);
            // Limpio todo
            pthread_mutex_lock(&mutex_cpus);
            list_remove_element(lista_cpus, cpu);
            pthread_mutex_unlock(&mutex_cpus);
            close(cpu->socket);
            free(cpu);   
            return NULL;
        }
        
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion) {
            case CPU_CREAR_PROCESO:   // Syscall INIT_PROC
                log_info(logger, "CPU_CREAR_PROCESO recibido de CPU %d", cpu->identificador);
                char* path_programa = strdup((char*)paquete->campos[1].dato);
                int prioridad = *(int*)paquete->campos[2].dato;
                crear_proceso(path_programa, prioridad);
                free(path_programa);   // evitar leak
                break;
            // despues hay que agregar otros casos: SYSCALL_EXIT, SYSCALL_SLEEP, etc.
            default:
                log_warning(logger, "Código de operación desconocido de CPU: %d", codigo_operacion);
                break;
        }
        eliminar_paquete(paquete);
    }
    return NULL;
}

//crear un proceso desde una syscall de la CPU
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