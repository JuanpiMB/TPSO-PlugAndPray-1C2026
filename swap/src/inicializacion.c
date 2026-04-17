#include <headers/inicializacion.h>

t_log*logger = NULL;

void validar_argumentos(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Uso: %s <archivo_configuracion>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
}

void inicializar_swap(int argc, char* argv[]) {
    validar_argumentos(argc, argv);
    leer_configuracion(argv[1]);
    if (configuracion == NULL){
        fprintf("Error al cargar la configuracion\n");
        exit(EXIT_FAILURE);
    }
    logger = log_create("swap.log", "Swap", true, configuracion->log_level);
    if (logger == NULL) {
        fprintf(stderr, "Error al crear el logger\n");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Swap inicio correctamente");
    t_kernel_memory* kernel_memory = conectarse_a_kernel_memory();
    generar_hilo_kernel_memory((void*)kernel_memory);
    return;
}
