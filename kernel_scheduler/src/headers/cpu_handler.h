#ifndef HEADERS_CPU_HANDLER_H
#define HEADERS_CPU_HANDLER_H

#include <headers/estructuras.h>
#include <headers/planificador_corto_plazo.h>
#include <headers/manejo_mutex.h>
#include <headers/pedidos_stdin.h>

void* manejar_cpu(t_cpu* cpu);
void crear_proceso(char* path_programa, int prioridad);
void recibir_pcb(int pid, int motivo, t_cpu* cpu);
void cancelar_timer_quantum(t_cpu* cpu);
void enviar_eliminar_proceso(int pid);
t_pcb* buscar_y_remover_de_exec(int pid);
void liberar_cpu(t_cpu* cpu);
void envio_paquete_io_sleep(int codigo_operacion, int pid, int tiempo);
void envio_paquete_io_stdout(int codigo_operacion, int pid, char* mensaje);
void envio_paquete_KM(int pid, int dirFisica, int tamano);
void envio_paquete_io_stdin(int codigo_operacion, int pid, int tamano);
void envio_paquete_escritura_KM(int pid, int dirFisica, int tam, char* texto);

#endif /* HEADERS_CPU_HANDLER_H */