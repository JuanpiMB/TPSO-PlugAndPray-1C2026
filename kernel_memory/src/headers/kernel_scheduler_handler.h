#ifndef HEADERS_KERNEL_SCHEDULER_HANDLER_H
#define HEADERS_KERNEL_SCHEDULER_HANDLER_H

#include <headers/estructuras.h>

void* manejar_kernel_scheduler(t_kernel_scheduler* kernel_scheduler);

t_list* obtener_programa(char* path);

void inicializar_registros(t_contexto_proceso* contexto);

int asignar_espacio_proceso(uint32_t pid, uint32_t tamanio_requerido);

t_contexto_proceso* crear_contexto_proceso(int pid, char* path_programa);

#endif /* HEADERS_KERNEL_SCHEDULER_HANDLER_H */
