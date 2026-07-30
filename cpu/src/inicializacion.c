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
sem_t sem_cpu_libre;

sem_t escritura_devuelta;
sem_t lectura_devuelta;
sem_t traduccion_devuelta;
sem_t sem_tam_max_segmento_listo;

bool resultado_escritura_memoria;
bool resultado_lectura_memoria;
bool resultado_traduccion_memoria;

uint8_t* destino_lectura_compartido;
uint32_t dirfisica_resultado_compartido;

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

    inicializar_semaforos();
    inicializar_memory_sticks();//en mmu. se conecta a los sticks antes de poder manejarlos mediante el kernel memory, asi el memory puede enviar el mensaje una vez ya leyo el config

    identificador_modulo = (int) valor_convertido;
    log_info(logger, "CPU iniciada correctamente. ID: %d", identificador_modulo);
    
    kernel_memory = conectarse_a_kernel_memory();
    generar_hilo_kernel_memory((void*)kernel_memory);
    kernel_scheduler = conectarse_a_kernel_scheduler();
    generar_hilo_kernel_scheduler((void*)kernel_scheduler);

    return;
}

void inicializar_semaforos() {
    sem_init(&sem_instruccion_recibida, 0, 0);
    sem_init(&sem_pcb_disponible, 0, 0);
    sem_init(&sem_contexto_listo, 0, 0);
    sem_init(&escritura_devuelta, 0, 0);
    sem_init(&lectura_devuelta, 0, 0);
    sem_init(&traduccion_devuelta, 0, 0);
    sem_init(&sem_tam_max_segmento_listo, 0, 0);
    sem_init(&sem_cpu_libre, 0, 1);//arranca en 1 porque esta libre
}
