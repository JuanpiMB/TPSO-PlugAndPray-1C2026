#ifndef HEADERS_MEMORIA_INSTRUCCIONES_CONTEXTOS_H
#define HEADERS_MEMORIA_INSTRUCCIONES_CONTEXTOS_H

#include <headers/estructuras.h>
#include <headers/memoria_datos_usuario.h>
#include <headers/conexion.h>

// Funcion principal para manejar las peticiones de la CPU en la memoria de instrucciones y contextos
void memoria_instrucciones_contextos_peticiones_cpu(t_cpu* cpu);

// Funcion principal para manejar las peticiones del kernel scheduler en la memoria de instrucciones y contextos
void memoria_instrucciones_contextos_peticiones_kernel_scheduler(t_kernel_scheduler* kernel_scheduler);

// Funciones de inicialización y manejo de estructuras de memoria de instrucciones y contextos
void inicializar_memoria_instrucciones_contextos();

t_list* obtener_programa(char* path);

void inicializar_registros(t_contexto_proceso* contexto);

t_contexto_proceso* crear_contexto_proceso(int pid, char* path_programa);

t_tabla_segmentos* crear_tabla_segmentos();

void eliminar_proceso(char* pid_str);

void actualizar_contexto(Paquete* paquete, t_contexto_proceso* contexto);

// Funciones de manejo de instrucciones
bool validar_pc(t_contexto_proceso* contexto, int pc);

char* obtener_instruccion(t_contexto_proceso* contexto, int pc);

// Funciones de envio y recepcion de datos entre la memoria de instrucciones y contextos y las CPUs
void avisar_error_cpu(int socket_cpu, int pid);

void enviar_instruccion(int socket_cpu, char* instruccion);

void enviar_contexto(t_contexto_proceso* contexto, int socket, t_log* logger);

// Funciones de envio y recepcion de datos entre la memoria de instrucciones y contextos y el kernel scheduler
void avisar_error_scheduler(int pid);

#endif /* HEADERS_MEMORIA_INSTRUCCIONES_CONTEXTOS_H */