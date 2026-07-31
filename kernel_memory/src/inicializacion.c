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
        exit(EXIT_FAILURE);
    }
    logger = log_create("kernel_memory.log", "Kernel Memory", true, configuracion->log_level);
    log_info(logger, "Logger creado correctamente");
    if (logger == NULL) {
        fprintf(stderr, "Error al crear el logger\n");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Kernel memory iniciado correctamente");
    inicializar_memoria_usuario_datos();
    inicializar_memoria_instrucciones_contextos();
    iniciar_servidor_kernel_memory(configuracion->puerto_escucha);
    //pruebas();
    return;
}

/*
void pruebas(){
    t_memory_stick* stick1 = malloc(sizeof(t_memory_stick));
    stick1->tam = 500;
    list_add(lista_sticks, stick1);
    t_memory_stick* stick2 = malloc(sizeof(t_memory_stick));
    stick2->tam = 500;
    list_add(lista_sticks, stick2);
    crear_tabla_segmentos(1);
    crear_tabla_segmentos(2);
    crear_tabla_segmentos(3);
    t_tabla_segmentos* tabla1 = obtener_tabla_segmentos(3);
    if (tabla1 != NULL){
        log_info(logger, "Tabla de segmentos del PID 2 encontrada correctamente");
    } else {
        log_error(logger, "Error al encontrar la tabla de segmentos del PID 2");
    }
    crear_segmento(3, 100, 1);
    crear_segmento(2, 300, 1);
    crear_segmento(3, 600, 2);
    t_tabla_segmentos* tabla2 = obtener_tabla_segmentos(2);
    if (tabla2 != NULL && list_size(tabla1->segmentos) == 2){
        log_info(logger, "Segmentos del PID 3 creados correctamente");
    } else {
        log_error(logger, "Error al crear los segmentos del PID 3");
    }
    
}
*/