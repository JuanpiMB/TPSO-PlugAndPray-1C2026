#ifndef HEADERS_KERNEL_MEMORY_HANDLER_H
#define HEADERS_KERNEL_MEMORY_HANDLER_H

#include <headers/estructuras.h>
#include <utils/utils.h> // lo pogno de vuelta por las dudas
#include <headers/cpu_handler.h>
#include <headers/manejo_mutex.h>
#include <headers/pedidos_mem_alloc.h>
#include "headers/planificador_corto_plazo.h"
#include "headers/planificador_largo_plazo.h"



void* manejar_kernel_memory();
void avisar_a_kernel_memory_de_compactacion();
void avisar_a_memoria_poner_en_swap(t_pcb* pcb);

#endif /* HEADERS_KERNEL_MEMORY_HANDLER_H */