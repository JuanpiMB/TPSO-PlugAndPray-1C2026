#ifndef HEADERS_CONEXION_H
#define HEADERS_CONEXION_H

#include <headers/estructuras.h>
#include <headers/kernel_memory_handler.h>

t_kernel_memory* conectarse_a_kernel_memory();

void generar_hilo_kernel_memory(void* estructura_conexion);

void enviar_datos_swap(int socket);

#endif /* CONEXION_H */
