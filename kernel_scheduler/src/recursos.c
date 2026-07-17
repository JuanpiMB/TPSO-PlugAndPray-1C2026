#include <headers/recursos.h>
#include <headers/estructuras.h>
#include <headers/recursos.h>

/*t_pcb* buscar_pcb_por_pid(int pid){
    char* clave = string_itoa(pid);
    t_pcb* pcb = dictionary_get(diccionario_pcb, clave);
    free(clave);
    return pcb;
}

void adquirir_recurso(t_recurso_mutex *recurso, t_pcb *requester){

    pthread_mutex_lock(&recurso -> mutex);

    if(recurso -> owner_pid == -1){
        recurso -> owner_pid = requester -> pid;
        log_info(logger, "%d Toma el mutex %s", requester->pid, recurso->nombre);
    } else {
        t_pcb* owner = buscar_pcb_por_pid(recurso->owner_pid);

        if(owner && requester->prioridad_actual > owner->prioridad_actual){
            owner->prioridad_actual = requester->prioridad_actual;
            log_info(logger, "%d Cambio de prioridad %d -> %d", owner->pid, owner->prioridad_original, owner->prioridad_actual);
        }

        queue_push(recurso->cola_espera, requester);
        log_info(logger, "%d Entra a la cola de espera por el mutex %s", requester->pid, recurso->nombre);
    } 

    pthread_mutex_unlock(&recurso -> mutex);
}

void liberar_recurso(t_recurso_mutex *recurso, t_pcb *proceso){

    pthread_mutex_lock(&recurso->mutex);
    
    if (recurso->owner_pid == proceso->pid){
        recurso->owner_pid = -1;
        log_info(logger, "%d Libera el mutex %s", proceso->pid, recurso->nombre);

        if(!queue_is_empty(recurso->cola_espera)){
            t_pcb* siguiente = queue_pop(recurso->cola_espera);
            recurso->owner_pid = siguiente->pid;
            log_info(logger, "%d Toma el mutex %s", siguiente->pid, recurso->nombre);
        }

        if(proceso->prioridad_actual!=proceso->prioridad_original){
            proceso->prioridad_actual = proceso->prioridad_original;
            log_info(logger, "%d Restaura su prioridad original: %d", proceso->pid, proceso->prioridad_original);
        }
    }

    pthread_mutex_unlock(&recurso->mutex);
}*/