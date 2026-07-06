#include <headers/inicializacion.h>

t_log*logger = NULL;
t_estados* estados = NULL;
t_list* lista_cpus = NULL;
t_cola_prioridades* cola_multinivel = NULL;
t_kernel_memory* kernel_memory = NULL; // Estructura para la conexión con Kernel Memory.
int proximo_pid = 0; // Variable para asignar el próximo PID disponible.
sem_t sem_cpus_libres;
sem_t sem_ready;
sem_t sem_new;
pthread_mutex_t mutex_ready;
pthread_mutex_t mutex_exec;
pthread_mutex_t mutex_cpus;
pthread_mutex_t mutex_new;
pthread_mutex_t mutex_block;
pthread_mutex_t mutex_suspended_ready;
pthread_mutex_t mutex_suspended_block;
t_cola_prioridades** colas_multinivel = NULL;
int cantidad_prioridades = 0;

t_dictionary* io_sockets = NULL;
t_dictionary* procesos_por_pid = NULL;


void validar_argumentos(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <archivo_configuracion> <path_proceso_inicial>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
}

void inicializar_kernel_scheduler(int argc, char* argv[]) {
    validar_argumentos(argc, argv);
    leer_configuracion(argv[1]);
    if (configuracion == NULL) {
        fprintf(stderr, "Error al cargar la configuracion\n");
        exit(EXIT_FAILURE);
    }
    logger = log_create("kernel_scheduler.log", "Kernel Scheduler", true, configuracion->log_level);
    if (logger == NULL) {
        fprintf(stderr, "Error al crear el logger\n");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Kernel Scheduler iniciado correctamente");

    inicializar_listas();
    inicializar_semaforos();

    io_sockets = dictionary_create();
    procesos_por_pid = dictionary_create();

    conectarse_a_kernel_memory();
    generar_hilo_kernel_memory();
    iniciar_servidor_kernel_scheduler();
    crear_hilo_escucha();
    crear_proceso(argv[2], 0);
    iniciar_hilo_planificador_corto_plazo();
    iniciar_hilo_planificador_largo_plazo();
    return;
}

void inicializar_listas(){
    estados = malloc(sizeof(t_estados));
    estados->lista_ready = list_create();
    estados->lista_exec = list_create();
    estados->lista_exit = list_create();
    estados->lista_block = list_create();
    estados->lista_new = list_create();
    estados->lista_suspended_ready = list_create();
    estados->lista_suspended_block = list_create();

    lista_cpus = list_create();
}

void inicializar_semaforos(){
    sem_init(&sem_cpus_libres, 0, 0);
    sem_init(&sem_ready, 0, 0);
    sem_init(&sem_new, 0, 0);
    pthread_mutex_init(&mutex_ready, NULL);
    pthread_mutex_init(&mutex_exec, NULL);
    pthread_mutex_init(&mutex_cpus, NULL);
    pthread_mutex_init(&mutex_new, NULL);
    pthread_mutex_init(&mutex_block, NULL);
    pthread_mutex_init(&mutex_suspended_ready, NULL);
    pthread_mutex_init(&mutex_suspended_block, NULL);
}


void inicializar_cola_multinivel(){
    cola_multinivel = malloc(sizeof(t_cola_prioridades));
    cola_multinivel->cola = queue_create();
}

void destruir_kernel_scheduler() {
    if (io_sockets) {
        // Liberar los punteros a int almacenados
        void _destruir_socket(void* value) {
            free(value);
        }
        dictionary_destroy_and_destroy_elements(io_sockets, _destruir_socket);
    }
    if (procesos_por_pid) {
        // No destruyo los PCB porque se liberan en otro lado 
        dictionary_destroy(procesos_por_pid);
    }
}