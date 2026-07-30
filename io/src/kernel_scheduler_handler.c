#include <headers/kernel_scheduler_handler.h>

pthread_mutex_t mutex_io_sockets = PTHREAD_MUTEX_INITIALIZER;

void* manejar_kernel_scheduler(t_kernel_scheduler* kernel_scheduler) {
     log_info(logger, "Manejando conexión con Kernel Scheduler en socket %d", kernel_scheduler->socket);
     enviar_identificacion_modulo(kernel_scheduler->socket, NUEVA_IO, logger, &tipo);

     while (1) {
        Paquete* paquete = recibir_datos(kernel_scheduler->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos de Kernel Scheduler en socket %d", kernel_scheduler->socket);
            close(kernel_scheduler->socket);
            free(kernel_scheduler);
            return NULL;
        }
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion)
        {
            case IO_SLEEP:{
                int pid = *(int*)paquete->campos[1].dato;
                log_info(logger, "Kernel Scheduler solicitó operación de IO_SLEEP en socket %d, PID: %d", kernel_scheduler->socket, pid);
                int tiempo_sleep = *(int*)paquete->campos[2].dato;
                log_info(logger, "Duración del sleep solicitada por Kernel Scheduler: %d milisegundos", tiempo_sleep);
                usleep(tiempo_sleep*1000);
                log_info(logger, "Sleep completado para Kernel Scheduler en socket %d", kernel_scheduler->socket);
                enviar_fin_sleep(kernel_scheduler->socket, pid);
                break;
                }
            case IO_STDIN:{
                int pid = *(int*)paquete->campos[1].dato;
                log_info(logger, "Kernel Scheduler solicitó operación de IO_STDIN en socket %d, PID: %d", kernel_scheduler->socket, pid);
                int tam_bytes = *(int*)paquete->campos[2].dato;
                log_info(logger, "Tamaño máximo de bytes para entrada de teclado solicitado por Kernel Scheduler: %d bytes", tam_bytes);
                char* input = recibir_input_teclado(tam_bytes);
                enviar_input_teclado(kernel_scheduler->socket, pid, input, tam_bytes);
                free(input);
                break;
                }
            case IO_STDOUT:{ 
                int pid = *(int*)paquete->campos[1].dato;
                log_info(logger, "Kernel Scheduler solicitó operación de IO_STDOUT en socket %d, PID: %d", kernel_scheduler->socket, pid);
                void* mensaje_stdout = paquete->campos[2].dato;
                int tam = (int)paquete->campos[2].tamano;
                log_info(logger, "Mensaje recibido para IO_STDOUT: %.*s", tam, (char*)mensaje_stdout);
                printf("%.*s",tam , (char*)mensaje_stdout);
                enviar_fin_stdout(kernel_scheduler->socket, pid);
                break;
                }
            default:
                log_warning(logger, "Código de operación desconocido recibido de Kernel Scheduler en socket %d: %d", kernel_scheduler->socket, codigo_operacion);
                break;
        }
    }
}