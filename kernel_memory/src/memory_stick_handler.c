#include <headers/memory_stick_handler.h>

void* manejar_memory_stick(t_memory_stick* memory_stick) {
    
    while (1) {
        Paquete* paquete = recibir_datos(memory_stick->socket, logger);
        if (paquete == NULL) {
            protocolo_desconexion_memory_stick(memory_stick);
            return NULL;
        }
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion)
        {
            case ENVIO_TAM:{
                int tam = *(int*)paquete->campos[1].dato;
                memory_stick->tam = tam;
                agregar_segmento_libre(tam);
                enviar_tam_a_scheduler(tam);
                envio_mstick_a_cpus(memory_stick->tam);
                log_info(logger, "Recibido tamaño de memory stick: %d bytes en socket %d", tam, memory_stick->socket);
                break;
            }
            case LEER_DE_MEMORIA_IO:{
                char* datos = (char*)paquete->campos[1].dato;
                int id_pedido = *(int*)paquete->campos[2].dato;
                int tam_datos_io = *(int*)paquete->campos[3].dato;
                agregar_datos_a_pedido_lectura(id_pedido, datos, LEER_DE_MEMORIA_IO, tam_datos_io);
                log_info(logger, "Recibidos datos de lectura de memory stick en socket %d para el pedido con ID %d", memory_stick->socket, id_pedido);
                break;
            }
            case LEER_DE_MEMORIA_SWAP:{
                char* datos_swap = (char*)paquete->campos[1].dato;
                int id_pedido_swap = *(int*)paquete->campos[2].dato;
                int tam_datos_swap = *(int*)paquete->campos[3].dato;
                agregar_datos_a_pedido_lectura(id_pedido_swap, datos_swap, LEER_DE_MEMORIA_SWAP, tam_datos_swap);
                log_info(logger, "Recibidos datos de lectura de memory stick en socket %d para el pedido con ID %d", memory_stick->socket, id_pedido_swap);
                break;
            }
            case LEER_DE_MEMORIA_COMPACTACION:{
                char* datos_compactacion = (char*)paquete->campos[1].dato;
                int id_pedido_compactacion = *(int*)paquete->campos[2].dato;
                int tam_datos_compactacion = *(int*)paquete->campos[3].dato;
                agregar_datos_a_pedido_lectura(id_pedido_compactacion, datos_compactacion, LEER_DE_MEMORIA_COMPACTACION, tam_datos_compactacion);
                log_info(logger, "Recibidos datos de lectura de memory stick en socket %d para el pedido con ID %d", memory_stick->socket, id_pedido_compactacion);
                break;
            }
            case CONFIRMACION_ESCRITURA:{
                log_info(logger, "Recibida confirmacion de escritura de memory stick en socket %d", memory_stick->socket);
                break;
            }
            default:
                log_warning(logger, "Código de operación desconocido recibido de la memory stick en socket %d: %d", memory_stick->socket, codigo_operacion);
                break;
        }
        eliminar_paquete(paquete);
    }
}

void enviar_tam_a_scheduler(int tam) {
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = AMPLIACION_TAM;
    TipoDato tipo_codigo_operacion = INT;
    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);
    list_add(datos, &tam);
    list_add(tipos, &tipo_codigo_operacion);
    if (kernel_scheduler == NULL) {
        log_error(logger, "kernel_scheduler es NULL");
        return;
    }
    if (kernel_scheduler->socket < 0) {
        log_error(logger, "socket inválido: %d", kernel_scheduler->socket);
        return;
    }
    enviar_paquete(kernel_scheduler->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

void protocolo_desconexion_memory_stick(t_memory_stick* memory_stick) {
    log_info(logger, "Desconexión de la memory stick en socket %d", memory_stick->socket);
    close(memory_stick->socket);
    free(memory_stick);
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = DESCONEXION_MEMORY_STICK;
    TipoDato tipo_codigo_operacion = INT;
    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);
    enviar_paquete(kernel_scheduler->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

void envio_mstick_a_cpus(int tam){
    int cant_cpus = list_size(lista_cpus);
    for(int i = 0; i < cant_cpus; i++){
        t_cpu* cpu = list_get(lista_cpus, i);
        enviar_mstick_con_tamaño(cpu->socket, tam);
    }
}

void enviar_mstick_con_tamaño(int socket, int tam_stick){
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = AVISO_NUEVA_MEMORY_STICK;
    int tipo_codigo_operacion = INT;
    int tipo_tam = INT;
    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);
    list_add(datos, &tam_stick);
    list_add(tipos, &tipo_tam);
    enviar_paquete(socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}