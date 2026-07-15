#ifndef HEADERS_CPU_HANDLER_H
#define HEADERS_CPU_HANDLER_H

#include <headers/estructuras.h>

void* manejar_cpu(t_cpu* cpu);
void crear_proceso(char* path_programa, int prioridad_actual);

#endif /* HEADERS_CPU_HANDLER_H */