#ifndef _HEADERS_SWAP_H_
#define _HEADERS_SWAP_H_

#include <headers/estructuras.h>

void crear_archivo_swap();
bool escribir_archivo_swap(int num_bloque, char* datos);
void leer_archivo_swap(int num_bloque, char* buffer);

#endif //_HEADERS_SWAP_H_