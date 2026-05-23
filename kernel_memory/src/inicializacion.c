#include <headers/inicializacion.h>

t_log*logger = NULL;
void* memoria_principal;
t_list* lista_particiones;
t_list* lista_contextos;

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
    return;
}

void inicializar_memoria_principal(int tamanio) {
    memoria_principal = malloc(tamanio);
    
    lista_particiones = list_create();

    t_bloque_memoria* particion_inicial = malloc(sizeof(t_bloque_memoria));
    particion_inicial->inicio = 0;
    particion_inicial->tamanio = tamanio;
    particion_inicial->libre = true;

    list_add(lista_particiones, particion_inicial);
    printf("Memoria principal inicializada con %u bytes.\n", tamanio);
}

void inicializar_listas() {
    lista_contextos = list_create();
}