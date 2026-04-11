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
            default:
                log_warning(logger, "Código de operación desconocido recibido del kernel scheduler en socket %d: %d", kernel_scheduler->socket, codigo_operacion);
                break;
        }
    }
}