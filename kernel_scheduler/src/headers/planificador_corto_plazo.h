#ifndef HEADERS_PLANIFICADOR_CORTO_PLAZO_H_
#define HEADERS_PLANIFICADOR_CORTO_PLAZO_H_

#include <utils/utils.h>
#include "estructuras.h"
#include "inicializacion.h"

void* hilo_planificador_corto_plazo(void* args);
int identificar_algoritmo_planificacion(char* algoritmo_planificacion);
pthread_t iniciar_hilo_planificador_corto_plazo();
t_cpu* obtener_cpu_por_id(int id);
void enviar_interrupcion(int identificador_cpu, int motivo);
t_cpu* obtener_cpu_libre();

void iniciar_timer_sleep(int pid, int tiempo_ms);
void cancelar_timer_sleep(int pid);
void encolar_en_ready(t_pcb* pcb);
t_pcb* buscar_pcb_activo(int pid);
void reubicar_por_prioridad(t_pcb* pcb, int nueva_prioridad_efectiva);
void evaluar_desalojo_prioridad(t_pcb* pcb);

// ======== IMPLEMENTO TIMER

typedef struct {
    t_cpu* cpu;                // CPU a la que se le asignó el proceso
    int quantum_ms;            // quantum en milisegundos
    pthread_t timer_thread;    // hilo del temporizador
    bool activo;               // si el timer sigue vigente
} t_quantum_timer;

#endif /* HEADERS_PLANIFICADOR_CORTO_PLAZO_H_ */