#ifndef _HEADERS_MEMORIA_H_
#define _HEADERS_MEMORIA_H_

#include <headers/estructuras.h>

int tam_maximo_memoria ();
int tam_libre_memoria ();
t_list* obtener_segmentos_de_pid(int pid);
void* _sum_tam_stick(void* tam_act, void* ptr);
void* _sum_tam_segmento(void* tam_act, void* ptr);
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
void agregar_segmento_libre(int tam);
int obtener_inicio_direccion_logica(t_direccion_logica* direccion_logica, int pid);
t_memory_stick* obtener_stick_por_inicio(int inicio);
bool esta_segmento_en_multiples_sticks(t_segmento* segmento);
int bytes_hasta_el_final_de_stick(t_memory_stick* stick, int direccion_fisica);
void escribir_en_memoria(int direccion_fisica, char* datos, int tam, int pid);
void leer_en_memoria(int direccion_fisica, int pid, int tam, int codigo_operacion);
int obtener_id_segmento_por_direccion_fisica(int pid, int direccion_fisica);
int obtener_index_lista(t_list* lista, void* elemento);
int obtener_inicio_stick(t_memory_stick* stick);
void enviar_dato_a_stick(int socket, char* datos_enviar, int direccion_fisica, int tam);
void pedir_dato_a_stick(int socket, int direccion_fisica, int tam, int id_pedido, int codigo_operacion);
t_pedido_lectura* crear_pedido_lectura(int tam, int pid, int id_segmento);
void agregar_datos_a_pedido_lectura(int id_pedido, char* datos_nuevos, int codigo_operacion, int tam_datos_nuevos);
void enviar_datos_a_scheduler(int pid, char* datos, int tam);
bool chequear_si_hay_suficiente_espacio(int tam);
void avisar_a_scheduler_de_compactacion();
void avisar_a_scheduler_de_asignacion_segmento(int pid, int resultado);
void pedir_segmentos_para_mover_a_swap(int pid);
void pedido_de_segmento_para_swap(t_segmento* segmento, int pid);
void initialize_bitmap_structs();
int obtener_bloque_libre();
int marcar_bloque_ocupado(int bloque);
int marcar_bloque_libre(int bloque);
int cant_bloques_necesarios_para_segmento(int tam_segmento);
void enviar_parte_segmento_a_swap(char* datos, int num_bloque, int tam);
t_bloque_segmento* crear_bloque(int num_bloque, int pid, int id_segmento, int tam_segmento_original);
void asignar_bloques_de_swap(int id_pedido);
void desuspender_proceso(int pid);
void pedir_bloque_a_swap(int num_bloque);
t_list* obtener_segmentos_unicos_en_bloques(t_list* bloques_segmentos);
t_list* otener_bloques_de_segmento(int pid, int id_segmento);
t_bloque_segmento* obtener_bloque_segmento_segun_num_bloque(int num_bloque, t_list* lista_bloques_segmentos);
t_list* obtener_bloques_de_segmento(int pid, int id_segmento);
void crear_hilo_desuspension(int pid);
int obtener_pid_por_segmento(t_segmento* segmento);

#endif /* _HEADERS_MEMORIA_H_ */