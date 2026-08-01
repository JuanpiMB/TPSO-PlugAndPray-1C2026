#include <headers/pedidos.h>

//----MEM ALLOC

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

void enviar_escritura_mem_km(int pid, int id_segmento, int tamano){
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int tipo_int = INT;
    int codigo_operacion = CREAR_SEGMENTO;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_int);
    list_add(datos, &pid);
    list_add(tipos, &tipo_int);
    list_add(datos, &id_segmento);
    list_add(tipos, &tipo_int);
    list_add(datos, &tamano);
    list_add(tipos, &tipo_int);

    enviar_paquete(kernel_memory->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}


//----MEM FREE

t_list* lista_pedidos_mem_free;
pthread_mutex_t mutex_pedidos_mem_free = PTHREAD_MUTEX_INITIALIZER;

void inicializar_pedidos_mem_free(){
    lista_pedidos_mem_free = list_create();
}

void agregar_pedido_mem_free(int pid, t_pcb* pcb, t_cpu* cpu){
    t_pedido_mem_free* pedido = malloc(sizeof(t_pedido_mem_free));
    pedido->pid = pid;
    pedido->pcb = pcb;
    pedido->cpu = cpu;

    pthread_mutex_lock(&mutex_pedidos_mem_free);
    list_add(lista_pedidos_mem_free, pedido);
    pthread_mutex_unlock(&mutex_pedidos_mem_free);
}

t_pedido_mem_free* buscar_pedido_mem_free(int pid){
    bool _es_pedido(void* ptr){
        t_pedido_mem_free* pedido = (t_pedido_mem_free*) ptr;
        return pedido->pid == pid;
    }

    pthread_mutex_lock(&mutex_pedidos_mem_free);
    t_pedido_mem_free* pedido = list_find(lista_pedidos_mem_free, _es_pedido);
    pthread_mutex_unlock(&mutex_pedidos_mem_free);
    return pedido;
}

void eliminar_pedido_mem_free(int pid){
    bool _es_pedido(void* ptr){
        t_pedido_mem_free* pedido = (t_pedido_mem_free*) ptr;
        return pedido->pid == pid;
    }

    pthread_mutex_lock(&mutex_pedidos_mem_free);
    t_pedido_mem_free* pedido = list_remove_by_condition(lista_pedidos_mem_free, _es_pedido);
    pthread_mutex_unlock(&mutex_pedidos_mem_free);

    if (pedido != NULL) free(pedido);
}

void envio_eliminar_segmento_km(int pid, int id_segmento){
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int tipo_int = INT;
    int codigo_operacion = ELIMINAR_SEGMENTO;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_int);
    list_add(datos, &pid);
    list_add(tipos, &tipo_int);
    list_add(datos, &id_segmento);
    list_add(tipos, &tipo_int);

    enviar_paquete(kernel_memory->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

//---STDIN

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