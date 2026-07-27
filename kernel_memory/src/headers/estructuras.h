#ifndef HEADERS_ESTRUCTURAS_H_
#define HEADERS_ESTRUCTURAS_H_

#include <utils/utils.h>



// Estructuras de datos

//---------------------------------------------------------------------------------------------------------------------------
// Modulos

typedef struct KERNEL_SCHEDULER {
    int socket;
} t_kernel_scheduler;

typedef struct CPU {
    int socket;
    int identificador;
    bool conectada;
} t_cpu;

typedef struct MEMORY_STICK {
    int socket;
    int tam;
} t_memory_stick;
typedef struct Swap {
    int socket;
    int tam_swap;
    int tam_bloque;
    void* bitmap_data;
    t_bitarray* bitmap_bloques;
} t_swap;

//---------------------------------------------------------------------------------------------------------------------------
// Configuracion

/**
 * Estructura que representa la configuracion del proceso storage.
 * Contiene el puerto de escucha, configuracion de fresh start,
 * punto de montaje, retardos y nivel de logueo.
 * 
 * puerto_escucha: Puerto en el que el storage escucha conexiones.
 * fresh_start: Indica si se debe hacer un fresh start.
 * punto_montaje: Punto de montaje del sistema de archivos.
 * retardo_operacion: Retardo para operaciones generales.
 * retardo_acceso_bloque: Retardo para acceso a bloques.
 * log_level: Nivel de logueo.
 */
typedef struct CONFIGURACION{
    char* puerto_escucha_memoria_contextos_ejecucion;
    char* puerto_escucha_memoria_usuario;
    t_log_level log_level;
    int segment_max_size;
    int allocation_strategy;
    int instruction_delay;
    int compaction_delay;
    char* scripts_basepath;
} t_configuracion;

typedef enum {
    BEST_FIT,
    WORST_FIT
} t_allocation_strategy;

extern t_log* logger;
extern t_configuracion* configuracion;
extern t_log* logger_debug;

//---------------------------------------------------------------------------------------------------------------------------
// Segmentacion

typedef struct TABLA_SEGMENTOS {
    t_list* segmentos;
    t_list* bloques_segmentos;
} t_tabla_segmentos;

typedef struct SEGMENTO {
    int id;
    int inicio;
    int tam;
} t_segmento;

typedef struct PEDIDO_LECTURA {
    int id;
    char* datos;
    int tam;
    int pid;
    int id_segmento;
    int bytes_recibidos;
} t_pedido_lectura;

typedef struct {
    int num_bloque;
    int pid;
    int id_segmento;
    int tam_segmento_original;
} t_bloque_segmento;

//---------------------------------------------------------------------------------------------------------------------------
// Contexto de ejecucion de memoria

typedef struct CONTEXTO_PROCESO {
    int pid;
    t_list* instrucciones;
    t_registros* registros;
    t_tabla_segmentos* tabla_segmentos;
    pthread_mutex_t mutex_contexto;
}t_contexto_proceso;

//---------------------------------------------------------------------------------------------------------------------------
// Estructuras para argumentos/retornos de multiples variables

typedef struct {
    t_contexto_proceso* contexto;
    t_segmento* segmento;
} t_info_busqueda;

typedef struct {
    int client_socket;
    void (*funcion_generadora)(Paquete*, int);
} t_argumentos_conexiones_clientes;



//---------------------------------------------------------------------------------------------------------------------------
// Memoria de instrucciones y contexto 

typedef struct {
    t_dictionary* diccionario_contextos_ejecucion;
    t_list* lista_cpus;
    t_kernel_scheduler* kernel_scheduler;
    int socket_servidor;
    pthread_mutex_t mutex_diccionario_contextos_ejecucion;
} t_memoria_instrucciones_contextos;

extern t_memoria_instrucciones_contextos* memoria_instrucciones_contextos;

//---------------------------------------------------------------------------------------------------------------------------
// Memoria de usuario/datos

typedef struct {
    t_list* lista_sticks;
    t_list* lista_cpus;

    t_list* lista_segmentos_libres;

    t_list* lista_pedidos_lectura_io;
    t_list* lista_pedidos_lectura_swap;
    t_list* lista_pedidos_lectura_compactacion;

    t_swap* swap;
    t_kernel_scheduler* kernel_scheduler;

    int id_lectura_global;
    int hilos_esperando_compactacion;

    t_tabla_segmentos* tabla_proceso_desuspendiendose;

    pthread_mutex_t mutex_desuspension;
    
    sem_t sem_esperar_compactacion;
    sem_t sem_esperar_segmento_compactacion;
    sem_t sem_pedidos_lectura_compactacion;

} t_memoria_usuario_datos;

extern t_memoria_usuario_datos* memoria_usuario_datos;


#endif /* HEADERS_ESTRUCTURAS_H_ */