#ifndef HEADERS_KERNEL_MEMORY_HANDLER_H
#define HEADERS_KERNEL_MEMORY_HANDLER_H

#include <headers/estructuras.h>
#include <utils/utils.h> // lo pogno de vuelta por las dudas
#include <headers/cpu_handler.h>
#include <headers/manejo_mutex.h>
#include <headers/pedidos_mem_alloc.h>



void* manejar_kernel_memory();

#endif /* HEADERS_KERNEL_MEMORY_HANDLER_H */