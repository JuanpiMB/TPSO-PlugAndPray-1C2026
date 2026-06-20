#ifndef HEADERS_CPU_HANDLER_H
#define HEADERS_CPU_HANDLER_H

#include <headers/estructuras.h>
#include <headers/syshandler.h> 

void* manejar_cpu(t_cpu* cpu);
void crear_proceso(char* path_programa, int prioridad);

#endif /* HEADERS_CPU_HANDLER_H */