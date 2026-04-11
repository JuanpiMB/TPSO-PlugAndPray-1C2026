#include <headers/memory_stick_handler.h>

void* manejar_memory_stick(t_memory_stick* memory_stick) {
    enviar_identificacion_modulo(memory_stick->socket, NUEVA_CPU, logger, &identificador_modulo);
    while (1) {
        Paquete* paquete = recibir_datos(memory_stick->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos de la memory stick en socket %d", memory_stick->socket);
            close(memory_stick->socket);
            free(memory_stick);
            return NULL;
        }
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion)
        {
            default:
                log_warning(logger, "Código de operación desconocido recibido de la memory stick en socket %d: %d", memory_stick->socket, codigo_operacion);
                break;
        }
    }
}