#include "headers/recursos.h"
#include "headers/estructuras.h"

static t_pcb* buscar_pcb_por_pid(int pid) {
    if (estados == NULL) {
        return NULL;
    }

    t_list* listas[] = {
        estados->lista_new,
        estados->lista_ready,
        estados->lista_exec,
        estados->lista_block,
        estados->lista_suspended_ready,
        estados->lista_suspended_block
    };

    for (int i = 0; i < 6; i++) {
        if (listas[i] == NULL) {
            continue;
        }

        for (int j = 0; j < list_size(listas[i]); j++) {
            t_pcb* proceso = list_get(listas[i], j);
            if (proceso != NULL && proceso->pid == pid) {
                return proceso;
            }
        }
    }

    return NULL;
}

void adquirir_recurso(t_recurso_mutex* recurso, t_pcb* requester) {
    if (recurso == NULL || requester == NULL) {
        return;
    }

    pthread_mutex_lock(&recurso->mutex);

    if (recurso->owner_pid != -1) {
        t_pcb* owner = buscar_pcb_por_pid(recurso->owner_pid);
        if (owner != NULL && requester->prioridad_actual > owner->prioridad_actual) {
            int prioridad_anterior = owner->prioridad_actual;
            owner->prioridad_actual = requester->prioridad_actual;
            log_info(logger, "## %d Cambio de prioridad: %d - %d",
                     owner->pid, prioridad_anterior, owner->prioridad_actual);
        }
    }

    recurso->owner_pid = requester->pid;
    log_info(logger, "## (%d) Toma el Mutex %s", requester->pid, recurso->nombre);

    pthread_mutex_unlock(&recurso->mutex);
}

void liberar_recurso(t_recurso_mutex* recurso, t_pcb* proceso) {
    if (recurso == NULL || proceso == NULL) {
        return;
    }

    pthread_mutex_lock(&recurso->mutex);

    if (recurso->owner_pid == proceso->pid) {
        int prioridad_anterior = proceso->prioridad_actual;
        recurso->owner_pid = -1;
        proceso->prioridad_actual = proceso->prioridad_original;
        log_info(logger, "## (%d) Libera el Mutex %s", proceso->pid, recurso->nombre);
        log_info(logger, "## %d Cambio de prioridad: %d - %d",
                 proceso->pid, prioridad_anterior, proceso->prioridad_actual);
    }

    pthread_mutex_unlock(&recurso->mutex);
}