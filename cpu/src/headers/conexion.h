#ifndef HEADERS_CONEXION_H
#define HEADERS_CONEXION_H

#include <headers/estructuras.h>
#include <headers/kernel_memory_handler.h>
#include <headers/memory_stick_handler.h>
#include <headers/kernel_scheduler_handler.h>

t_kernel_memory* conectarse_a_kernel_memory();
t_memory_stick* conectarse_a_memory_stick();
t_kernel_scheduler* conectarse_a_kernel_scheduler();
void generar_hilo_kernel_scheduler(void* estructura_conexion);
void generar_hilo_kernel_memory(void* estructura_conexion);
void generar_hilo_memory_stick(void* estructura_conexion);
void enviar_pcb(int pid, int motivo);

extern int32_t tam_max_segmento;

#endif /* CONEXION_H */
