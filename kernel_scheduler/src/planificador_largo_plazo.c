#include "headers/planificador_largo_plazo.h"

void* hilo_planificador_largo_plazo(void* args) {
    sem_wait(&sem_planificador_listo);
    while (1) {
        sem_wait(&sem_new);
        pthread_mutex_lock(&mutex_new);
        t_pcb* pcb = list_remove(estados->lista_new, 0);
        pthread_mutex_unlock(&mutex_new);
        if (pcb == NULL) {
            log_error(logger, "ERROR: Se esperaba un proceso en NEW, pero estaba vacío");
            continue;
        }
        bool resultado_envio_pcb = enviar_pcb_a_memoria(pcb, kernel_memory->socket, logger);
        if (!resultado_envio_pcb) log_error(logger, "No se pudo crear el contexto en Kernel Memory para PID %d", pcb->pid);
        if (resultado_envio_pcb){
            log_info(logger, "## %d - Pasa del estado NEW al estado READY", pcb->pid);
            encolar_en_ready(pcb);
        }
    }
    return NULL;
}

bool enviar_pcb_a_memoria( t_pcb* pcb, int socket_fd, t_log* logger) {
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
    sem_wait(&pcb->contexto_creado);//se bloquea hasta que el memory avisa que creo el contexto
    return pcb->confirmacion_contexto_creado;//devuelve si la operacion fue exitosa o no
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

bool finalizar_todos_los_procesos(int motivo, int cant_a_desalojar){
    int cantidad_desalojadas = 0;
    for (int i = 0; i < cant_a_desalojar; i++) {
        t_cpu* cpu = list_get(lista_cpus, i);
        if (cpu->ocupado && cpu->ejecutando_activamente) {
            enviar_interrupcion(cpu->identificador, motivo);
            cantidad_desalojadas++;
        }
    }
    return cantidad_desalojadas == cant_a_desalojar;
}