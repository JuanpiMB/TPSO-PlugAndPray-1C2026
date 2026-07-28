#ifndef HEADERS_KERNEL_MEMORY_SCHEDULER_H
#define HEADERS_KERNEL_MEMORY_SCHEDULER_H

#include <headers/estructuras.h>
#include <readline/readline.h>
#include <headers/stdin.h>
#include <headers/sleep.h>
#include <headers/stdout.h>

void* manejar_kernel_scheduler(t_kernel_scheduler* kernel_scheduler);

extern int socket_io_sleep;
extern int socket_io_stdin;
extern int socket_io_stdout;
extern pthread_mutex_t mutex_io_sockets;

#endif /* HEADERS_KERNEL_MEMORY_SCHEDULER_H */