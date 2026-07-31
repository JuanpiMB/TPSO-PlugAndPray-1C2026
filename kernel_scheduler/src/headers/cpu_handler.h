#ifndef HEADERS_CPU_HANDLER_H
#define HEADERS_CPU_HANDLER_H

#include <headers/estructuras.h>
#include <headers/planificador_corto_plazo.h>
#include <headers/manejo_mutex.h>
#include <headers/pedidos_stdin.h>
#include <headers/pedidos_mem_alloc.h>
#include <headers/kernel_memory_handler.h>


void* manejar_cpu(t_cpu* cpu);
void crear_proceso(char* path_programa, int prioridad);
void recibir_pcb(int pid, int motivo, t_cpu* cpu);
void cancelar_timer_quantum(t_cpu* cpu);
void enviar_eliminar_proceso(int pid);
t_pcb* buscar_y_remover_de_exec(int pid);
void liberar_cpu(t_cpu* cpu);
bool envio_paquete_io_sleep(int pid, int tiempo);
void envio_paquete_io_stdout(int pid, char* mensaje, int tamano);
void envio_pedido_lectura_KM(int pid, int dir_fisica, int tamano);
void envio_paquete_io_stdin(int pid, int tamano);
void enviar_mem_alloc_km(int pid, int id_segmento, int tamano);


#endif /* HEADERS_CPU_HANDLER_H */