#include <headers/swap_handler.h>

void* manejar_swap(t_swap* swap) {
    while (1) {
        Paquete* paquete = recibir_datos(swap->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos de la swap en socket %d", swap->socket);
            close(swap->socket);
            if(swap->bitmap_bloques != NULL){
                bitarray_destroy(swap->bitmap_bloques);
                swap->bitmap_bloques = NULL;
            }
            if (swap->bitmap_data != NULL) {
                free(swap->bitmap_data);
                swap->bitmap_data = NULL;
            }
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
            case PEDIDO_LECTURA_SWAP:
                int num_bloque = *(int*)paquete->campos[1].dato;
                char* datos_bloque = (char*)paquete->campos[2].dato;
                t_bloque_segmento* bloque_segmento = obtener_bloque_segmento_segun_num_bloque(num_bloque, tabla_procesos_desuspendiendose->bloques_segmentos);
                if (bloque_segmento == NULL){
                    log_error(logger, "Error al encontrar el bloque de segmento con número de bloque %d en la tabla de segmentos del PID %d", num_bloque, tabla_procesos_desuspendiendose->pid);
                    break;
                }
                int pid = bloque_segmento->pid;
                int id_segmento = bloque_segmento->id_segmento;
                int tam_segmento_original = bloque_segmento->tam_segmento_original;
                
                t_list* bloques_del_segmento = obtener_bloques_de_segmento(pid, id_segmento);
                int indice = obtener_index_lista(bloques_del_segmento, bloque_segmento);
                list_destroy(bloques_del_segmento);
                if (indice == -1){
                    log_error(logger, "Error al encontrar el bloque de segmento con número de bloque %d en la lista de bloques del segmento con ID %d del PID %d", num_bloque, id_segmento, pid);
                    break;
                }
                int offset = indice * swap->tam_bloque;
                int bytes_restantes = tam_segmento_original - offset;
                int tam_a_escribir = (bytes_restantes > swap->tam_bloque) ? swap->tam_bloque : bytes_restantes;
                
                t_segmento* segmento = obtener_segmento_de_tabla_proceso(pid, id_segmento);
                if (segmento == NULL){
                    log_error(logger, "Error al encontrar el segmento con ID %d para el PID %d", id_segmento, pid);
                    break;
                }
                int direccion_fisica = segmento->inicio + offset;
                escribir_en_memoria(direccion_fisica, datos_bloque, tam_a_escribir, pid);
                marcar_bloque_libre(num_bloque);

                int ultimo_indice = list_size(tabla_procesos_desuspendiendose->bloques_segmentos) - 1;
                t_bloque_segmento* ultimo_bloque = list_get(tabla_procesos_desuspendiendose->bloques_segmentos, ultimo_indice);
                if (ultimo_bloque->num_bloque == num_bloque){
                    log_info(logger, "Todos los bloques del segmento con ID %d del PID %d han sido recibidos desde swap y escritos en memoria", id_segmento, pid);
                    list_clean_and_destroy_elements(tabla_procesos_desuspendiendose->bloques_segmentos, free);
                    tabla_procesos_desuspendiendose = NULL;
                    sem_post(&mutex_desuspension);
                }
                log_info(logger, "Bloque %d del segmento con ID %d del PID %d recibido desde swap y escrito en memoria en la dirección física %d", num_bloque, id_segmento, pid, direccion_fisica);
                break;
            default:
                log_warning(logger, "Código de operación desconocido recibido de la swap en socket %d: %d", swap->socket, codigo_operacion);
                break;
        }
        eliminar_paquete(paquete);
    }
}

