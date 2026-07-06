#ifndef SYSCALL_HANDLER_H_
#define SYSCALL_HANDLER_H_

#include "estructuras.h"

// Manejo de syscalls de IO
void manejar_syscall_sleep(t_cpu* cpu, int tiempo_ms);
void manejar_syscall_stdin(t_cpu* cpu, uint32_t dir_logica, uint32_t tamanio);
void manejar_syscall_stdout(t_cpu* cpu, uint32_t dir_logica, uint32_t tamanio);

// Manejo de mutex (a implementar luego)
void manejar_syscall_mutex_create(t_cpu* cpu, char* nombre);
void manejar_syscall_mutex_lock(t_cpu* cpu, char* nombre);
void manejar_syscall_mutex_unlock(t_cpu* cpu, char* nombre);

// Manejo de memoria (mocks)
void manejar_syscall_mem_alloc(t_cpu* cpu, int id_segmento, int tamanio);
void manejar_syscall_mem_free(t_cpu* cpu, int id_segmento);

// Finalización de proceso
void manejar_syscall_exit(t_cpu* cpu);

// Desbloqueo de proceso (llamado desde io_handler)
void desbloquear_proceso(int pid, int codigo_io);

#endif