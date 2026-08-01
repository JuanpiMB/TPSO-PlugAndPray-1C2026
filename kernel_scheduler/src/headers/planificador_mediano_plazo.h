#ifndef HEADERS_PLANIFICADOR_MEDIANO_PLAZO_H_
#define HEADERS_PLANIFICADOR_MEDIANO_PLAZO_H_

#include <stdint.h>
#include <stdbool.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>

#include <utils/utils.h>
#include "headers/estructuras.h"
#include "headers/inicializacion.h"
#include "headers/kernel_memory_handler.h"

void inicializar_planificador_mediano_plazo(void);

void* hilo_planificador_mediano_plazo(void* args);

void ingresar_proceso_a_block(t_pcb* pcb);

void finalizar_bloqueo_proceso(int pid);

void notificar_evento_memoria(void);
void confirmar_suspension_proceso(int pid);
void registrar_respuesta_desuspension(int pid, int resultado);

//static bool comparar_suspendidos(void* a, void* b);
//static void intentar_desuspender();
//static void revisar_tiempo_en_blocked();
//static long diferencia_milisegundos(struct timespec inicio, struct timespec final);

#endif //_HEADERS_PLANIFICADOR_MEDIANO_PLAZO_H_