#ifndef _HEADERS_PEDIDOS_MEM_ALLOC_H_
#define _HEADERS_PEDIDOS_MEM_ALLOC_H_

#include <stdbool.h>
#include <utils/utils.h>
#include "estructuras.h"
#include "inicializacion.h"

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

#endif /* _HEADERS_PEDIDOS_MEM_ALLOC_H_ */