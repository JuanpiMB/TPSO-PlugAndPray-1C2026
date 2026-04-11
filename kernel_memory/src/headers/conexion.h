#ifndef HEADERS_CONEXION_H
#define HEADERS_CONEXION_H

#include <headers/estructuras.h>
#include <headers/cpu_handler.h>
#include <headers/kernel_scheduler_handler.h>
#include <headers/memory_stick_handler.h>
#include <headers/swap_handler.h>

void iniciar_servidor_kernel_memory();
void crear_hilo_escucha();
void escuchar_conexiones();
void manejar_cliente(int* pclient_socket);
void* generar_estructura_para_conexion(Paquete* paquete, int socket);
void generar_hilo_para_conexion(void* estructura_conexion, TipoConexion tipo);

#endif /* CONEXION_H */
