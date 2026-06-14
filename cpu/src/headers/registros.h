#ifndef REGISTROS_H_
#define REGISTROS_H_

#include "estructuras.h"
#include "conexion.h"

uint32_t leer_registro(t_registros* reg, char* nombre);

void escribir_registro(t_registros* reg, char* nombre, uint32_t valor);

#endif//REGISTROS_H_