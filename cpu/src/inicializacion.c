#include <headers/inicializacion.h>

t_log*logger = NULL;
int identificador_modulo;
char* instruccion_actual;
t_pcb* pcb_en_ejecucion;
t_kernel_memory* kernel_memory;
t_kernel_scheduler* kernel_scheduler;
sem_t sem_instruccion_recibida;
sem_t sem_pcb_disponible;
sem_t sem_contexto_listo; 

void validar_argumentos(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <archivo_configuracion> <identificador>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
}

void inicializar_cpu(int argc, char* argv[]) {
    validar_argumentos(argc, argv);

    leer_configuracion(argv[1]);
    if (configuracion == NULL){
        fprintf(stderr, "Error al cargar el config\n");
        exit(EXIT_FAILURE);
    }
    logger = log_create("cpu.log", "CPU", true, configuracion->log_level);
    if (logger == NULL) {
        fprintf(stderr, "Error al crear el logger\n");
        exit(EXIT_FAILURE);
    }
    char* fin_conversion;
    long valor_convertido = strtol(argv[2], &fin_conversion, 10);
    if (*fin_conversion != '\0'){ // si queda algo sin convertir, es invalido
        fprintf(stderr, "Error: el identificador '%s' no es un numero valido\n", argv[2]);
        exit(EXIT_FAILURE);
    }
    
    identificador_modulo = (int) valor_convertido;
    pcb_en_ejecucion = malloc(sizeof(t_pcb));
    if (pcb_en_ejecucion == NULL) {
        log_error(logger, "No se pudo asignar memoria para pcb_en_ejecucion");
        exit(EXIT_FAILURE);
    }
    memset(pcb_en_ejecucion, 0, sizeof(t_pcb));

    log_info(logger, "CPU iniciada correctamente. ID: %d", identificador_modulo);
    inicializar_semaforos();

    t_kernel_memory* kernel_memory = conectarse_a_kernel_memory();
    generar_hilo_kernel_memory((void*)kernel_memory);
    t_kernel_scheduler* kernel_scheduler = conectarse_a_kernel_scheduler();
    generar_hilo_kernel_scheduler((void*)kernel_scheduler);
    t_memory_stick* memory_stick = conectarse_a_memory_stick();
    generar_hilo_memory_stick((void*)memory_stick);
    return;
}

void inicializar_semaforos() {
    sem_init(&sem_instruccion_recibida, 0, 0);
    sem_init(&sem_pcb_disponible, 0, 0); // creo que ya no lo uso
    sem_init(&sem_contexto_listo, 0, 0);
}
