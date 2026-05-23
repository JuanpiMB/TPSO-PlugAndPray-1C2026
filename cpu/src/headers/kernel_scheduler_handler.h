#ifndef HEADERS_KERNEL_SCHEDULER_HANDLER_H
#define HEADERS_KERNEL_SCHEDULER_HANDLER_H

#include <headers/estructuras.h>

void* manejar_kernel_scheduler(t_kernel_scheduler* kernel_scheduler);

void pedir_contexto_pcb(int pid, int socket_fd, t_log* logger);

#endif /* HEADERS_KERNEL_SCHEDULER_HANDLER_H */