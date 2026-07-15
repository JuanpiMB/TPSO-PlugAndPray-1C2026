#ifndef HEADERS_MMU_H
#define HEADERS_MMU_H

#include <headers/estructuras.h>
#include <headers/configuracion.h>
#include <headers/conexion.h>

extern t_list* tabla_segmentos_local;        // la poblará guardar_contexto; HOY la puebla el test

bool leer_memoria(uint32_t dir_logica, uint32_t tamano, void* buffer_destino);
bool escribir_memoria(uint32_t dir_logica, void* datos, uint32_t tamano);

void traducir_direccion(uint32_t dir_logica, uint32_t* num_segmento, uint32_t* desplazamiento_segmento);
bool obtener_base_y_limite(uint32_t num_segmento, uint32_t* dir_base, uint32_t* limite);
bool descomposicion_dir_fisica(uint32_t dir_fisica, int* num_stick, uint32_t* desplazamiento);
bool validar_acceso_segmento(uint32_t desplazamiento, uint32_t tamano, uint32_t limite);
void enviar_dato_a_memory_stick(int socket, Paquete* paquete,int dir_fisica);
uint32_t obtener_direccion_fisica(uint32_t dir_base, uint32_t desplazamiento);


#endif