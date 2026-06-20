#ifndef HEADERS_KERNEL_MEMORY_SCHEDULER_H
#define HEADERS_KERNEL_MEMORY_SCHEDULER_H

#include <headers/estructuras.h>
#include<readline/readline.h>

void* manejar_kernel_scheduler(t_kernel_scheduler* kernel_scheduler);

char* recibir_input_teclado(int tam_bytes);

void enviar_input_teclado(int socket, int pid, char* input_teclado);
void enviar_fin_sleep(int socket, int pid);
void enviar_fin_stdout(int socket, int pid);

#endif /* HEADERS_KERNEL_MEMORY_SCHEDULER_H */