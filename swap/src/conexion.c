#include <headers/conexion.h>

t_kernel_memory* conectarse_a_kernel_memory() {
    int kernel_memory_socket = crear_conexion(configuracion->ip_kernel_memory, configuracion->puerto_kernel_memory, logger);
    log_info(logger, "socket de Kernel Memory: %d", kernel_memory_socket);
    if (kernel_memory_socket == -1) {
        log_error(logger, "Error al conectar con Kernel Memory en el puerto %s", configuracion->puerto_kernel_memory);
        exit(EXIT_FAILURE);
    }
    t_kernel_memory* nueva_kernel_memory = malloc(sizeof(t_kernel_memory));
    nueva_kernel_memory->socket = kernel_memory_socket;
    log_info(logger, "socket de Kernel Memory: %d", nueva_kernel_memory->socket);
    return nueva_kernel_memory;
}

void generar_hilo_kernel_memory(void* estructura_conexion) {
    t_kernel_memory* kernel_memory = (t_kernel_memory*) estructura_conexion;
    pthread_t hilo_kernel_memory;
    if (pthread_create(&hilo_kernel_memory, NULL, (void*) manejar_kernel_memory, kernel_memory) != 0) {
        log_error(logger, "Error al crear el hilo para manejar la conexion Kernel Memory en socket %d", kernel_memory->socket);
        free(kernel_memory);
        return;
    }
    pthread_detach(hilo_kernel_memory);
}

void enviar_datos_swap(int socket) {
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = ENVIO_TAM_SWAP;
    int tamano_swap = configuracion->swap_file_size;
    int tam_bloque = configuracion->block_size;
    int tipo_int = INT;
    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_int);
    list_add(datos, &tamano_swap);
    list_add(tipos, &tipo_int);
    list_add(datos, &tam_bloque);
    list_add(tipos, &tipo_int);
    enviar_paquete(socket, logger, datos, tipos);
}