#include <headers/conexion.h>

t_kernel_scheduler* conectarse_a_kernel_scheduler() {
    int kernel_scheduler_socket = crear_conexion(configuracion->ip_kernel_scheduler, configuracion->puerto_kernel_scheduler, logger);
    if (kernel_scheduler_socket == -1) {
        log_error(logger, "Error al conectar con Kernel Scheduler en el puerto %s", configuracion->puerto_kernel_scheduler);
        exit(EXIT_FAILURE);
    }
    t_kernel_scheduler* nueva_kernel_scheduler = malloc(sizeof(t_kernel_scheduler));
    nueva_kernel_scheduler->socket = kernel_scheduler_socket;
    return nueva_kernel_scheduler;
}

void generar_hilo_kernel_scheduler(void* estructura_conexion) {
    t_kernel_scheduler* kernel_scheduler = (t_kernel_scheduler*) estructura_conexion;
    pthread_t hilo_kernel_scheduler;
    if (pthread_create(&hilo_kernel_scheduler, NULL, (void*) manejar_kernel_scheduler, kernel_scheduler) != 0) {
        log_error(logger, "Error al crear el hilo para manejar la conexion Kernel Scheduler en socket %d", kernel_scheduler->socket);
        free(kernel_scheduler);
        return;
    }
    pthread_detach(hilo_kernel_scheduler);
}