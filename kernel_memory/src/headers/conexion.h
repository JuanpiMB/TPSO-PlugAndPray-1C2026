#ifndef HEADERS_CONEXION_H
#define HEADERS_CONEXION_H

#include <headers/estructuras.h>
#include <headers/manejo_de_modulos.h>

void iniciar_servidor_kernel_memory(char* puerto);
void crear_hilo_escucha(int server_socket);
void escuchar_conexiones(void *socket_servidor);
void manejar_cliente(void* argumentos_conexiones_clientes);
void* generar_estructura_para_conexion(Paquete* paquete, int socket);
void generar_hilo_para_conexion(void* estructura_conexion, TipoConexion tipo);
void generar_estructuras_modulos(Paquete* paquete, int socket_cliente);

void generar_hilo_nueva_cpu(t_cpu* cpu);
void generar_hilo_nuevo_kernel_scheduler(t_kernel_scheduler* kernel_scheduler);
void generar_hilo_nuevo_memory_stick(t_memory_stick* memory_stick);
void generar_hilo_nuevo_swap(t_swap* swap);

void desconectar_cpu(t_cpu* cpu);
void desconectar_kernel_scheduler(t_kernel_scheduler* kernel_scheduler);
void abortar_proceso_memoria(int pid, char* pid_str, int socket_cpu);

#endif /* CONEXION_H */
