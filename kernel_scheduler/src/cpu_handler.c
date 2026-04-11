#include <headers/cpu_handler.h>

void* manejar_cpu(t_Cpu* cpu) {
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
            default:
                log_warning(logger, "Código de operación desconocido recibido de la CPU en socket %d: %d", cpu->socket, codigo_operacion);
                break;
        }
    }
}