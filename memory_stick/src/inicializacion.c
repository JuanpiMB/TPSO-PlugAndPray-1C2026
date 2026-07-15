#include <headers/inicializacion.h>

t_log* logger = NULL;
void* memoria = NULL;
int tam_segmento;

void validar_argumentos(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <archivo_configuracion> <tam>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
}

void inicializar_memory_stick(int argc, char* argv[]) {
    validar_argumentos(argc, argv);
    leer_configuracion(argv[1]);
    logger = log_create("memory_stick.log", "Memory Stick", true, configuracion->log_level);
    if (logger == NULL) {
        fprintf(stderr, "Error al crear el logger\n");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Memory Stick iniciado correctamente");
    tam_segmento = atoi(argv[2]);
    memoria = malloc(tam_segmento);
    t_kernel_memory* kernel_memory = conectarse_a_kernel_memory();
    generar_hilo_kernel_memory((void*)kernel_memory);
    iniciar_servidor_memory_stick();
    crear_hilo_escucha();
    return;
}