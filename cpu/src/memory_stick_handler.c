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
            case CONFIRMACION_ESCRITURA:{
                int resultado = *(int*)paquete->campos[1].dato;
                bool exito = (resultado != 0);
                if (exito) log_info(logger, "Escritura en modulo %d correcta.", identificador_modulo);
                if (!exito) log_error(logger, "Error escribiendo en el modulo %d", identificador_modulo);
                resultado_escritura_memoria  = exito;
                sem_post(&escritura_devuelta);
                break;
            }
            case CONFIRMACION_LECTURA_CPU:{
                int resultado = *(int*)paquete->campos[2].dato;
                bool exito = (resultado != 0);
                if (exito) {
                    void* datos_leidos = paquete->campos[1].dato;
                    int tamano = (int)paquete->campos[1].tamano;
                    memcpy(destino_lectura_compartido, datos_leidos, tamano);
                    log_info(logger, "Lectura en modulo %d correcta.", identificador_modulo);
                } else log_error(logger, "Error leyendo en el modulo %d", identificador_modulo);
                resultado_lectura_memoria = exito;
                sem_post(&lectura_devuelta);
                break;
            }
            default:
                log_warning(logger, "Código de operación desconocido recibido de la memory stick en socket %d: %d", memory_stick->socket, codigo_operacion);
                break;
        }
    }
}
