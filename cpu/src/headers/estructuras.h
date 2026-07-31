#ifndef HEADERS_ESTRUCTURAS_H_
#define HEADERS_ESTRUCTURAS_H_

#include <utils/utils.h>



// Estructuras de datos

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
    t_log_level log_level;
    char* puerto_kernel_memory;
    char* ip_kernel_memory;
    char* puerto_kernel_scheduler;
    char* ip_kernel_scheduler;
    t_list* puerto_memory_sticks;
    t_list* ip_memory_sticks;
} t_configuracion;

typedef struct KernelMemory {
    int socket;
} t_kernel_memory;

typedef struct MemoryStick {
    int id;      // = posición en la que se conectó (0, 1, 2...), asignado localmente
    int socket;
    uint32_t tam;
} t_memory_stick;

typedef struct KernelScheduler {
    int socket;
} t_kernel_scheduler;

typedef struct {
    int pid;
    t_registros registros;
} t_pcb;

typedef enum {
    NOOP,
    SET,
    MOV_IN,
    MOV_OUT,
    SUM,
    SUB,
    JNZ,
    COPY_MEM,
    MUTEX_CREATE,
    MUTEX_LOCK,
    MUTEX_UNLOCK,
    MEM_ALLOC,
    MEM_FREE,
    SLEEP,
    STDOUT,
    STDIN,
    INIT_PROC,
    EXIT,
} t_codigo_instruccion;

typedef struct SEGMENTO {
    uint32_t id;
    int inicio;
    int tam;
} t_segmento;

// Variables globales
extern t_log* logger; // Logger del proceso storage.
extern t_configuracion* configuracion; // Configuracion del proceso storage.
extern t_log* logger_debug; // Logger para debug.
extern int identificador_modulo; // Identificador del módulo.
extern t_pcb* pcb_en_ejecucion; // PCB del proceso en ejecución.
extern char* instruccion_actual; // Instrucción actual en ejecución.
extern t_kernel_memory* kernel_memory;
extern t_kernel_scheduler* kernel_scheduler;
extern sem_t sem_instruccion_recibida; // Semáforo para indicar que se ha recibido una instrucción.
extern sem_t sem_pcb_disponible; // Semáforo para indicar que el PCB está disponible.
extern sem_t sem_contexto_listo; //Semaforo para indicar que el contexto de la instruccion ya esta listo.
extern int motivo_desalojo; //indica el motivo del desalojo de la cpu
extern bool desalojar_cpu;    // el ciclo debe cortar y devolver el proceso
extern bool flag_interrupt;   // interrupción recibida del scheduler
extern bool pc_modificado;    // la instrucción actual modificó el PC
extern bool resultado_escritura_memoria;  //para guardar el estado de la escritura
extern sem_t escritura_devuelta;  // para señalizar que la escritura devolvio un resultado
extern bool resultado_lectura_memoria;  //para guardar el estado de la lectura
extern sem_t lectura_devuelta;  // para señalizar que la lectura devolvio un resultado
extern uint8_t* destino_lectura_compartido;  //donde se guardan las lecturas de memoria en el memory stick handler
extern sem_t traduccion_devuelta;
extern bool resultado_traduccion_memoria;
extern uint32_t dirfisica_resultado_compartido;  //donde se guardan la direccion fisica de memoria
extern int tam_max_segmento; //tamaño maximo del segmento. lo envia el kernel memory cuando el cpu se conecte a este
extern sem_t sem_tam_max_segmento_listo;
extern sem_t sem_cpu_libre;//indica que el cpu esta libre


#endif /* HEADERS_ESTRUCTURAS_H_ */