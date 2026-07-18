#include <headers/conexion.h>

int server_socket = -1;

void iniciar_servidor_kernel_memory() {
    server_socket = iniciar_servidor(logger, configuracion->puerto_escucha);
    if (server_socket == -1) {
        log_error(logger, "Error al iniciar el servidor en el puerto %s", configuracion->puerto_escucha);
        exit(EXIT_FAILURE);
    }
}

void crear_hilo_escucha() {
    pthread_t hilo_escucha;
    if (pthread_create(&hilo_escucha, NULL, (void*) escuchar_conexiones, NULL) != 0) {
        log_error(logger, "Error al crear el hilo de escucha");
        exit(EXIT_FAILURE);
    }
    pthread_detach(hilo_escucha);
}

void escuchar_conexiones() {
    while(1){
        int client_socket = esperar_cliente(server_socket, logger);
        if (client_socket == -1) {
            log_error(logger, "Error al aceptar una nueva conexion");
            continue;
        }
        log_info(logger, "Nueva conexion aceptada: socket %d", client_socket);
        pthread_t hilo_cliente;
        int* pclient = malloc(sizeof(int));
        *pclient = client_socket;
        if (pthread_create(&hilo_cliente, NULL, (void*) manejar_cliente, pclient) != 0) {
            log_error(logger, "Error al crear el hilo para manejar la conexion del cliente");
            free(pclient);
            close(client_socket);
            continue;
        }
        pthread_detach(hilo_cliente);
    }
}

void manejar_cliente(int* pclient_socket) {
    int client_socket = *pclient_socket;
    free(pclient_socket);
    Paquete* paquete = recibir_datos(client_socket, logger);
    if (paquete == NULL) {
        log_error(logger, "Error al recibir datos del cliente en socket %d", client_socket);
        close(client_socket);
        return;
    }
    void* estructura_conexion = generar_estructura_para_conexion(paquete, client_socket);
    if (estructura_conexion == NULL) {
        log_error(logger, "Error al generar la estructura para la conexion del cliente en socket %d", client_socket);
        eliminar_paquete(paquete);
        close(client_socket);
        return;
    } else {
        log_info(logger, "Estructura para conexion del cliente en socket %d generada correctamente", client_socket);
    }
    generar_hilo_para_conexion(estructura_conexion, *(TipoConexion*)paquete->campos[0].dato);
    eliminar_paquete(paquete);
}

void* generar_estructura_para_conexion(Paquete* paquete, int socket) {
    TipoConexion tipo = *(TipoConexion*)paquete->campos[0].dato;
     log_info(logger, "Tipo de conexion recibido: %d", tipo);  //debugingg quitaaarrr
    if (tipo == NUEVA_CPU) {
        t_cpu* nueva_cpu = malloc(sizeof(t_cpu));
        nueva_cpu->socket = socket;
        nueva_cpu->identificador = *(int*)paquete->campos[1].dato;
        return nueva_cpu;
    }
    if (tipo == NUEVA_KERNEL_SCHEDULER) {
        kernel_scheduler = malloc(sizeof(t_kernel_scheduler));
        kernel_scheduler->socket = socket;
        return kernel_scheduler;
    }
    if (tipo == NUEVA_MEMORY_STICK) {
        t_memory_stick* nueva_memory_stick = malloc(sizeof(t_memory_stick));
        nueva_memory_stick->socket = socket;
        return nueva_memory_stick;
    }
    if (tipo == NUEVA_SWAP) {
        t_swap* nuevo_swap = malloc(sizeof(t_swap));
        nuevo_swap->socket = socket;
        swap = nuevo_swap;
        return nuevo_swap;
    }
    return NULL;
}

void generar_hilo_para_conexion(void* estructura_conexion, TipoConexion tipo) {
    if (tipo == NUEVA_CPU) {
        t_cpu* cpu = (t_cpu*) estructura_conexion;
        list_add(lista_cpus, cpu);
        pthread_t hilo_cpu;
        if (pthread_create(&hilo_cpu, NULL, (void*) manejar_cpu, cpu) != 0) {
            log_error(logger, "Error al crear el hilo para manejar la conexion CPU en socket %d", cpu->socket);
            free(cpu);
            return;
        }
        pthread_detach(hilo_cpu);
    }
    if (tipo == NUEVA_KERNEL_SCHEDULER) {
        t_kernel_scheduler* kernel_scheduler = (t_kernel_scheduler*) estructura_conexion;
        pthread_t hilo_kernel_scheduler;
        if (pthread_create(&hilo_kernel_scheduler, NULL, (void*) manejar_kernel_scheduler, kernel_scheduler) != 0) {
            log_error(logger, "Error al crear el hilo para manejar la conexion Kernel Scheduler en socket %d", kernel_scheduler->socket);
            free(kernel_scheduler);
            return;
        }
        pthread_detach(hilo_kernel_scheduler);
    }
    if (tipo == NUEVA_MEMORY_STICK) {
        t_memory_stick* memory_stick = (t_memory_stick*) estructura_conexion;
        list_add(lista_sticks, memory_stick);
        pthread_t hilo_memory_stick;
        if (pthread_create(&hilo_memory_stick, NULL, (void*) manejar_memory_stick, memory_stick) != 0) {
            log_error(logger, "Error al crear el hilo para manejar la conexion Memory Stick en socket %d", memory_stick->socket);
            free(memory_stick);
            return;
        }
        pthread_detach(hilo_memory_stick);
    }
    if (tipo == NUEVA_SWAP) {
        t_swap* swap = (t_swap*) estructura_conexion;
        pthread_t hilo_swap;
        if (pthread_create(&hilo_swap, NULL, (void*) manejar_swap, (void*)swap) != 0) {
            log_error(logger, "Error al crear el hilo para manejar la conexion Swap en socket %d", swap->socket);
            free(swap);
            return;
        }
        pthread_detach(hilo_swap);
    }
}