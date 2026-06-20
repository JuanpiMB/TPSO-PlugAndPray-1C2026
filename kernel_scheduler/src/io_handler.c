#include <headers/io_handler.h>
#include <headers/syshandler.h>

void* manejar_io(t_IO* io) {
    while (1) {
        Paquete* paquete = recibir_datos(io->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos del dispositivo de IO en socket %d", io->socket);
            close(io->socket);
            free(io);
            return NULL;
        }
        // ÚNICA declaración
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion) {
            case IO_SLEEP:
            case IO_STDIN:
            case IO_STDOUT:
                {
                    int pid = *(int*)paquete->campos[1].dato;
                    desbloquear_proceso(pid, codigo_operacion);
                    break;
                }
            default:
                log_warning(logger, "Código de operación desconocido: %d", codigo_operacion);
                break;
        }
        eliminar_paquete(paquete);
    }
}