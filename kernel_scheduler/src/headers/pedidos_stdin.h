#ifndef _HEADERS_PEDIDOS_STDIN_H_
#define _HEADERS_PEDIDOS_STDIN_H_

#include <commons/collections/list.h>
#include <pthread.h>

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

#endif /* _HEADERS_PEDIDOS_STDIN_H_ */