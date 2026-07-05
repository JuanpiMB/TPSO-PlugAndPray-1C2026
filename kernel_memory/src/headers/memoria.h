#ifndef _HEADERS_MEMORIA_H_
#define _HEADERS_MEMORIA_H_

#include <headers/estructuras.h>

int tam_maximo_memoria ();
int tam_libre_memoria ();
t_list* obtener_segmentos_de_pid(int pid);
void* _sum_tam_stick(void* tam_act, void* ptr);
void* _sum_tam_segmento(void* tam_act, void* ptr);
void inicializar_segmento_memoria();
t_segmento* ocupar_segmento_libre(t_segmento* segmento_libre, int tam, int id);
int asignar_segmento(int tam, int pid, int id);
bool _menor_tam(void* ptr1, void* ptr2);
bool _mayor_tam(void* ptr1, void* ptr2);
bool _es_segmento_libre(void* ptr);
t_segmento* encontrar_segmento_asignable(int tam, t_list* lista_segmentos_libres);
void crear_tabla_segmentos(int pid);
t_tabla_segmentos* obtener_tabla_segmentos(int pid);
void eliminar_segmento(int pid, int id_segmento);
void juntar_segmentos_vecinos(t_segmento* segmento);
void remover_y_eliminar_elementos_de_sublista(t_list* sublista, t_list* lista);
bool _menor_inicio(void* ptr1, void* ptr2);
t_segmento* obtener_segmento_de_tabla_proceso(int pid, int id_segmento);
void compactacion();
t_segmento* obtener_segmento_de_tabla_proceso_por_inicio(int inicio);
t_segmento* obtener_segmento_por_inicio(void* inicio_act, t_tabla_segmentos* tabla);
bool no_es_null(void* ptr);
#endif /* _HEADERS_MEMORIA_H_ */