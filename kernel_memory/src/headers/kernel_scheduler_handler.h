#ifndef HEADERS_KERNEL_SCHEDULER_HANDLER_H
#define HEADERS_KERNEL_SCHEDULER_HANDLER_H

#include <headers/estructuras.h>
#include <headers/memoria.h>

void* manejar_kernel_scheduler(t_kernel_scheduler* kernel_scheduler);

t_list* obtener_programa(char* path);

void inicializar_registros(t_contexto_proceso* contexto);

t_contexto_proceso* crear_contexto_proceso(int pid, char* path_programa);

t_contexto_proceso* obtener_contexto_proceso(int pid);

void eliminar_proceso(int pid);

void avisar_fin_de_compactacion_a_scheduler();

void avisar_fin_escritura_io(int pid);

void enviar_confirmacion_proceso_creado(int socket_scheduler, int pid, bool exito);

#endif /* HEADERS_KERNEL_SCHEDULER_HANDLER_H */
