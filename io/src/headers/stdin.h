#ifndef HEADERS_STDIN_H
#define HEADERS_STDIN_H

#include <headers/estructuras.h>
#include <readline/readline.h>

char* recibir_input_teclado(int tam_bytes);

void enviar_input_teclado(int socket, int pid, char* input_teclado, int tam_bytes);

#endif /* HEADERS_STDIN_H */