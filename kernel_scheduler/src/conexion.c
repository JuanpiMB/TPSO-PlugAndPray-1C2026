#include <headers/conexion.h>
int server_socket = -1;

void iniciar_servidor_kernel_scheduler() {
    server_socket = iniciar_servidor(logger, configuracion->puerto_escucha);
    if (server_socket == -1) {
        log_error(logger, "Error al iniciar el servidor en el puerto %s", configuracion->puerto_escucha);
        exit(EXIT_FAILURE);
    }
}

void conectarse_a_kernel_memory() {
    int kernel_memory_socket = crear_conexion(configuracion->ip_kernel_memory, configuracion->puerto_kernel_memory, logger);
    if (kernel_memory_socket == -1) {
        log_error(logger, "Error al conectar con Kernel Memory en el puerto %s", configuracion->puerto_kernel_memory);
        exit(EXIT_FAILURE);
    }
    t_kernel_memory* nueva_kernel_memory = malloc(sizeof(t_kernel_memory));
    nueva_kernel_memory->socket = kernel_memory_socket;
    kernel_memory = nueva_kernel_memory;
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
    }
    log_info(logger, "Estructura para conexion del cliente en socket %d generada correctamente", client_socket);
    generar_hilo_para_conexion(estructura_conexion, *(TipoConexion*)paquete->campos[0].dato);
    eliminar_paquete(paquete);
    // NO cierro el socket, el hilo se encarga de cerrarlo cuando termine.
}

void* generar_estructura_para_conexion(Paquete* paquete, int socket) {
    TipoConexion tipo = *(TipoConexion*)paquete->campos[0].dato;
    if (tipo == NUEVA_IO) {
        t_IO* nueva_io = malloc(sizeof(t_IO));
        nueva_io->socket = socket;
        nueva_io->tipo = *(int*)paquete->campos[1].dato;

        //registra la io
        pthread_mutex_lock(&mutex_ios);
        switch(nueva_io->tipo){
            case IO_STDIN: 
                io_stdin = nueva_io;
                break;
            case IO_STDOUT:
                io_stdout = nueva_io;
                break;
            case IO_SLEEP:
                io_sleep = nueva_io;
                break;
        }
        pthread_mutex_unlock(&mutex_ios);

        return nueva_io;
    }
    else if (tipo == NUEVA_CPU) {
        t_cpu* nueva_cpu = malloc(sizeof(t_cpu));
        nueva_cpu->socket = socket;
        nueva_cpu->identificador = *(int*)paquete->campos[1].dato;
        nueva_cpu->ocupado = false;   // inicialmente libre
        nueva_cpu->ejecutando_activamente = false;
        nueva_cpu->pid_actual = -1;
        pthread_mutex_init(&nueva_cpu->mutex_envio, NULL);
        
        //REGISTRAR LA CPU INMEDIATAMENTE
        pthread_mutex_lock(&mutex_cpus);
        list_add(lista_cpus, nueva_cpu);
        pthread_mutex_unlock(&mutex_cpus);
        sem_post(&sem_cpus_libres);    // avisar que hay una CPU disponible
        log_info(logger, "## CPU %d Conectada", nueva_cpu->identificador);
        // ---------------------------------------
        
        return nueva_cpu;
    }
    return NULL;
}

void generar_hilo_para_conexion(void* estructura_conexion, TipoConexion tipo) {
    if (tipo == NUEVA_IO) {
        t_IO* io = (t_IO*) estructura_conexion;
        pthread_t hilo_io;
        if (pthread_create(&hilo_io, NULL, (void*) manejar_io, io) != 0) {
            log_error(logger, "Error al crear el hilo para manejar la conexion IO en socket %d", io->socket);
            free(io);
            return;
        }
        pthread_detach(hilo_io);
    } else if (tipo == NUEVA_CPU) {
        t_cpu* cpu = (t_cpu*) estructura_conexion;
        pthread_t hilo_cpu;
        if (pthread_create(&hilo_cpu, NULL, (void*) manejar_cpu, cpu) != 0) {
            log_error(logger, "Error al crear el hilo para manejar la conexion CPU en socket %d", cpu->socket);
            free(cpu);
            return;
        }
        pthread_detach(hilo_cpu);
    }
}

void generar_hilo_kernel_memory() {
    pthread_t hilo_kernel_memory;
    if (pthread_create(&hilo_kernel_memory, NULL, (void*) manejar_kernel_memory, NULL) != 0) {
        log_error(logger, "Error al crear el hilo para manejar la conexion Kernel Memory en socket %d", kernel_memory->socket);
        free(kernel_memory);
        return;
    }
    pthread_detach(hilo_kernel_memory);
}

bool enviar_pcb(t_pcb* pcb, int socket_fd, t_log* logger) {
    bool resultado;
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = ENVIO_PCB;
    list_add(datos, &codigo_operacion);
    TipoDato tipo_codigo = INT;
    list_add(tipos, &tipo_codigo);
    // Agregar datos al paquete
    list_add(datos, &pcb->pid); //1
    TipoDato tipo_pid = INT;
    list_add(tipos, &tipo_pid);

    resultado = enviar_paquete(socket_fd, logger, datos, tipos);

    list_destroy(datos);
    list_destroy(tipos);
    return resultado;
}