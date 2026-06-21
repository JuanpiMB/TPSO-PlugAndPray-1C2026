#ifndef _HEADERS_MEMORIA_H_
#define _HEADERS_MEMORIA_H_

#include <headers/estructuras.h>

int tam_maximo_memoria ();
void* _sum_tam(void* tam_act, void* ptr);
void inicializar_segmento_memoria();
int ocupar_segmento_libre(t_segmentos_memoria* segmento, int tam);
int conseguir_index_elemento_lista(t_list* lista, void* elem);
int asignar_segmento(int tam);
int obtener_inicio_segmento(t_segmentos_memoria* segmento);
bool _es_segmento_libre(void* ptr);
bool _menor_tam(void* ptr1, void* ptr2);
bool _mayor_tam(void* ptr1, void* ptr2);
t_segmentos_memoria* encontrar_segmento_asignable(int tam, t_list* lista_segmentos_memoria_filtrada);
void crear_tabla_segmentos(int pid);
t_tabla_segmentos* obtener_tabla_segmentos(int pid);
void crear_segmento(int pid, int tam, int id_segmento);
t_segmentos_memoria* obtener_segmento_memoria(t_segmento* segmento);
t_segmento* obtener_segmento_de_tabla_proceso(int pid, int id_segmento);


#endif /* _HEADERS_MEMORIA_H_ */