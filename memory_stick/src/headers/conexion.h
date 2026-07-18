#ifndef HEADERS_CONEXION_H
#define HEADERS_CONEXION_H

#include <headers/estructuras.h>
#include <headers/cpu_handler.h>
#include <headers/kernel_memory_handler.h>

void iniciar_servidor_memory_stick();
t_kernel_memory* conectarse_a_kernel_memory();
void crear_hilo_escucha();
void escuchar_conexiones();
void manejar_cliente(int* pclient_socket);
void* generar_estructura_para_conexion(Paquete* paquete, int socket);
void generar_hilo_para_conexion(void* estructura_conexion, TipoConexion tipo);
void generar_hilo_kernel_memory(void* estructura_conexion);
void responder_escritura(int socket, int resultado);

#endif /* CONEXION_H */
