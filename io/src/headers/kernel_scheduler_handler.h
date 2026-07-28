#ifndef HEADERS_KERNEL_MEMORY_SCHEDULER_H
#define HEADERS_KERNEL_MEMORY_SCHEDULER_H

#include <headers/estructuras.h>
#include<readline/readline.h>

void* manejar_kernel_scheduler(t_kernel_scheduler* kernel_scheduler);

char* recibir_input_teclado(int tam_bytes);

void enviar_input_teclado(int socket, int pid, char* input_teclado);

void enviar_fin_sleep(int socket);

void enviar_fin_stdout(int socket, int pid);

extern int socket_io_sleep;
extern int socket_io_stdin;
extern int socket_io_stdout;
extern pthread_mutex_t mutex_io_sockets;

#endif /* HEADERS_KERNEL_MEMORY_SCHEDULER_H */