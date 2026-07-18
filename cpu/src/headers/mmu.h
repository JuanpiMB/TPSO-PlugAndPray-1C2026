#ifndef HEADERS_MMU_H
#define HEADERS_MMU_H

#include "estructuras.h"
#include "configuracion.h"
#include "conexion.h"
#include "memory_stick_handler.h"

extern t_list* tabla_segmentos_local;        // la poblará guardar_contexto; HOY la puebla el test

void inicializar_memory_sticks();
void conectar_siguiente_memory_stick(int tam);
t_memory_stick* obtener_memory_stick(int indice);

bool leer_memoria_logica(uint32_t dir_logica, uint32_t tamano, void* buffer_destino);
bool escribir_memoria_logica(uint32_t dir_logica, void* datos, uint32_t tamano);

void traducir_direccion(uint32_t dir_logica, uint32_t* num_segmento, uint32_t* desplazamiento_segmento);
bool descomposicion_dir_fisica(uint32_t dir_fisica, uint32_t* num_stick, uint32_t* desplazamiento);
void enviar_datos_a_memory_stick(uint32_t num_stick, uint8_t *datos_a_escribir, uint32_t dir_fisica, uint32_t tam_a_escribir);
void pedir_lectura(uint32_t num_stick, uint32_t stick_offset, uint32_t cant_lectura);
bool pedir_traduccion(int pid, uint32_t num_segmento, uint32_t desplazamiento, uint32_t tamano, uint32_t* dir_fisica_resultado);


#endif