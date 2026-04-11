#include <headers/io_handler.h>

void* manejar_io(t_IO* io) {
    while (1) {
        Paquete* paquete = recibir_datos(io->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos del dispositivo de IO en socket %d", io->socket);
            close(io->socket);
            free(io);
            return NULL;
        }
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion)
        {
            default:
                log_warning(logger, "Código de operación desconocido recibido del dispositivo de IO en socket %d: %d", io->socket, codigo_operacion);
                break;
        }
    }
}