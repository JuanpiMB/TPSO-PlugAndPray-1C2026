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
    char* puerto_escucha;
    char* ip_kernel_memory;
    char* puerto_kernel_memory;
    char* planification_algorithm;
    int rr_quantum;
    bool queue_preemption;
    t_list* queues_algorithms;
    t_log_level log_level;
} t_configuracion;

typedef struct IO {
    int socket;
    char* tipo;
} t_IO;

typedef struct Cpu {
    int socket;
    int identificador;
} t_Cpu;

typedef struct KernelMemory{
    int socket;
} t_kernel_memory;

// Variables globales
extern t_log* logger; // Logger del proceso storage.
extern t_configuracion* configuracion; // Configuracion del proceso storage.
extern t_log* logger_debug; // Logger para debug.}









#endif /* HEADERS_ESTRUCTURAS_H_ */