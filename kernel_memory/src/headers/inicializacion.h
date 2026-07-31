#ifndef HEADERS_INICIALIZACION_H
#define HEADERS_INICIALIZACION_H

#include <headers/estructuras.h>
#include <headers/configuracion.h>
#include <headers/conexion.h>
#include <headers/memoria_instrucciones_contextos.h>
#include <headers/memoria_datos_usuario.h>


void validar_argumentos(int argc, char* argv[]);

void inicializar_kernel_memory(int argc, char* argv[]);

void inicializar_listas();

void inicializar_semaforos();

//void pruebas();

#endif // HEADERS_INICIALIZACION_H