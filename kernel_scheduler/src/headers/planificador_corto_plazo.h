#ifndef HEADERS_PLANIFICADOR_CORTO_PLAZO_H_
#define HEADERS_PLANIFICADOR_CORTO_PLAZO_H_

#include <utils/utils.h>
#include "estructuras.h"
#include "inicializacion.h"

void* hilo_planificador_corto_plazo(void* args);
int identificar_algoritmo_planificacion(char* algoritmo_planificacion);
pthread_t iniciar_hilo_planificador_corto_plazo();
t_cpu* obtener_cpu_por_id(int id);
bool enviar_interrupcion(int identificador_cpu, int motivo);
t_cpu* obtener_cpu_libre();
t_cpu* buscar_cpu_menor_prioridad();

void iniciar_timer_sleep(int pid, int tiempo_ms);
void cancelar_timer_sleep(int pid);
void encolar_en_ready(t_pcb* pcb);
t_pcb* buscar_pcb_activo(int pid);
void reubicar_por_prioridad(t_pcb* pcb, int nueva_prioridad_efectiva);
void evaluar_desalojo_prioridad_ready(t_pcb* pcb);
void evaluar_desalojo_por_baja_prioridad_exec(t_pcb* pcb_bajado);

#endif /* HEADERS_PLANIFICADOR_CORTO_PLAZO_H_ */