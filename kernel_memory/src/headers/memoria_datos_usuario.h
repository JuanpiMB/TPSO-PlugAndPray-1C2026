#ifndef HEADERS_MEMORIA_DATOS_USUARIO_H
#define HEADERS_MEMORIA_DATOS_USUARIO_H

#include <headers/estructuras.h>
#include <headers/memoria_instrucciones_contextos.h>
#include <headers/conexion.h>

// Funciones de inicialización y manejo de estructuras de memoria de datos y usuario
void inicializar_memoria_usuario_datos();

// Funciones para manejo de Segmentacion
int tam_maximo_memoria ();

int tam_libre_memoria ();

bool chequear_si_hay_suficiente_espacio(int tam);

void agregar_segmento_libre(int tam);

t_segmento* obtener_segmento(int id_segmento, t_list* lista_segmentos);

t_segmento* encontrar_segmento_asignable(int tam, t_list* lista_segmentos_libres);

t_segmento* ocupar_segmento_libre(t_segmento* segmento_libre, int tam, int id);

int asignar_segmento(int tam, int pid, int id);

void juntar_segmentos_vecinos(t_segmento* segmento);

int eliminar_segmento(int pid, int id_segmento);

t_segmento* obtener_segmento_por_inicio(int inicio, t_list* lista_segmentos);

t_info_busqueda obtener_info_por_inicio(int inicio);

void compactacion();

void loggear_estado_de_memoria();

// Funciones sobre memoria fisica de los sticks
int obtener_inicio_stick(t_memory_stick* stick);

t_memory_stick* obtener_stick_por_direccion_fisica(int direccion_fisica);

int bytes_hasta_el_final_de_stick(t_memory_stick* stick, int direccion_fisica);

void escribir_en_memoria(int direccion_fisica, char* datos, int tam, int pid);

void leer_en_memoria(int direccion_fisica, int pid, int tam, int codigo_operacion, int tipo_lectura);

int obtener_id_segmento_por_direccion_fisica(int pid, int direccion_fisica);

t_pedido_lectura* crear_pedido_lectura(int tam, int pid, int id_segmento, int tipo_lectura);

void agregar_datos_a_pedido_lectura(int id_pedido, char* datos_nuevos, int tam_datos_nuevos,int codigo_operacion);

// Funciones auxiliares de calculos/condiciones para la memoria de datos y usuario
void* _sum_tam_stick(void* tam_act, void* ptr);

void* _sum_tam_segmento(void* tam_act, void* ptr);

bool _menor_tam(void* ptr1, void* ptr2);

bool _mayor_tam(void* ptr1, void* ptr2);

bool _menor_inicio(void* ptr1, void* ptr2);

bool no_es_null(void* ptr);

int obtener_index_lista(t_list* lista, void* elemento);

void remover_y_eliminar_elementos_de_sublista(t_list* sublista, t_list* lista);

// Funciones de envio y recepcion de datos entre la memoria de datos y usuario y las CPUs
void enviar_datos_segmento(int socket, t_segmento* segmento, t_log* logger);

void envio_mstick_a_cpus(int tam);

void enviar_msticks_a_cpu(t_cpu* cpu);

void enviar_tam_max_segmento(int socket);

void enviar_mstick_con_tamaño(int socket, int tam_stick);

void esperar_respuesta_de_cpu(int socket, t_log* logger, int codigo_esperado);

// Funciones de envio y recepcion de datos entre la memoria de datos y usuario y los Sticks de memoria
void enviar_dato_a_stick(int socket, char* datos_enviar, int direccion_fisica, int tam);

void pedir_dato_a_stick(int socket, int direccion_fisica, int tam, int id_pedido, int codigo_operacion);

void esperar_respuesta_de_stick(int socket, t_log* logger, int codigo_esperado);

// Funciones de envio y recepcion de datos entre la memoria de datos y usuario y el Kernel Scheduler
void enviar_datos_a_scheduler(int pid, char* datos);

void avisar_a_scheduler_de_compactacion(int pid, int tam, int id_segmento);

void avisar_fin_de_compactacion_a_scheduler();

void enviar_tam_a_scheduler(int tam);

void protocolo_desconexion_memory_stick(t_memory_stick* memory_stick);

void avisar_fin_escritura_io(int pid);

void avisar_a_scheduler_de_asignacion_segmento(int pid, int resultado);

void enviar_eliminacion_segmento(int pid, int resultado);

// Funciones de swap
void pedir_segmentos_para_mover_a_swap(char* pid);

void pedido_de_segmento_para_swap(t_segmento* segmento, int pid);

void asignar_bloques_de_swap(int id_pedido);

t_bloque_segmento* crear_bloque(int num_bloque, int pid, int id_segmento, int tam_segmento);

void enviar_parte_segmento_a_swap(char* datos, int num_bloque, int tam);

int cant_bloques_necesarios_para_segmento(int tam_segmento);

void initialize_bitmap_structs();

int obtener_bloque_libre();

int marcar_bloque_ocupado(int bloque);

int marcar_bloque_libre(int bloque);

void crear_hilo_desuspension(int pid);

void desuspender_proceso(int pid);

void pedir_bloque_a_swap(int num_bloque);

t_list* obtener_segmentos_unicos_en_bloques(t_list* bloques_segmentos);

t_list* otener_bloques_de_segmento(int pid, int id_segmento);

t_bloque_segmento* obtener_bloque_segmento_segun_num_bloque(int num_bloque, t_list* lista_bloques_segmentos);

t_list* obtener_bloques_de_segmento(int pid, int id_segmento);

#endif /* HEADERS_MEMORIA_DATOS_USUARIO_H */