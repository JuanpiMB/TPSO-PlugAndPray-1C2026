#ifndef HEADERS_CONEXION_H
#define HEADERS_CONEXION_H

#include <headers/estructuras.h>
#include <headers/cpu_handler.h>
#include <headers/kernel_scheduler_handler.h>
#include <headers/memory_stick_handler.h>
#include <headers/swap_handler.h>

void iniciar_servidor_kernel_memory(char* puerto);
void crear_hilo_escucha(int server_socket);
void escuchar_conexiones(void *socket_servidor);
void manejar_cliente(void* argumentos_conexiones_clientes);
void* generar_estructura_para_conexion(Paquete* paquete, int socket);
void generar_hilo_para_conexion(void* estructura_conexion, TipoConexion tipo);

#endif /* CONEXION_H */
