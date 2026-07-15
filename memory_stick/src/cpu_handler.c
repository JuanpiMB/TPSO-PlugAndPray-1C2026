#include <headers/cpu_handler.h>

void* manejar_cpu(t_cpu* cpu) {
    manejo_comunicacion(cpu->socket);
    return NULL;
}