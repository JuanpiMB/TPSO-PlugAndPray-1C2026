#include <headers/inicializacion.h>

t_log* logger = NULL;
void* memoria = NULL;
int tam_memoria = 0;
pthread_mutex_t mutex_memoria;

void validar_argumentos(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <archivo_configuracion> <tam>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
}

void inicializar_memory_stick(int argc, char* argv[]) {
    validar_argumentos(argc, argv);
    leer_configuracion(argv[1]);
    if (configuracion == NULL) {
        fprintf(stderr, "Error al cargar el config\n");
        exit(EXIT_FAILURE);
    }
    char* nombre_log = string_from_format("memory_stick_%s.log", configuracion->puerto_escucha);
    char* nombre_proceso = string_from_format("Memory Stick %s", configuracion->puerto_escucha);
    logger = log_create(nombre_log, nombre_proceso, true, configuracion->log_level);
    free (nombre_log);
    free (nombre_proceso);
    if (logger == NULL) {
        fprintf(stderr, "Error al crear el logger\n");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Memory Stick iniciado correctamente");
    tam_memoria = atoi(argv[2]);
    memoria = malloc(tam_memoria);
    if (memoria == NULL) {
        fprintf(stderr, "Error al asignar memoria\n");
        exit(EXIT_FAILURE);
    }
    pthread_mutex_init(&mutex_memoria, NULL);
    t_kernel_memory* kernel_memory = conectarse_a_kernel_memory();
    generar_hilo_kernel_memory((void*)kernel_memory);
    iniciar_servidor_memory_stick();
    crear_hilo_escucha();
    return;
}