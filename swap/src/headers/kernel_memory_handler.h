#ifndef HEADERS_KERNEL_MEMORY_HANDLER_H
#define HEADERS_KERNEL_MEMORY_HANDLER_H

#include <headers/estructuras.h>
#include <headers/swap.h>
#include <headers/conexion.h>

void* manejar_kernel_memory(t_kernel_memory* kernel_memory);
void enviar_bloque_a_memory(char* buffer_datos, int socket_memory, int num_bloque);
void enviar_escritura_exitosa(int socket_memory);

#endif /* HEADERS_KERNEL_MEMORY_HANDLER_H */