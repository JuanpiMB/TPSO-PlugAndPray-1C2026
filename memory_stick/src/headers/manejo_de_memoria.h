#ifndef HEADERS_MANEJO_DE_MEMORIA_H
#define HEADERS_MANEJO_DE_MEMORIA_H

#include <headers/estructuras.h>
#include <headers/conexion.h>

char* leer_memoria_fisica(int inicio, int bytes);

bool escribir_memoria_fisica(int inicio, void* datos, int tamano);

void manejo_comunicacion(int socket);

void enviar_datos_lectura(int socket, int codigo_operacion, char* datos_leidos, int tam, int resultado_operacion);

#endif // HEADERS_MANEJO_DE_MEMORIA_H