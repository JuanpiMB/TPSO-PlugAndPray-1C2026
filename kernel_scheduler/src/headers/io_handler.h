#ifndef HEADERS_IO_HANDLER_H
#define HEADERS_IO_HANDLER_H

#include <headers/estructuras.h>
#include <headers/recursos.h>
#include <headers/pedidos_stdin.h>
#include <headers/cpu_handler.h>

void* manejar_io(t_IO* io);

bool despertar_proceso(int pid);

extern int socket_io_sleep;
extern int socket_io_stdin;
extern int socket_io_stdout;
extern pthread_mutex_t mutex_io_sockets;

#endif /* HEADERS_IO_HANDLER_H */