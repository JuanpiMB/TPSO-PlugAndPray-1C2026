#ifndef HEADERS_KERNEL_MEMORY_HANDLER_H
#define HEADERS_KERNEL_MEMORY_HANDLER_H

#include <headers/estructuras.h>
#include <headers/inicializacion.h>
#include <headers/manejo_de_memoria.h>

void* manejar_kernel_memory(t_kernel_memory* kernel_memory);

void enviar_tam(int tam, t_kernel_memory* kernel_memory);

#endif /* HEADERS_KERNEL_MEMORY_HANDLER_H */