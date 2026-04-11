#ifndef HEADERS_CONEXION_H
#define HEADERS_CONEXION_H

#include <headers/estructuras.h>
#include <headers/kernel_scheduler_handler.h>

t_kernel_scheduler* conectarse_a_kernel_scheduler();

void generar_hilo_kernel_scheduler(void* estructura_conexion);

#endif /* CONEXION_H */
