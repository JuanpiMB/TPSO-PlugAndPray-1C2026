#include <headers/kernel_memory_handler.h>
#include <utils/utils.h> // lo pogno de vuelta por las dudas
#include <headers/cpu_handler.h>

void* manejar_kernel_memory() {
    log_info(logger, "Valor de NUEVA_KERNEL_SCHEDULER: %d", NUEVA_KERNEL_SCHEDULER); // debugging
     log_info(logger, "Manejando conexión con Kernel Memory en socket %d", kernel_memory->socket);
     
     
     // HARDCODEADO PORQUE SINO A VECES FUNCIONA Y A VECES RECIBE 0
     enviar_identificacion_modulo(kernel_memory->socket, 5, logger, NULL);
     
     
     while (1) {
        Paquete* paquete = recibir_datos(kernel_memory->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos de Kernel Memory en socket %d", kernel_memory->socket);
            close(kernel_memory->socket);
            free(kernel_memory);
            return NULL;
        }
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion)
        {
            case PEDIDO_LECTURA_IO:{
                int pid = *(int*)paquete->campos[1].dato;
                char* datos = (char*)paquete->campos[2].dato;

                envio_paquete_io_stdout(IO_STDOUT, pid, datos);
                break;
            }

            case PEDIDO_ESCRITURA_IO:{
                int pid = *(int*)paquete->campos[1].dato;
                despertar_proceso(pid);

                break;
            }
            default:
                log_warning(logger, "Código de operación desconocido recibido de Kernel Memory en socket %d: %d", kernel_memory->socket, codigo_operacion);
                break;
        }
    }
}

