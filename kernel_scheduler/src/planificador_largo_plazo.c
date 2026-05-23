#include "headers/planificador_largo_plazo.h"

void* hilo_planificador_largo_plazo(void* args) {
    while (1) {
        sem_wait(&sem_new);
        pthread_mutex_lock(&mutex_new);
        t_pcb* pcb = list_remove(estados->lista_new, 0);
        pthread_mutex_unlock(&mutex_new);
        if (pcb == NULL) {
            log_error(logger, "ERROR: Se esperaba un proceso en NEW, pero estaba vacío");
            continue;
        }
        enviar_pcb_a_memoria(pcb, kernel_memory->socket, logger);
        pthread_mutex_lock(&mutex_ready);
        list_add(estados->lista_ready, pcb);
        pthread_mutex_unlock(&mutex_ready);
        log_info(logger, "## %d - Pasa del estado NEW al estado READY", pcb->pid);
        sem_post(&sem_ready);
    }
    return NULL;
}

void enviar_pcb_a_memoria( t_pcb* pcb, int socket_fd, t_log* logger) {
    int codigo_operacion = CREAR_PROCESO;

    t_list* datos = list_create();
    t_list* tipos = list_create();

    list_add(datos, &codigo_operacion);
    TipoDato tipo_codigo = INT;
    list_add(tipos, &tipo_codigo);

    list_add(datos, &pcb->pid);
    TipoDato tipo_pid = INT;
    list_add(tipos, &tipo_pid);

    list_add(datos, pcb->path_programa);
    TipoDato tipo_path = CHAR_PTR;
    list_add(tipos, &tipo_path);

    enviar_paquete(socket_fd, logger, datos, tipos);

    list_destroy(datos);
    list_destroy(tipos);
}


pthread_t iniciar_hilo_planificador_largo_plazo(){
    pthread_t hilo_largo_plazo;
    pthread_create(&hilo_largo_plazo, NULL, hilo_planificador_largo_plazo, NULL);
    pthread_detach(hilo_largo_plazo);
    return hilo_largo_plazo;
}

void avisar_a_memoria_sacar_de_swap(t_pcb* pcb) {
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = SACAR_SWAP;
    list_add(datos, &codigo_operacion);
    TipoDato tipo_codigo = INT;
    list_add(tipos, &tipo_codigo);
    list_add(datos, &pcb->pid);
    TipoDato tipo_pid = INT;
    list_add(tipos, &tipo_pid);
    enviar_paquete(kernel_memory->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}