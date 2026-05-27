#ifndef HEADERS_CONEXION_H
#define HEADERS_CONEXION_H

#include <headers/estructuras.h>
#include <headers/cpu_handler.h>
#include <headers/io_handler.h>
#include <headers/kernel_memory_handler.h>
#include <utils/utils.h> // lo pongo de vuelta por las dudas

void iniciar_servidor_kernel_scheduler();
void conectarse_a_kernel_memory();
void crear_hilo_escucha();
void escuchar_conexiones();
void manejar_cliente(int* pclient_socket);
void* generar_estructura_para_conexion(Paquete* paquete, int socket);
void generar_hilo_para_conexion(void* estructura_conexion, TipoConexion tipo);
void generar_hilo_kernel_memory();
void enviar_pcb(t_pcb* pcb, int socket_fd, t_log* logger);

#endif /* CONEXION_H */
