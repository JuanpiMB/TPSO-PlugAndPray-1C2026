#ifndef HEADERS_CPU_HANDLER_H
#define HEADERS_CPU_HANDLER_H

#include <headers/estructuras.h>
#include "headers/planificador_corto_plazo.h"
#include "headers/manejo_mutex.h"

void* manejar_cpu(t_cpu* cpu);
void crear_proceso(char* path_programa, int prioridad);
void recibir_pcb(int pid, int motivo, t_cpu* cpu);
void cancelar_timer_quantum(t_cpu* cpu);
void enviar_eliminar_proceso(int pid);
t_pcb* buscar_y_remover_de_exec(int pid);
void liberar_cpu(t_cpu* cpu);

#endif /* HEADERS_CPU_HANDLER_H */