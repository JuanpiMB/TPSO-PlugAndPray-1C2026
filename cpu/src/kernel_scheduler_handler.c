#include <headers/kernel_scheduler_handler.h>

void* manejar_kernel_scheduler(t_kernel_scheduler* kernel_scheduler) {
    enviar_identificacion_modulo(kernel_scheduler->socket, NUEVA_CPU, logger, &identificador_modulo);
    while (1) {
        Paquete* paquete = recibir_datos(kernel_scheduler->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos del kernel scheduler en socket %d", kernel_scheduler->socket);
            close(kernel_scheduler->socket);
            free(kernel_scheduler);
            return NULL;
        }
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion)
        {
            case ENVIO_PCB: {
                int pid = *(int*)paquete->campos[1].dato;
                int semaforo;
                sem_getvalue(&sem_cpu_libre, &semaforo);
                log_info(logger, "Antes del wait: %i - CPU Libre", semaforo);

                sem_wait(&sem_cpu_libre);

                sem_getvalue(&sem_cpu_libre, &semaforo);
                log_info(logger, "DEspues de wait: %i - CPU Libre", semaforo);

                pcb_en_ejecucion = malloc(sizeof(t_pcb));
                pcb_en_ejecucion->pid = pid;
                memset(&pcb_en_ejecucion->registros, 0, sizeof(t_registros));

                pedir_contexto_pcb(pid, kernel_memory->socket, logger);

                //pruebas de espera activa
                int valor; //-
                sem_getvalue(&sem_pcb_disponible, &valor); //-
                log_info(logger, "Antes del POST: %i - PCB Disponible", valor); //-
                sem_post(&sem_pcb_disponible);
                sem_getvalue(&sem_pcb_disponible, &valor); //-
                log_info(logger, "Despues del POST: %i - PCB Disponible", valor); //-
                break;
            }
            case INTERRUPCION: {
                int motivo = *(int*)paquete->campos[1].dato;
                if (pcb_en_ejecucion == NULL){
                    log_info(logger, "## Error: no hay pcb ejecutandose. Interrupcion %d descartada", motivo);
                    break;
                }
                log_info(logger, "## Interrupcion recibida");
                motivo_desalojo = motivo;
                flag_interrupt = true;
                break;
            }
            default:
                log_warning(logger, "Código de operación desconocido recibido del kernel scheduler en socket %d: %d", kernel_scheduler->socket, codigo_operacion);
                break;
        }
        eliminar_paquete(paquete);
    }
}

void pedir_contexto_pcb(int pid, int socket_fd, t_log* logger) {
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = PEDIDO_CONTEXTO;
    list_add(datos, &codigo_operacion);
    TipoDato tipo_codigo = INT;
    list_add(tipos, &tipo_codigo);
    list_add(datos, &pid);
    TipoDato tipo_pid = INT;
    list_add(tipos, &tipo_pid);
    enviar_paquete(socket_fd, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}