#ifndef HEADERS_INICIALIZACION_H
#define HEADERS_INICIALIZACION_H

#include <headers/estructuras.h>
#include <headers/configuracion.h>
#include <headers/conexion.h>
#include <headers/mmu.h>


void validar_argumentos(int argc, char* argv[]);

void inicializar_cpu(int argc, char* argv[]);

void inicializar_semaforos();

#endif // HEADERS_INICIALIZACION_H