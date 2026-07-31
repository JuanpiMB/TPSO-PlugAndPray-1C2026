#ifndef HEADERS_KERNEL_MEMORY_HANDLER_H
#define HEADERS_KERNEL_MEMORY_HANDLER_H

#include <headers/estructuras.h>
#include <headers/conexion.h>
#include <headers/mmu.h>

void* manejar_kernel_memory(t_kernel_memory* kernel_memory);

void guardar_contexto(Paquete* paquete);

void enviar_respuesta_mstick_con_tamaño(int socket);

#endif /* HEADERS_KERNEL_MEMORY_HANDLER_H */