#ifndef _HEADERS_PEDIDOS_H_
#define _HEADERS_PEDIDOS_H_

#include <stdbool.h>
#include <utils/utils.h>
#include "estructuras.h"
#include "inicializacion.h"

//mem alloc
typedef struct {
    int pid;
    t_pcb* pcb;
    t_cpu* cpu;
} t_pedido_mem_alloc;//para guardar el pcb, pid y cpu de cada pedido de mem alloc

extern t_list* lista_pedidos_mem_alloc;//lista de los pedidos de mem alloc
extern pthread_mutex_t mutex_pedidos_mem_alloc;

void inicializar_pedidos_mem_alloc();
void agregar_pedido_mem_alloc(int pid, t_pcb* pcb, t_cpu* cpu);
t_pedido_mem_alloc* buscar_pedido_mem_alloc(int pid);
void eliminar_pedido_mem_alloc(int pid);
void enviar_escritura_mem_km(int pid, int id_segmento, int tamano);


//mem free
typedef struct {
    int pid;
    t_pcb* pcb;
    t_cpu* cpu;
} t_pedido_mem_free;//para guardar el pcb, pid y cpu de cada pedido de mem free

extern t_list* lista_pedidos_mem_free;//lista de los pedidos de mem free
extern pthread_mutex_t mutex_pedidos_mem_free;

void inicializar_pedidos_mem_free();
void agregar_pedido_mem_free(int pid, t_pcb* pcb, t_cpu* cpu);
t_pedido_mem_free* buscar_pedido_mem_free(int pid);
void eliminar_pedido_mem_free(int pid);
void envio_eliminar_segmento_km(int pid, int id_segmento);


//stdin
typedef struct {
    int pid;
    int direccion_fisica;
    int tamano;
} t_pedido_stdin;

extern t_list* lista_pedidos_stdin;
extern pthread_mutex_t mutex_pedidos_stdin;

void inicializar_pedidos_stdin();

void agregar_pedido_stdin(int pid, int direccion_fisica, int tamano);

t_pedido_stdin* buscar_pedido_stdin(int pid);

void eliminar_pedido_stdin(int pid);
#endif /* _HEADERS_PEDIDOS_H_ */