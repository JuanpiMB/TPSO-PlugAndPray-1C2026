#ifndef HEADERS_MEMORY_STICK_HANDLER_H
#define HEADERS_MEMORY_STICK_HANDLER_H

#include <headers/estructuras.h>
#include <headers/memoria.h>

void* manejar_memory_stick(t_memory_stick* memory_stick);
void enviar_tam_a_scheduler(int tam);
void protocolo_desconexion_memory_stick(t_memory_stick* memory_stick);

#endif /* HEADERS_MEMORY_STICK_HANDLER_H */