#include <headers/kernel_memory_handler.h>

void* manejar_kernel_memory(t_kernel_memory* kernel_memory) {
    enviar_identificacion_modulo(kernel_memory->socket, NUEVA_SWAP, logger, NULL);
    log_info(logger, "Manejando conexión con Kernel Memory en socket %d", kernel_memory->socket);
    enviar_datos_swap(kernel_memory->socket);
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
            case PEDIDO_ESCRITURA_SWAP:
                int num_bloque = *(int*)paquete->campos[1].dato;
                void* datos = paquete->campos[2].dato;
                bool exito = escribir_archivo_swap(num_bloque, (char*)datos);
                if (exito) {
                    log_info(logger, "Escritura en swap completada para el bloque %d", num_bloque);
                    enviar_escritura_exitosa(kernel_memory->socket);
                } else {
                    log_error(logger, "Error al escribir en swap para el bloque %d", num_bloque);
                }
                break;
            case PEDIDO_LECTURA_SWAP:
                int bloque_a_leer = *(int*)paquete->campos[1].dato;
                char* buffer = malloc(configuracion->block_size);
                leer_archivo_swap(bloque_a_leer, buffer);
                log_info(logger, "Lectura de swap completada para el bloque %d", bloque_a_leer);
                enviar_bloque_a_memory(buffer, kernel_memory->socket, bloque_a_leer);
                free(buffer);
                break;
            default:
                log_warning(logger, "Código de operación desconocido recibido de Kernel Memory en socket %d: %d", kernel_memory->socket, codigo_operacion);
                break;
        }
        eliminar_paquete(paquete);
    }
}

void enviar_bloque_a_memory(char* buffer_datos, int socket_memory, int num_bloque) {
    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = PEDIDO_LECTURA_SWAP;
    int tipo_cod_operacion = INT;
    int tipo_bloque = RAW_BUFFER;
    int tipo_num_bloque = INT;

    t_raw_buffer* datos_bloque = malloc(sizeof(t_raw_buffer));
    datos_bloque->tam = configuracion->block_size;
    datos_bloque->buffer = buffer_datos;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_cod_operacion);

    list_add(datos, &num_bloque);
    list_add(tipos, &tipo_num_bloque);

    list_add(datos, datos_bloque);
    list_add(tipos, &tipo_bloque);

    enviar_paquete(socket_memory, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

void enviar_escritura_exitosa(int socket_memory) {
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = PEDIDO_ESCRITURA_SWAP;
    int tipo_cod_operacion = INT;
    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_cod_operacion);
    enviar_paquete(socket_memory, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}