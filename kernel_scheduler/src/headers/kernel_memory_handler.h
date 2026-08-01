#ifndef HEADERS_KERNEL_MEMORY_HANDLER_H
#define HEADERS_KERNEL_MEMORY_HANDLER_H

#include <headers/estructuras.h>
#include <utils/utils.h> // lo pogno de vuelta por las dudas
#include <headers/cpu_handler.h>
#include <headers/manejo_mutex.h>
#include <headers/pedidos_mem_alloc.h>
#include "headers/planificador_corto_plazo.h"

typedef struct {
    int pid;
    int tam;
    int num_segmento;
}t_segmento_devuelto_compactacion;



void* manejar_kernel_memory();
void avisar_a_kernel_memory_de_compactacion();

#endif /* HEADERS_KERNEL_MEMORY_HANDLER_H */