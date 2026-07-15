#ifndef REGISTROS_H_
#define REGISTROS_H_

#include "estructuras.h"
#include "conexion.h"

uint32_t leer_registro(t_registros* reg, char* nombre);

void escribir_registro(t_registros* reg, char* nombre, uint32_t valor);

uint32_t tamano_registro(char* nombre);

//para pruebas unitarias
void log_registros(t_registros* reg);

#endif//REGISTROS_H_