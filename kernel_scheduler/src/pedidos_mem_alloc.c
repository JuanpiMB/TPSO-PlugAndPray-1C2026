#include <headers/pedidos_mem_alloc.h>

t_list* lista_pedidos_mem_alloc;
pthread_mutex_t mutex_pedidos_mem_alloc = PTHREAD_MUTEX_INITIALIZER;

void inicializar_pedidos_mem_alloc(){
    lista_pedidos_mem_alloc = list_create();
}

void agregar_pedido_mem_alloc(int pid, t_pcb* pcb, t_cpu* cpu){
    t_pedido_mem_alloc* pedido = malloc(sizeof(t_pedido_mem_alloc));
    pedido->pid = pid;
    pedido->pcb = pcb;
    pedido->cpu = cpu;

    pthread_mutex_lock(&mutex_pedidos_mem_alloc);
    list_add(lista_pedidos_mem_alloc, pedido);
    pthread_mutex_unlock(&mutex_pedidos_mem_alloc);
}

t_pedido_mem_alloc* buscar_pedido_mem_alloc(int pid){
    bool _es_pedido(void* ptr){
        t_pedido_mem_alloc* pedido = (t_pedido_mem_alloc*) ptr;
        return pedido->pid == pid;
    }

    pthread_mutex_lock(&mutex_pedidos_mem_alloc);
    t_pedido_mem_alloc* pedido = list_find(lista_pedidos_mem_alloc, _es_pedido);
    pthread_mutex_unlock(&mutex_pedidos_mem_alloc);
    return pedido;
}

void eliminar_pedido_mem_alloc(int pid){
    bool _es_pedido(void* ptr){
        t_pedido_mem_alloc* pedido = (t_pedido_mem_alloc*) ptr;
        return pedido->pid == pid;
    }

    pthread_mutex_lock(&mutex_pedidos_mem_alloc);
    t_pedido_mem_alloc* pedido = list_remove_by_condition(lista_pedidos_mem_alloc, _es_pedido);
    pthread_mutex_unlock(&mutex_pedidos_mem_alloc);

    if (pedido != NULL) free(pedido);
}