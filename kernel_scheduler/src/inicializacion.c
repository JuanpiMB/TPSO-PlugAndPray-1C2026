#include <headers/inicializacion.h>

t_log*logger = NULL;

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

    t_kernel_memory* kernel_memory = conectarse_a_kernel_memory();
    generar_hilo_kernel_memory((void*)kernel_memory);
    iniciar_servidor_kernel_scheduler();
    crear_hilo_escucha();
    return;
}
