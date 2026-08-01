#ifndef HEADERS_MEMORIA_INSTRUCCIONES_CONTEXTOS_H
#define HEADERS_MEMORIA_INSTRUCCIONES_CONTEXTOS_H

#include <headers/estructuras.h>
#include <headers/memoria_datos_usuario.h>
#include <headers/conexion.h>

// Funciones de inicialización y manejo de estructuras de memoria de instrucciones y contextos
void inicializar_memoria_instrucciones_contextos();

t_list* obtener_programa(char* path);

void inicializar_registros(t_contexto_proceso* contexto);

t_contexto_proceso* crear_contexto_proceso(int pid, char* path_programa);

t_tabla_segmentos* crear_tabla_segmentos();

void eliminar_proceso(char* pid_str);

void actualizar_contexto(Paquete* paquete, t_contexto_proceso* contexto);

void loggear_estado_contextos();

// Funciones de manejo de instrucciones
bool validar_pc(t_contexto_proceso* contexto, int pc);

char* obtener_instruccion(t_contexto_proceso* contexto, int pc);

// Funciones de envio y recepcion de datos entre la memoria de instrucciones y contextos y las CPUs
void avisar_error_cpu(int socket_cpu, int pid);

void enviar_instruccion(int socket_cpu, char* instruccion);

void enviar_contexto(t_contexto_proceso* contexto, int socket, t_log* logger);

// Funciones de envio y recepcion de datos entre la memoria de instrucciones y contextos y el kernel scheduler
void avisar_error_scheduler(int pid);

void enviar_confirmacion_proceso_creado(int socket_scheduler, int pid, bool exito);

#endif /* HEADERS_MEMORIA_INSTRUCCIONES_CONTEXTOS_H */