#include <headers/inicializacion.h>

t_log* logger = NULL;
TipoIO tipo;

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
    char* tipo_str = argv[2];
    tipo = parsear_tipo_io(tipo_str);

    char* nombre_log = string_from_format("io_%s.log", tipo_str);
    char* nombre_proceso = string_from_format("IO %s", tipo_str);
    logger = log_create(nombre_log, nombre_proceso, true, configuracion->log_level);
    free(nombre_log);
    free(nombre_proceso);

    if (logger == NULL) {
        fprintf(stderr, "Error al crear el logger\n");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Modulo de IO iniciado correctamente. Tipo: %s",tipo_str);
    t_kernel_scheduler* kernel_scheduler = conectarse_a_kernel_scheduler();
    generar_hilo_kernel_scheduler((void*)kernel_scheduler);
    return;
}

static TipoIO parsear_tipo_io(char* tipo_str) {
    if (strcmp(tipo_str, "SLEEP") == 0) return IO_SLEEP;
    if (strcmp(tipo_str, "STDIN") == 0) return IO_STDIN;
    if (strcmp(tipo_str, "STDOUT") == 0) return IO_STDOUT;
    fprintf(stderr, "Tipo de IO desconocido: %s. Valores válidos: SLEEP, STDIN, STDOUT\n", tipo_str);
    exit(EXIT_FAILURE);
}

/*
bool enviar_tipo_io_kernel_scheduler(int socket, char* tipo){
    int tipo_io;
    bool resultado;
    if (strcmp(tipo, "SLEEP") == 0){
        tipo_io = IO_SLEEP;
    } else if (strcmp(tipo, "STDIN") == 0) {
        tipo_io = IO_STDIN;
    } else if (strcmp(tipo, "STDOUT") == 0) {
        tipo_io = IO_STDOUT;
    } else {
        return false;
    }

    t_list* datos_respuesta = list_create();
    t_list* tipos_respuesta = list_create();
    int tipo_int = INT;

    list_add(datos_respuesta, &tipo_io);
    list_add(tipos_respuesta, &tipo_int);

    resultado = enviar_paquete(socket, logger, datos_respuesta, tipos_respuesta);
    list_destroy(datos_respuesta);
    list_destroy(tipos_respuesta);
    return resultado; 
}
*/