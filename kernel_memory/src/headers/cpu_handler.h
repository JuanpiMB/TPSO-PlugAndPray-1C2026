#ifndef HEADERS_CPU_HANDLER_H
#define HEADERS_CPU_HANDLER_H

#include <headers/estructuras.h>
#include <headers/kernel_scheduler_handler.h>
#include <headers/memoria.h>


void* manejar_cpu(t_cpu* cpu);

t_contexto_proceso* buscar_contexto_proceso(int pid);

void enviar_instruccion(int socket, char* instruccion);

void enviar_contexto(t_contexto_proceso* contexto, int socket, t_log* logger);

void recibir_contexto(Paquete* paquete, t_contexto_proceso* contexto);

void enviar_datos_segmento(int socket, t_segmento* segmento, t_log* logger);

void enviar_msticks_con_tamaño(int socket);

void enviar_tam_max_segmento(int socket);

#endif /* HEADERS_CPU_HANDLER_H */