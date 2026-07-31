#include <headers/conexion.h>

int server_socket = -1;

void iniciar_servidor_memory_stick() {
    server_socket = iniciar_servidor(logger, configuracion->puerto_escucha);
    if (server_socket == -1) {
        log_error(logger, "Error al iniciar el servidor en el puerto %s", configuracion->puerto_escucha);
        exit(EXIT_FAILURE);
    }
}

t_kernel_memory* conectarse_a_kernel_memory() {
    int kernel_memory_socket = crear_conexion(configuracion->ip_kernel_memory, configuracion->puerto_kernel_memory, logger);
    if (kernel_memory_socket == -1) {
        log_error(logger, "Error al conectar con Kernel Memory en el puerto %s", configuracion->puerto_kernel_memory);
        exit(EXIT_FAILURE);
    }
    t_kernel_memory* nueva_kernel_memory = malloc(sizeof(t_kernel_memory));
    nueva_kernel_memory->socket = kernel_memory_socket;
    log_info(logger, "## Conectado a Kernel Memory");
    return nueva_kernel_memory;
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
    if (tipo == NUEVA_CPU) {
        t_cpu* nueva_cpu = malloc(sizeof(t_cpu));
        nueva_cpu->socket = socket;
        nueva_cpu->identificador = *(int*)paquete->campos[1].dato;
        log_info(logger, "## CPU %d Conectada", nueva_cpu->identificador);
        return nueva_cpu;
    }
    return NULL;
}

void generar_hilo_para_conexion(void* estructura_conexion, TipoConexion tipo) {
    if (tipo == NUEVA_CPU) {
        t_cpu* cpu = (t_cpu*) estructura_conexion;
        pthread_t hilo_cpu;
        if (pthread_create(&hilo_cpu, NULL, (void*) manejar_cpu, cpu) != 0) {
            log_error(logger, "Error al crear el hilo para manejar la conexion CPU en socket %d", cpu->socket);
            close(cpu->socket);
            free(cpu);
            return;
        }
        pthread_detach(hilo_cpu);
    }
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

void responder_escritura(int socket, int resultado) {
    int codigo_operacion = CONFIRMACION_ESCRITURA;
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int tipo_int = INT;
    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_int);
    list_add(datos, &resultado);
    list_add(tipos, &tipo_int);
    if (!enviar_paquete(socket, logger, datos, tipos)) {
        log_error(logger, "Error al enviar respuesta de escritura correcta a Kernel Memory en socket %d", socket);
    }
    list_destroy(datos);
    list_destroy(tipos);
}