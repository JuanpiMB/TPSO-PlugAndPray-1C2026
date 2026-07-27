#ifndef HEADERS_CONEXION_H
#define HEADERS_CONEXION_H

#include <headers/estructuras.h>
#include <headers/memoria_instrucciones_contextos.h>
#include <headers/memoria_datos_usuario.h>

int iniciar_servidor_kernel_memory(char* puerto);
void crear_hilo_escucha(int server_socket);
void escuchar_conexiones(void *socket_servidor);
void manejar_cliente(void* argumentos_conexiones_clientes);
void* generar_estructura_para_conexion(Paquete* paquete, int socket);
void generar_hilo_para_conexion(void* estructura_conexion, TipoConexion tipo);

void iniciar_servidor_memoria_instrucciones_contextos();
void generar_estructuras_modulos_memoria_instrucciones_contextos(Paquete* paquete, int socket_cliente);
void generar_hilo_nueva_cpu_memoria_instrucciones_contextos(t_cpu* cpu);
void generar_hilo_nuevo_kernel_scheduler_memoria_instrucciones_contextos(t_kernel_scheduler* kernel_scheduler);

void iniciar_servidor_memoria_usuario();
void generar_estructuras_modulos_memoria_usuario(Paquete* paquete, int socket_cliente);
void generar_hilo_nueva_memory_stick_memoria_usuario(t_memory_stick* memory_stick);
void generar_hilo_nuevo_swap_memoria_usuario(t_swap* swap);

#endif /* CONEXION_H */
