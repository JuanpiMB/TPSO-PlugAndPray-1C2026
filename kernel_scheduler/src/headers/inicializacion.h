#ifndef HEADERS_INICIALIZACION_H
#define HEADERS_INICIALIZACION_H

#include <headers/estructuras.h>
#include <headers/configuracion.h>
#include <headers/conexion.h>
#include <headers/cpu_handler.h>
#include <headers/planificador_corto_plazo.h>
#include <headers/planificador_largo_plazo.h>
#include <utils/utils.h>


void validar_argumentos(int argc, char* argv[]);

void inicializar_kernel_scheduler(int argc, char* argv[]);

void inicializar_listas();

void inicializar_cola_multinivel();

void inicializar_semaforos();

extern int socket_io_sleep;
extern int socket_io_stdin;
extern int socket_io_stdout;
extern pthread_mutex_t mutex_io_sockets;

void inicializar_diccionario();

#endif // HEADERS_INICIALIZACION_H