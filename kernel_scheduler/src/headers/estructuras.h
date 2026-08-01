#ifndef HEADERS_ESTRUCTURAS_H_
#define HEADERS_ESTRUCTURAS_H_

#include <utils/utils.h>
#include <commons/collections/dictionary.h>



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
    char* puerto_escucha;
    char* ip_kernel_memory;
    char* puerto_kernel_memory;
    char* planification_algorithm;
    int rr_quantum;
    bool queue_preemption;
    t_list* queues_algorithms;
    t_log_level log_level;
    int suspension_timeout;
} t_configuracion;

typedef struct IO {
    int socket;
    TipoIO tipo;
} t_IO;

typedef struct Cpu {
    int socket;
    int identificador;
    bool ocupado;
    int pid_actual;
    pthread_mutex_t mutex_envio;//para que se envie solo un paquete a la vez
} t_cpu;

typedef struct KernelMemory{
    int socket;
} t_kernel_memory;

typedef struct {
    t_list* lista_ready;
    t_list* lista_exec;
    t_list* lista_exit;
    t_list* lista_block;
    t_list* lista_new;
    t_list* lista_suspended_ready;
    t_list* lista_suspended_block;
} t_estados;

typedef enum{
    FIFO,
    ROUND_ROBIN,
    MULTINIVEL,
} t_algoritmo_planificacion;

typedef struct {
    int pid;
    uint64_t generacion;
    int timeout_ms;
} t_timer_suspension;

typedef struct {
    int pid;
    int prioridad;
    int prioridad_efectiva;  //la que se usa para decidir la cola; se puede heredar temporalmente
    char* path_programa;
    sem_t contexto_creado; //avisa que el memory creo el contexto
    bool confirmacion_contexto_creado; //el resultado de la creacion (exitosa o no)
    struct timespec entra_a_block; // en el instante que entra a block
    struct timespec inicio_susp; 
    uint64_t generacion_block;
} t_pcb;

typedef struct{
    t_queue* cola;
    char algoritmos[5];
    uint32_t quantum; //colas (algoritmos())
} t_cola_prioridades;

typedef struct {
    char* nombre;
    int pid_creador;          // solo informativo/logging, ya no restringe acceso
    int pid_propietario;      // -1 = libre
    t_queue* cola_bloqueados;  // t_pcb* en orden FIFO de solicitud
} t_mutex;

//extern t_cola_prioridades** colas_multinivel;
extern int cantidad_prioridades;

// Variables globales
extern t_log* logger; // Logger del proceso storage.
extern t_configuracion* configuracion; // Configuracion del proceso storage.
extern t_log* logger_debug; // Logger para debug.}
extern t_dictionary* diccionario_pcb;
extern t_estados* estados;
extern t_list* lista_cpus; // Lista de CPUs conectadas al kernel.
extern t_kernel_memory* kernel_memory; // Estructura para la conexión con Kernel Memory.
extern int proximo_pid; // Variable para asignar el próximo PID disponible.
extern t_IO* io_sleep;
extern t_IO* io_stdin;
extern t_IO* io_stdout;
extern bool compactando;
extern int cpus_pendientes_compactacion;

//semaforos
extern sem_t sem_planificador_listo; //semaforo para indicar que el planificador corto plazo leyo el algoritmo de planificacion y esta listo
extern sem_t sem_cpus_libres; // Semáforo para indicar la cantidad de CPUs libres
extern sem_t sem_ready; // Semáforo para indicar la cantidad de procesos en READY
extern sem_t sem_new; // Semáforo para indicar la cantidad de procesos en NEW
extern pthread_mutex_t mutex_ready; // Mutex para proteger el acceso a la lista de READY
extern pthread_mutex_t mutex_exec; // Mutex para proteger el acceso a la lista de EXEC
extern pthread_mutex_t mutex_cpus; // Mutex para proteger el acceso a la lista de CPUs
extern pthread_mutex_t mutex_new; // Mutex para proteger el acceso a la lista de NEW
extern pthread_mutex_t mutex_block; // Mutex para proteger el acceso a la lista de BLOCK
extern pthread_mutex_t mutex_suspended_ready; // Mutex para proteger el acceso a la lista de SUSPENDED
extern pthread_mutex_t mutex_suspended_block; // Mutex para proteger el acceso a la lista de SUSPENDED_BLOCK
extern pthread_mutex_t mutex_pid; //mutex para indicar que se va a escribir el pid
extern pthread_mutex_t mutex_ios; // Mutex para proteger el acceso a las IOs
extern pthread_mutex_t mutex_compactando;//mutex para proteger el bool de compactacion
extern pthread_mutex_t mutex_compactacion_pendiente;//mutex para proteger la cantidad de cpus pendientes de compactacion

#endif /* HEADERS_ESTRUCTURAS_H_ */
