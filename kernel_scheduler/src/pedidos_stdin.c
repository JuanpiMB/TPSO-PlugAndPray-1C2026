#include "headers/pedidos_stdin.h"
#include <stdlib.h>

t_list* lista_pedidos_stdin;
pthread_mutex_t mutex_pedidos_stdin = PTHREAD_MUTEX_INITIALIZER;

void inicializar_pedidos_stdin(){
    lista_pedidos_stdin = list_create();
}

void agregar_pedido_stdin(int pid, int direccion_fisica, int tamano){

    t_pedido_stdin* pedido = malloc(sizeof(t_pedido_stdin));
    pedido->pid = pid;
    pedido->direccion_fisica = direccion_fisica;
    pedido->tamano = tamano;

    pthread_mutex_lock(&mutex_pedidos_stdin);
    list_add(lista_pedidos_stdin, pedido);
    pthread_mutex_unlock(&mutex_pedidos_stdin);

//   free(pedido); //CHEQUEAR
}

t_pedido_stdin* buscar_pedido_stdin(int pid){
    pthread_mutex_lock(&mutex_pedidos_stdin);
    for( int i = 0; i < list_size(lista_pedidos_stdin); i++){
        t_pedido_stdin* pedido = list_get(lista_pedidos_stdin, i);

        if(pedido->pid == pid){
            pthread_mutex_unlock(&mutex_pedidos_stdin);
            return pedido;
        }
    }

    pthread_mutex_unlock(&mutex_pedidos_stdin);

    return NULL;
}

void eliminar_pedido_stdin(int pid){
    pthread_mutex_lock(&mutex_pedidos_stdin);
    for(int i = 0; i < list_size(lista_pedidos_stdin); i++){
        t_pedido_stdin* pedido = list_get(lista_pedidos_stdin, i);

        if(pedido->pid == pid){
            list_remove(lista_pedidos_stdin, i);
            free(pedido);
            break;
        }
    }

    pthread_mutex_unlock(&mutex_pedidos_stdin);
}