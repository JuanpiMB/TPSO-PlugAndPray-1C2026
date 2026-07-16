#include <headers/manejo_de_memoria.h>

char* leer_memoria_fisica(int inicio, int bytes) {
    char* buffer = malloc(bytes);
    if (buffer == NULL) {
        fprintf(stderr, "Error al asignar memoria\n");
        return NULL;
    }
    memcpy(buffer, memoria + inicio, bytes);
    return buffer;
}

bool escribir_memoria_fisica(int inicio, void* datos, int tamano) {
    if (inicio + tamano > tam_segmento) return false;

    memcpy(memoria + inicio, datos, tamano);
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
                    int tam = (int)paquete->campos[2].tamano;
                    usleep(configuracion->memory_delay * 1000);
                    if (!escribir_memoria_fisica(inicio, datos, tam)) {
                        responder_escritura(socket, 0);//0 = false
                        log_error(logger, "Error al escribir en memoria en socket %d", socket);
                        break;
                    }
                    responder_escritura(socket, 1);//1 = true
                    free(datos);
                    break;
                case LEER_DE_MEMORIA_IO:
                case LEER_DE_MEMORIA_SWAP:
                case LEER_DE_MEMORIA_CPU:
                    int inicio_lectura = *(int*)paquete->campos[1].dato;
                    int bytes = *(int*)paquete->campos[2].dato;
                    usleep(configuracion->memory_delay * 1000);
                    char* datos_leidos = leer_memoria_fisica(inicio_lectura, bytes);
                    if (datos_leidos == NULL){
                        enviar_datos_lectura(socket, CONFIRMACION_LECTURA_CPU, NULL, 0, 0);//false
                        log_error(logger, "Error al leer en memoria en socket %d", socket);
                        break;
                    }
                    enviar_datos_lectura(socket, CONFIRMACION_LECTURA_CPU, datos_leidos, bytes, 1);//true
                    log_info(logger, "## Lectura de %d bytes", bytes);
                    free(datos_leidos);
                    break;
                default:
                    log_warning(logger, "Código de operación desconocido recibido de Kernel Memory en socket %d: %d", socket, codigo_operacion);
                    break;
            }
            eliminar_paquete(paquete);
        }
}

void enviar_datos_lectura(int socket, int codigo_operacion, char* datos_leidos, int tam, int resultado_operacion) {
    t_list* datos = list_create();
    t_list* tipos = list_create();

    int tipo_int = INT;
    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_int);

    int tipo_datos_leidos = RAW_BUFFER;
    t_raw_buffer* buffer_datos = malloc(sizeof(t_raw_buffer));
    buffer_datos->buffer = datos_leidos;
    buffer_datos->tam = tam;
    list_add(datos, buffer_datos);
    list_add(tipos, &tipo_datos_leidos);

    list_add(datos, &resultado_operacion);
    list_add(tipos, &tipo_int);

    if (!enviar_paquete(socket, logger, datos, tipos)) {
        log_error(logger, "Error al enviar datos leídos a Kernel Memory en socket %d", socket);
    }
    list_destroy(datos);
    list_destroy(tipos);
    free(buffer_datos);
}