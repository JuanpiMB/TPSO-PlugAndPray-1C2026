#ifndef HEADERS_INICIALIZACION_H
#define HEADERS_INICIALIZACION_H

#include <headers/estructuras.h>
#include <headers/configuracion.h>
#include <headers/conexion.h>

void validar_argumentos(int argc, char* argv[]);

void inicializar_io(int argc, char* argv[]);

static TipoIO parsear_tipo_io(char* tipo_str);

//bool enviar_tipo_io_kernel_scheduler(int socket, char* tipo);

#endif // HEADERS_INICIALIZACION_H