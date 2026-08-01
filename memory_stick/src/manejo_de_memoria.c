#include <headers/manejo_de_memoria.h>

char* leer_memoria(int inicio, int bytes) {
    if (inicio + bytes > tam_memoria) {
        log_error(logger, "Error al leer memoria: inicio %d + bytes %d excede el tamaño de la memoria %d", inicio, bytes, tam_memoria);
        return NULL;
    }
    char* buffer = malloc(bytes);
    if (buffer == NULL) {
        fprintf(stderr, "Error al asignar memoria\n");
        return NULL;
    }
    pthread_mutex_lock(&mutex_memoria);

    memcpy(buffer, memoria + inicio, bytes);

    pthread_mutex_unlock(&mutex_memoria);

    log_info(logger, "## Lectura de %d bytes", bytes);

    return buffer;
}

bool escribir_memoria(int inicio, void* datos, int tamano) {
    if (inicio + tamano > tam_memoria) return false;

    pthread_mutex_lock(&mutex_memoria);

    memcpy(memoria + inicio, datos, tamano);

    pthread_mutex_unlock(&mutex_memoria);

    log_info(logger, "## Escritura de %d bytes", tamano);

    return true;
}

void manejo_comunicacion(int socket){
        while (1) {
            Paquete* paquete = recibir_datos(socket, logger);
            if (paquete == NULL) {
                log_error(logger, "Error al recibir datos de Kernel Memory en socket %d", socket);
                close(socket);
                return;
            }
            int codigo_operacion = *(int*)paquete->campos[0].dato;
            switch (codigo_operacion)
            {
                case ESCRIBIR_EN_MEMORIA:
                    int inicio = *(int*)paquete->campos[1].dato;
                    char* datos = (char*)paquete->campos[2].dato;
                    int tam = *(int*)paquete->campos[3].dato;
                    usleep(configuracion->memory_delay * 1000);
                    if (!escribir_memoria(inicio, datos, tam)) {
                        responder_escritura(socket, false);
                        log_error(logger, "Error al escribir en memoria en socket %d", socket);
                        break;
                    }
                    responder_escritura(socket, true);
                    break;
                case LEER_DE_MEMORIA_IO:
                case LEER_DE_MEMORIA_COMPACTACION:
                case LEER_DE_MEMORIA_SWAP:
                case LEER_DE_MEMORIA_CPU:
                    int inicio_lectura = *(int*)paquete->campos[1].dato;
                    int bytes = *(int*)paquete->campos[2].dato;
                    int id_pedido = *(int*)paquete->campos[3].dato;
                    usleep(configuracion->memory_delay * 1000);
                    char* datos_leidos = leer_memoria(inicio_lectura, bytes);
                    enviar_datos_lectura(socket, codigo_operacion, datos_leidos, bytes, id_pedido);
                    free(datos_leidos);
                    break;
                default:
                    log_warning(logger, "Código de operación desconocido recibido de Kernel Memory en socket %d: %d", socket, codigo_operacion);
                    break;
            }
            eliminar_paquete(paquete);
        }
}

void enviar_datos_lectura(int socket, int codigo_operacion, char* datos_leidos, int tam, int id_pedido) {
    t_list* datos = list_create();
    t_list* tipos = list_create();
    
    int tipo_codigo_operacion = INT;
    int tipo_datos_leidos = RAW_BUFFER;
    int tipo_id = INT;
    int tipo_tam = INT;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);
    
    t_raw_buffer* buffer_datos = malloc(sizeof(t_raw_buffer));
    buffer_datos->buffer = datos_leidos;
    buffer_datos->tam = tam;
    list_add(datos, buffer_datos);
    list_add(tipos, &tipo_datos_leidos);

    list_add(datos, &id_pedido);
    list_add(tipos, &tipo_id);
    
    list_add(datos, &tam);
    list_add(tipos, &tipo_tam);

    if (!enviar_paquete(socket, logger, datos, tipos)) {
        log_error(logger, "Error al enviar datos leídos");
    }

    free(buffer_datos); // <-- ¡Sin esto la RAM explota!
    list_destroy(datos);
    list_destroy(tipos);
}