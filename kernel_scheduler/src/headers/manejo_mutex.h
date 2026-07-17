#ifndef HEADERS_MANEJO_MUTEX_H_
#define HEADERS_MANEJO_MUTEX_H_

#include <stdbool.h>
#include <utils/utils.h>
#include "estructuras.h"
#include "inicializacion.h"

typedef enum {
    MUTEX_TOMADO,       // estaba libre, el pcb lo tomó
    MUTEX_ENCOLADO,     // estaba ocupado, el pcb quedó esperando
    MUTEX_INEXISTENTE   // no existe un mutex con ese nombre
} t_resultado_lock;

//static t_mutex* buscar_mutex(char* nombre);
void mutex_crear(char* nombre, int pid_creador);
t_resultado_lock mutex_tomar(char* nombre, t_pcb* pcb);
//t_pcb* mutex_liberar(char* nombre, t_pcb* pcb_liberador, bool* ok); // devuelve el siguiente PCB despertado, o NULL
void mutex_liberar_todos(int pid);
void liberar_mutex(t_mutex* mutex, t_pcb* proceso);


#endif /* HEADERS_MANEJO_MUTEX_H_ */