#ifndef HEADERS_PLANIFICADOR_LARGO_PLAZO_H_
#define HEADERS_PLANIFICADOR_LARGO_PLAZO_H_

#include <utils/utils.h>
#include "estructuras.h"
#include "inicializacion.h"

void* hilo_planificador_largo_plazo (void* args);
bool enviar_pcb_a_memoria(t_pcb* pcb, int socket_fd, t_log* logger);
void avisar_a_memoria_sacar_de_swap(t_pcb* pcb);
pthread_t iniciar_hilo_planificador_largo_plazo();
bool finalizar_todos_los_procesos(int motivo, int cant_a_desalojar);

#endif // HEADERS_PLANIFICADOR_LARGO_PLAZO_H_