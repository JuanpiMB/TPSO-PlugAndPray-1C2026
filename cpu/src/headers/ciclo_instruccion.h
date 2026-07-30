#ifndef CICLO_INSTRUCCION_H_
#define CICLO_INSTRUCCION_H_

#include "estructuras.h"
#include "conexion.h"
#include "mmu.h"
#include "registros.h"


/**
 * @brief Ejecuta el ciclo de instrucciones del CPU
 * 
 * Esta función implementa el ciclo principal de ejecución de instrucciones del CPU,
 * que consiste en repetir el ciclo fetch-decode-execute hasta que se reciba una
 * interrupción o se deba desalojar el CPU.
 *
 * @param socket_memoria Socket conectado al módulo de memoria
 * @param logger Logger para registrar mensajes
 * @param pcb PCB del proceso en ejecución
 * @param socket_kernel_dispatch Socket conectado al módulo de dispatch del kernel
 * @return T_PCB* PCB actualizado después de la ejecución
 */
t_pcb* ciclo_de_instrucciones();

/**
 * @brief Obtiene la siguiente instrucción a ejecutar
 * 
 * Esta función implementa la etapa de fetch del ciclo de instrucción,
 * solicitando y recibiendo la próxima instrucción a ejecutar desde la memoria.
 *
 * @param socket_memoria Socket conectado al módulo de memoria
 * @param logger Logger para registrar mensajes
 * @param pcb PCB del proceso en ejecución
 * @return
 */
void fetch(t_pcb* pcb);

/**
 * @brief Decodifica una instrucción
 * 
 * Esta función implementa la etapa de decode del ciclo de instrucción,
 * interpretando la instrucción recibida y convirtiéndola en una estructura
 * que puede ser ejecutada.
 *
 * @param instruccion Instrucción a decodificar
 * @param socket_memoria Socket conectado al módulo de memoria
 * @param logger Logger para registrar mensajes
 * @return t_list* Lista con la instrucción decodificada y sus parámetros
 */
t_list* decode(char* instruccion);

/**
 * @brief Ejecuta una instrucción decodificada
 * 
 * Esta función implementa la etapa de execute del ciclo de instrucción,
 * realizando la operación correspondiente según el tipo de instrucción.
 * Actualiza el PCB según corresponda.
 *
 * @param instruccion_decodificada Lista con la instrucción y sus parámetros
 * @param socket_memoria Socket conectado al módulo de memoria
 * @param logger Logger para registrar mensajes
 * @param pcb PCB del proceso en ejecución que será actualizado
 * @param socket_kernel_dispatch Socket conectado al módulo de dispatch del kernel
 */
void execute(t_list* instruccion_decodificada, t_pcb* pcb);

void trim_instruccion(char** instruccion);

void pedir_instruccion();

void actualizar_contexto();

void enviar_syscall(int codigo_syscall, t_list* instruccion_decodificada);

void enviar_syscall_stdout(int pid, int dir_fisica, int tamano);

void enviar_syscall_stdin(int pid, int dir_fisica, int tamano);

#endif // CICLO_INSTRUCCION_H_