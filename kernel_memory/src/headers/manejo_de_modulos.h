#ifndef HEADERS_MANEJO_DE_MODULOS_H
#define HEADERS_MANEJO_DE_MODULOS_H

#include <headers/estructuras.h>
#include <headers/memoria_datos_usuario.h>
#include <headers/memoria_instrucciones_contextos.h>

void manejar_peticiones_cpu(t_cpu* cpu);

void manejar_peticiones_kernel_scheduler(t_kernel_scheduler* kernel_scheduler);

void* manejar_peticiones_memory_stick(t_memory_stick* memory_stick);

void* manejar_peticiones_swap(t_swap* swap);

#endif /* HEADERS_MANEJO_DE_MODULOS_H */