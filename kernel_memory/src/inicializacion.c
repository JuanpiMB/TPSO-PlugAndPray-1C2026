#include <headers/inicializacion.h>

t_log*logger = NULL;
void* memoria_principal;
t_list* lista_contextos;
t_list* lista_sticks;
t_list* lista_cpus;
t_kernel_scheduler* kernel_scheduler;
t_swap* swap;
t_list* lista_segmentos_libres;
t_list* lista_tablas_segmentos;
t_list* lista_pedidos_lectura_io;
t_list* lista_pedidos_lectura_swap;
int id_lectura_global = 0;
int tam_bloque;
void* bitmap_bloques;
t_tabla_segmentos* tabla_procesos_desuspendiendose;
sem_t mutex_desuspension;
sem_t sem_esperar_compactacion;
sem_t sem_esperar_segmento_compactacion;
int hilos_esperando_compactacion = 0;
t_list* lista_pedidos_lectura_compactacion;
sem_t sem_pedidos_lectura_compactacion;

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
    inicializar_listas();
    log_info(logger, "Kernel memory iniciado correctamente");
    iniciar_servidor_kernel_memory();
    crear_hilo_escucha();
    //pruebas();
    return;
}

void inicializar_listas() {
    lista_contextos = list_create();
    lista_sticks = list_create();
    lista_segmentos_libres = list_create();
    lista_tablas_segmentos = list_create();
    lista_pedidos_lectura_io = list_create();
    lista_pedidos_lectura_swap = list_create();
    lista_pedidos_lectura_compactacion = list_create();
    lista_cpus = list_create();
}

void inicializar_semaforos() {
    sem_init(&mutex_desuspension, 0, 1);
    sem_init(&sem_esperar_compactacion, 0, 0);
    sem_init(&sem_esperar_segmento_compactacion, 0, 0);
    sem_init(&sem_pedidos_lectura_compactacion, 0, 0);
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