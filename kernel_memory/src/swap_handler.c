#include <headers/swap_handler.h>

void* manejar_swap(t_swap* swap) {
    while (1) {
        Paquete* paquete = recibir_datos(swap->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos de la swap en socket %d", swap->socket);
            close(swap->socket);
            free(swap);
            return NULL;
        }
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion)
        {
            case ENVIO_TAM_SWAP:
                swap->tam_swap = *(int*)paquete->campos[1].dato;
                swap->tam_bloque = *(int*)paquete->campos[2].dato;
                initialize_bitmap_structs();
                log_info(logger, "Recibido tamaño de swap: %d bytes y tamaño de bloque: %d bytes en socket %d", swap->tam_swap, swap->tam_bloque, swap->socket);
                break;
            default:
                log_warning(logger, "Código de operación desconocido recibido de la swap en socket %d: %d", swap->socket, codigo_operacion);
                break;
        }
    }
}