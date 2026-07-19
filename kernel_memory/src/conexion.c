#include <headers/conexion.h>

// Funciones de conexión generales

int iniciar_servidor_kernel_memory(char* puerto) {
    int server_socket = iniciar_servidor(logger, puerto);
    if (server_socket == -1) {
        log_error(logger, "Error al iniciar el servidor en el puerto %s", puerto);
        exit(EXIT_FAILURE);
    }
    return server_socket;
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
    while(1){
        int client_socket = esperar_cliente(server_socket, logger);
        if (client_socket == -1) continue;

        log_info(logger, "Nueva conexion aceptada: socket %d", client_socket);

        t_argumentos_conexiones_clientes* argumentos = malloc(sizeof(t_argumentos_conexiones_clientes));
        argumentos->client_socket = client_socket;

        if (server_socket == memoria_instrucciones_contextos->socket_servidor) {
            argumentos->funcion_generadora = generar_estructuras_modulos_memoria_instrucciones_contextos;
        } else {
            argumentos->funcion_generadora = generar_estructura_para_conexion;
        }

        pthread_t hilo_cliente;
        pthread_create(&hilo_cliente, NULL, (void*) manejar_cliente, (void*)argumentos);
        pthread_detach(hilo_cliente);
    }
}

void manejar_cliente(void* argumentos_conexiones_clientes) {
    t_argumentos_conexiones_clientes* args = (t_argumentos_conexiones_clientes*)argumentos_conexiones_clientes;

    int client_socket = args->client_socket;
    void (*funcion_generadora)(Paquete*, int) = args->funcion_generadora;

    free(args);

    Paquete* paquete = recibir_datos(client_socket, logger);
    funcion_generadora(paquete, client_socket);
    eliminar_paquete(paquete);
}


void generar_estructura_para_conexion(Paquete* paquete, int socket_cliente) {
    TipoConexion modulo = *(TipoConexion*)paquete->campos[0].dato;
    if (tipo == NUEVA_CPU) {
        t_cpu* nueva_cpu = malloc(sizeof(t_cpu));
        nueva_cpu->socket = socket_cliente;
        nueva_cpu->identificador = *(int*)paquete->campos[1].dato;
        return nueva_cpu;
    }
    if (tipo == NUEVA_KERNEL_SCHEDULER) {
        kernel_scheduler = malloc(sizeof(t_kernel_scheduler));
        kernel_scheduler->socket = socket_cliente;
        return kernel_scheduler;
    }
    if (tipo == NUEVA_MEMORY_STICK) {
        t_memory_stick* nueva_memory_stick = malloc(sizeof(t_memory_stick));
        nueva_memory_stick->socket = socket_cliente;
        return nueva_memory_stick;
    }
    if (tipo == NUEVA_SWAP) {
        t_swap* nuevo_swap = malloc(sizeof(t_swap));
        nuevo_swap->socket = socket_cliente;
        swap = nuevo_swap;
        return nuevo_swap;
    }
    return;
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

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones de manejo de conexion de la memoria de instrucciones y contextos


void iniciar_servidor_memoria_instrucciones_contextos() {
    int socket_memoria_instrucciones_contextos = iniciar_servidor_kernel_memory(configuracion->puerto_escucha_memoria_contextos_ejecucion);
    crear_hilo_escucha(socket_memoria_instrucciones_contextos);
}

void generar_estructuras_modulos_memoria_instrucciones_contextos(Paquete* paquete, int socket_cliente) {
    TipoConexion modulo = *(TipoConexion*)paquete->campos[0].dato;
    switch (modulo)
    {
    case NUEVA_CPU:
        t_cpu* nueva_cpu = malloc(sizeof(t_cpu));
        nueva_cpu->socket = socket_cliente;
        nueva_cpu->identificador = *(int*)paquete->campos[1].dato;
        nueva_cpu->conectada = true;
        list_add(memoria_instrucciones_contextos->lista_cpus, nueva_cpu);
        generar_hilo_nueva_cpu_memoria_instrucciones_contextos(nueva_cpu);
        break;
    case NUEVA_KERNEL_SCHEDULER:
        memoria_instrucciones_contextos->kernel_scheduler = malloc(sizeof(t_kernel_scheduler));
        memoria_instrucciones_contextos->kernel_scheduler->socket = socket_cliente;
        generar_hilo_nuevo_kernel_scheduler_memoria_instrucciones_contextos(memoria_instrucciones_contextos->kernel_scheduler);
        break;
    default:
        break;
    }
}

void generar_hilo_nueva_cpu_memoria_instrucciones_contextos(t_cpu* cpu) {
    pthread_t hilo_cpu;
    if (pthread_create(&hilo_cpu, NULL, (void*) memoria_instrucciones_contextos_peticiones_cpu, cpu) != 0) {
        log_error(logger, "Error al crear el hilo para manejar la conexion CPU en socket %d", cpu->socket);
        free(cpu);
        return;
    }
    pthread_detach(hilo_cpu);
}

void generar_hilo_nuevo_kernel_scheduler_memoria_instrucciones_contextos(t_kernel_scheduler* kernel_scheduler) {
    pthread_t hilo_kernel_scheduler;
    if (pthread_create(&hilo_kernel_scheduler, NULL, (void*) manejar_kernel_scheduler, kernel_scheduler) != 0) {
        log_error(logger, "Error al crear el hilo para manejar la conexion Kernel Scheduler en socket %d", kernel_scheduler->socket);
        free(kernel_scheduler);
        return;
    }
    pthread_detach(hilo_kernel_scheduler);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------

void iniciar_servidor_memoria_usuario() {
    int socket_memoria_usuario = iniciar_servidor_kernel_memory(configuracion->puerto_escucha_memoria_usuario);
    crear_hilo_escucha(socket_memoria_usuario);
}

