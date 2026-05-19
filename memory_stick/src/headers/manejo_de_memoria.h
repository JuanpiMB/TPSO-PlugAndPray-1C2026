#ifndef HEADERS_MANEJO_DE_MEMORIA_H
#define HEADERS_MANEJO_DE_MEMORIA_H

#include <headers/estructuras.h>

char* leer_memoria(int inicio, int bytes);

void* escribir_memoria(int inicio, void* datos, int bytes);

#endif // HEADERS_MANEJO_DE_MEMORIA_H