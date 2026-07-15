#include <headers/kernel_memory_handler.h>

void* manejar_kernel_memory(t_kernel_memory* kernel_memory) {
    enviar_identificacion_modulo(kernel_memory->socket, NUEVA_MEMORY_STICK, logger, NULL);
    log_info(logger, "Manejando conexión con Kernel Memory en socket %d", kernel_memory->socket);
    sleep(1);
    enviar_tam(tam_segmento, kernel_memory);
    manejo_comunicacion(kernel_memory->socket);
    return NULL;
}

void enviar_tam(int tam, t_kernel_memory* kernel_memory) {
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = ENVIO_TAM;
    list_add(datos, &codigo_operacion);
    TipoDato tipo_int = INT;
    list_add(tipos, &tipo_int);
    list_add(datos, &tam);
    list_add(tipos, &tipo_int);
    enviar_paquete(kernel_memory->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}