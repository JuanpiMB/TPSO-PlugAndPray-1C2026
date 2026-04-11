#include <headers/inicializacion.h>

t_log*logger = NULL;
int identificador_modulo;

void validar_argumentos(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <archivo_configuracion> <identificador>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
}

void inicializar_cpu(int argc, char* argv[]) {
    validar_argumentos(argc, argv);
    leer_configuracion(argv[1]);
    logger = log_create("cpu.log", "CPU", true, configuracion->log_level);
    if (logger == NULL) {
        fprintf(stderr, "Error al crear el logger\n");
        exit(EXIT_FAILURE);
    }
    identificador_modulo = atoi(argv[2]);
    t_kernel_memory* kernel_memory = conectarse_a_kernel_memory();
    generar_hilo_kernel_memory((void*)kernel_memory);
    t_kernel_scheduler* kernel_scheduler = conectarse_a_kernel_scheduler();
    generar_hilo_kernel_scheduler((void*)kernel_scheduler);
    t_memory_stick* memory_stick = conectarse_a_memory_stick();
    generar_hilo_memory_stick((void*)memory_stick);
    return;
}
