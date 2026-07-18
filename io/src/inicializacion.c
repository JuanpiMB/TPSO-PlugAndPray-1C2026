#include <headers/inicializacion.h>

t_log*logger = NULL;
char* tipo;

void validar_argumentos(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <archivo_configuracion> <tipo>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
}

void inicializar_io(int argc, char* argv[]) {
    validar_argumentos(argc, argv);
    leer_configuracion(argv[1]);
    if (configuracion == NULL) {
        fprintf(stderr, "Error al cargar la configuracion\n");
        exit(EXIT_FAILURE);
    }
    tipo = argv[2];
    logger = log_create("io.log", "IO", true, configuracion->log_level);
    if (logger == NULL) {
        fprintf(stderr, "Error al crear el logger\n");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Modulo de IO iniciado correctamente. Tipo: %s",tipo);
    t_kernel_scheduler* kernel_scheduler = conectarse_a_kernel_scheduler();
    generar_hilo_kernel_scheduler((void*)kernel_scheduler);
    return;
}


