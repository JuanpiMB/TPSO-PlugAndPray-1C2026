#include <headers/conexion.h>

t_kernel_memory* conectarse_a_kernel_memory() {
    int kernel_memory_socket = crear_conexion(configuracion->ip_kernel_memory, configuracion->puerto_kernel_memory, logger);
    if (kernel_memory_socket == -1) {
        log_error(logger, "Error al conectar con Kernel Memory en el puerto %s", configuracion->puerto_kernel_memory);
        exit(EXIT_FAILURE);
    }
    t_kernel_memory* nueva_kernel_memory = malloc(sizeof(t_kernel_memory));
    nueva_kernel_memory->socket = kernel_memory_socket;
    kernel_memory = nueva_kernel_memory;
    return nueva_kernel_memory;
}

t_memory_stick* conectarse_a_memory_stick() {
    int memory_stick_socket = crear_conexion(configuracion->ip_memory_stick, configuracion->puerto_memory_stick, logger);
    if (memory_stick_socket == -1) {
        log_error(logger, "Error al conectar con Memory Stick en el puerto %s", configuracion->puerto_memory_stick);
        exit(EXIT_FAILURE);
    }
    t_memory_stick* nuevo_memory_stick = malloc(sizeof(t_memory_stick));
    nuevo_memory_stick->socket = memory_stick_socket;
    return nuevo_memory_stick;
}

t_kernel_scheduler* conectarse_a_kernel_scheduler() {
    int kernel_scheduler_socket = crear_conexion(configuracion->ip_kernel_scheduler, configuracion->puerto_kernel_scheduler, logger);
    if (kernel_scheduler_socket == -1) {
        log_error(logger, "Error al conectar con Kernel Scheduler en el puerto %s", configuracion->puerto_kernel_scheduler);
        exit(EXIT_FAILURE);
    }
    t_kernel_scheduler* nuevo_kernel_scheduler = malloc(sizeof(t_kernel_scheduler));
    nuevo_kernel_scheduler->socket = kernel_scheduler_socket;
    kernel_scheduler = nuevo_kernel_scheduler;
    return nuevo_kernel_scheduler;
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


void generar_hilo_memory_stick(void* estructura_conexion) {
    t_memory_stick* memory_stick = (t_memory_stick*) estructura_conexion;
    pthread_t hilo_memory_stick;
    if (pthread_create(&hilo_memory_stick, NULL, (void*) manejar_memory_stick, memory_stick) != 0) {
        log_error(logger, "Error al crear el hilo para manejar la conexion Memory Stick en socket %d", memory_stick->socket);
        free(memory_stick);
        return;
    }
    pthread_detach(hilo_memory_stick);
}

void enviar_pcb(int motivo){
    int codigo_operacion = ENVIO_PCB;
    t_list* datos = list_create();
    t_list* tipos = list_create();
    TipoDato tipo_int = INT;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_int);

    int pid = pcb_en_ejecucion->pid;
    list_add(datos, &pid);
    list_add(tipos, &tipo_int);

    list_add(datos, &motivo);
    list_add(tipos, &tipo_int);

    enviar_paquete(kernel_scheduler->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}