#include <headers/conexion.h>

// Funciones de conexión generales

void iniciar_servidor_kernel_memory(char* puerto) {
    int server_socket = iniciar_servidor(logger, puerto);
    if (server_socket == -1) {
        log_error(logger, "Error al iniciar el servidor en el puerto %s", puerto);
        exit(EXIT_FAILURE);
    }
    crear_hilo_escucha(server_socket);
}

void crear_hilo_escucha(int server_socket) {
    pthread_t hilo_escucha;
    int* socket_servidor = malloc(sizeof(int));
    *socket_servidor = server_socket;
    pthread_create(&hilo_escucha, NULL, (void*) escuchar_conexiones, (void*)socket_servidor);
    pthread_detach(hilo_escucha);
}

void escuchar_conexiones(void *socket_servidor) {
    int server_socket = *(int*)socket_servidor;
    free(socket_servidor);
    while(1){
        int* socket_cliente = malloc(sizeof(int));
        *socket_cliente = esperar_cliente(server_socket, logger);

        pthread_t hilo_cliente;
        pthread_create(&hilo_cliente, NULL, (void*) manejar_cliente, (void*)socket_cliente);
        pthread_detach(hilo_cliente);
    }
}

void manejar_cliente(void *socket_cliente) {
    int client_socket = *(int*)socket_cliente;
    free(socket_cliente);

    Paquete* paquete = recibir_datos(client_socket, logger);
    generar_estructuras_modulos(paquete, client_socket);
    eliminar_paquete(paquete);
}

void generar_estructuras_modulos(Paquete* paquete, int socket_cliente){
    TipoConexion modulo = *(TipoConexion*)paquete->campos[0].dato;
    log_info(logger, "modulo: %i", modulo);
    switch (modulo)
    {
    case NUEVA_CPU:

        
    t_cpu* nueva_cpu = malloc(sizeof(t_cpu));
        nueva_cpu->socket = socket_cliente;
        nueva_cpu->identificador = *(int*)paquete->campos[1].dato;
        nueva_cpu->conectada = true;

        list_add(memoria_instrucciones_contextos->lista_cpus, nueva_cpu);

        generar_hilo_nueva_cpu(nueva_cpu);

        break;
    case NUEVA_KERNEL_SCHEDULER:
        log_info(logger, "Nueva scheduler");
        memoria_instrucciones_contextos->kernel_scheduler = malloc(sizeof(t_kernel_scheduler));
        memoria_instrucciones_contextos->kernel_scheduler->socket = socket_cliente;

        generar_hilo_nuevo_kernel_scheduler(memoria_instrucciones_contextos->kernel_scheduler);

        break;

    case NUEVA_MEMORY_STICK:
        t_memory_stick* nueva_memory_stick = malloc(sizeof(t_memory_stick));

        nueva_memory_stick->socket = socket_cliente;
        nueva_memory_stick->tam = 0;

        list_add(memoria_usuario_datos->lista_sticks, nueva_memory_stick);

        generar_hilo_nuevo_memory_stick(nueva_memory_stick);

        break;

    case NUEVA_SWAP:
        memoria_usuario_datos->swap = malloc(sizeof(t_swap));

        memoria_usuario_datos->swap->socket = socket_cliente;
        memoria_usuario_datos->swap->tam_swap = 1;//si se inicia en 0 hay error aritmetico en bitmap data
        memoria_usuario_datos->swap->tam_bloque = 1;//si se inicia en 0 hay error aritmetico en bitmap data
        memoria_usuario_datos->swap->bitmap_data = malloc(memoria_usuario_datos->swap->tam_swap / memoria_usuario_datos->swap->tam_bloque / 8);
        memoria_usuario_datos->swap->bitmap_bloques = bitarray_create_with_mode(memoria_usuario_datos->swap->bitmap_data, memoria_usuario_datos->swap->tam_swap / memoria_usuario_datos->swap->tam_bloque / 8, MSB_FIRST);
        
        generar_hilo_nuevo_swap(memoria_usuario_datos->swap);

        break;

    default:
        break;
    }
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones de manejo de conexion de la memoria de instrucciones y contextos

void generar_hilo_nueva_cpu(t_cpu* cpu) {
    log_info(logger, "## CPU %d Conectada", cpu->identificador);
    pthread_t hilo_cpu;
    if (pthread_create(&hilo_cpu, NULL, (void*) manejar_peticiones_cpu, cpu) != 0) {
        log_error(logger, "Error al crear el hilo para manejar la conexion CPU en socket %d", cpu->socket);
        free(cpu);
        return;
    }
    pthread_detach(hilo_cpu);
}

void generar_hilo_nuevo_kernel_scheduler(t_kernel_scheduler* kernel_scheduler) {
    log_info(logger, "## Kernel Scheduler Conectado - FD de socket: %d", kernel_scheduler->socket);
    pthread_t hilo_kernel_scheduler;
    if (pthread_create(&hilo_kernel_scheduler, NULL, (void*) manejar_peticiones_kernel_scheduler, kernel_scheduler) != 0) {
        log_error(logger, "Error al crear el hilo para manejar la conexion Kernel Scheduler en socket %d", kernel_scheduler->socket);
        free(kernel_scheduler);
        return;
    }
    pthread_detach(hilo_kernel_scheduler);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones de manejo de conexion de la memoria de usuario y datos

void generar_hilo_nuevo_memory_stick(t_memory_stick* memory_stick) {
    log_info(logger, "## Memory Stick de tamaño %d Conectada", memory_stick->tam);
    pthread_t hilo_memory_stick;
    if (pthread_create(&hilo_memory_stick, NULL, (void*) manejar_peticiones_memory_stick, memory_stick) != 0) {
        log_error(logger, "Error al crear el hilo para manejar la conexion Memory Stick en socket %d", memory_stick->socket);
        free(memory_stick);
        return;
    }
    pthread_detach(hilo_memory_stick);
}

void generar_hilo_nuevo_swap(t_swap* swap) {
    pthread_t hilo_swap;
    if (pthread_create(&hilo_swap, NULL, (void*) manejar_peticiones_swap, (void*)swap) != 0) {
        log_error(logger, "Error al crear el hilo para manejar la conexion Swap en socket %d", swap->socket);
        free(swap);
        return;
    }
    pthread_detach(hilo_swap);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones de desconexión y manejo de errores

void desconectar_cpu(t_cpu* cpu) {
    list_remove_element(memoria_instrucciones_contextos->lista_cpus, cpu);
    log_info(logger, "CPU desconectada en socket %d", cpu->socket);
    close(cpu->socket);
    free(cpu);
}

void desconectar_kernel_scheduler(t_kernel_scheduler* kernel_scheduler) {
    log_error(logger, "Desconectando kernel scheduler en socket %d", kernel_scheduler->socket);
    close(kernel_scheduler->socket);
    free(kernel_scheduler);
}

void abortar_proceso_memoria(int pid, char* pid_str, int socket_cpu) {
   
    avisar_error_cpu(socket_cpu, pid);
    avisar_error_scheduler(pid);
    
   
    if (pid_str != NULL) {
        eliminar_proceso(pid_str);
    }
}