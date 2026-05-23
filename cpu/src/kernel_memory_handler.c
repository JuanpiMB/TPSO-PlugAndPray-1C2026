#include <headers/kernel_memory_handler.h>

void* manejar_kernel_memory(t_kernel_memory* kernel_memory) {
    enviar_identificacion_modulo(kernel_memory->socket, NUEVA_CPU, logger, &identificador_modulo);
    while (1) {
        Paquete* paquete = recibir_datos(kernel_memory->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos del kernel memory en socket %d", kernel_memory->socket);
            close(kernel_memory->socket);
            free(kernel_memory);
            return NULL;
        }
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion)
        {
            case PEDIDO_INSTRUCCION:
                int pid = *(int*)paquete->campos[1].dato;
                char* instruccion = (char*)paquete->campos[2].dato;
                instruccion_actual = strdup(instruccion);
                sem_post(&sem_instruccion_recibida);
                break;
            case PEDIR_CONTEXTO:
                
            default:
                log_warning(logger, "Código de operación desconocido recibido del kernel memory en socket %d: %d", kernel_memory->socket, codigo_operacion);
                break;
        }
    }
}