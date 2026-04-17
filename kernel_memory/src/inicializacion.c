#include <headers/inicializacion.h>

t_log*logger = NULL;

void validar_argumentos(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Uso: %s <archivo_configuracion>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
}

void inicializar_kernel_memory(int argc, char* argv[]) {
    validar_argumentos(argc, argv);
    leer_configuracion(argv[1]);
    if (configuracion == NULL){
        fprintf("Error al cargar la configuracion\n");
        exit(EXIT_FAILURE);
    }
    logger = log_create("kernel_memory.log", "Kernel Memory", true, configuracion->log_level);
    if (logger == NULL) {
        fprintf(stderr, "Error al crear el logger\n");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Kernel memory iniciado correctamente");
    iniciar_servidor_kernel_memory();
    crear_hilo_escucha();
    return;
}
