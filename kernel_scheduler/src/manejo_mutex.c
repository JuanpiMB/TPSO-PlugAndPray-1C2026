#include "headers/manejo_mutex.h"

typedef struct {
    char* nombre;
    int pid_creador;
    int pid_propietario;      // -1 = libre
    t_list* cola_bloqueados;  // t_pcb* en orden FIFO
} t_mutex;

t_pcb* buscar_pcb_por_pid(int pid){
    char* clave = string_itoa(pid);
    t_pcb* pcb = dictionary_get(diccionario_pcb, clave);
    free(clave);
    return pcb;
}

static t_list* lista_mutex = NULL;
static pthread_mutex_t mutex_lista_mutex = PTHREAD_MUTEX_INITIALIZER;

//cualquier proceso puede tomar el mutex de otro
static t_mutex* buscar_mutex(char* nombre) {
    if (!lista_mutex) return NULL;
    for (int i = 0; i < list_size(lista_mutex); i++) {
        t_mutex* m = list_get(lista_mutex, i);
        if (strcmp(m->nombre, nombre) == 0) return m;
    }
    return NULL;
}

void mutex_crear(char* nombre, int pid_creador) {
    pthread_mutex_lock(&mutex_lista_mutex);

    if (buscar_mutex(nombre) != NULL) {
        pthread_mutex_unlock(&mutex_lista_mutex);
        log_error(logger, "SYSCALL_MUTEX_CREATE: ya existe un mutex global llamado '%s'", nombre);
        return;
    }

    t_mutex* mutex = malloc(sizeof(t_mutex));
    mutex->nombre = strdup(nombre); // copia propia, no depende de que el caller la mantenga viva
    mutex->pid_creador = pid_creador;
    mutex->pid_propietario = -1;
    mutex->cola_bloqueados = list_create();

    if (lista_mutex == NULL) lista_mutex = list_create();
    list_add(lista_mutex, mutex);

    pthread_mutex_unlock(&mutex_lista_mutex);
    log_info(logger, "## %d - Crea Mutex '%s'", pid_creador, mutex->nombre);
}

t_resultado_lock mutex_tomar(char* nombre, t_pcb* pcb) {
    pthread_mutex_lock(&mutex_lista_mutex);

    t_mutex* mutex = buscar_mutex(nombre);
    if (mutex == NULL) {
        pthread_mutex_unlock(&mutex_lista_mutex);
        log_error(logger, "SYSCALL_MUTEX_LOCK: PID %d intentó tomar un mutex inexistente ('%s')", pcb->pid, nombre);
        return MUTEX_INEXISTENTE;
    }

/*    if (mutex->pid_propietario == -1) {
        mutex->pid_propietario = pcb->pid;
        pthread_mutex_unlock(&mutex_lista_mutex);
        log_info(logger, "## %d - Toma el mutex '%s'", pcb->pid, mutex->nombre);
        return MUTEX_TOMADO;
    }
*/

    if(mutex->pid_creador ==-1){
        mutex->pid_propietario = pcb->pid;
        log_info(logger, "## %d - Toma el mutex '%s'", pcb->pid, mutex->nombre);
        return MUTEX_TOMADO;
    } else{
        t_pcb* owner = buscar_pcb_por_pid(mutex->pid_propietario);
        if(owner && pcb->prioridad > owner->prioridad_efectiva){
            owner->prioridad_efectiva = pcb->prioridad;
            log_info(logger, "## %d - Cambio de prioridad: %d a %d",owner->pid, owner->prioridad, owner->prioridad_efectiva);
        }

        queue_push(mutex->cola_bloqueados, pcb);
        log_info(logger, "## %d - Bloqueado esperando el mutex '%s'", pcb->pid, mutex->nombre);
        return MUTEX_ENCOLADO;
    }

    pthread_mutex_unlock(&mutex_lista_mutex);

/*    int pid_dueño = mutex->pid_propietario;
    list_add(mutex->cola_bloqueados, pcb);
    pthread_mutex_unlock(&mutex_lista_mutex);
    log_info(logger, "## %d - Bloqueado esperando el mutex '%s'", pcb->pid, mutex->nombre);

    //herencia de prioridades
    t_pcb* pcb_dueño = buscar_pcb_activo(pid_dueño);
    if (pcb_dueño != NULL && pcb_dueño->prioridad_efectiva > pcb->prioridad_efectiva) {
        log_info(logger, "## %d - Hereda prioridad %d (antes tenía %d), bloqueado por PID %d",
                 pid_dueño, pcb->prioridad_efectiva, pcb_dueño->prioridad_efectiva, pcb->pid);
        reubicar_por_prioridad(pcb_dueño, pcb->prioridad_efectiva);
    }
    // Si pcb_dueño es NULL: probablemente está bloqueado esperando otro mutex (cadena) o ya salió sin limpiar

    return MUTEX_ENCOLADO;

*/

}




t_pcb* mutex_liberar(char* nombre, t_pcb* pcb_liberador, bool* ok) {
    pthread_mutex_lock(&mutex_lista_mutex);

    t_mutex* mutex = buscar_mutex(nombre);
    if (mutex == NULL || mutex->pid_propietario != pid) {
        pthread_mutex_unlock(&mutex_lista_mutex);
        log_error(logger, "SYSCALL_MUTEX_UNLOCK: PID %d intentó liberar un mutex que no posee ('%s')", pid, nombre);
        *ok = false;
        return NULL;
    }

    t_pcb* siguiente = NULL;
    if (!list_is_empty(mutex->cola_bloqueados)) {
        siguiente = list_remove(mutex->cola_bloqueados, 0);
        mutex->pid_propietario = siguiente->pid;
    } else {
        mutex->pid_propietario = -1;
    }

    pthread_mutex_unlock(&mutex_lista_mutex);

    log_info(logger, "## %d - Libera el mutex '%s'", pid, nombre);
    if (siguiente != NULL)
        log_info(logger, "## %d - Toma el mutex '%s' (liberado por %d)", siguiente->pid, nombre, pid);

    // Recupera su prioridad original si la tenía heredada
    if (pcb_liberador->prioridad_efectiva != pcb_liberador->prioridad) {
        log_info(logger, "## %d - Recupera su prioridad original %d (tenía heredada %d)",
                 pcb_liberador->pid, pcb_liberador->prioridad, pcb_liberador->prioridad_efectiva);
        reubicar_por_prioridad(pcb_liberador, pcb_liberador->prioridad);
    }

    *ok = true;
    return siguiente;
}

// Libera todos los mutex que el pid tenga tomados en este momento. A diferencia de mutex_liberar, no valida "pedido legítimo de unlock": lo llama el propio Kernel al desalojar el proceso por EXIT, no una syscall del proceso.
void mutex_liberar_todos(int pid) {
    pthread_mutex_lock(&mutex_lista_mutex);
    t_list* mutex_a_liberar = list_create(); // referencias, no copias

    if (lista_mutex) {
        for (int i = 0; i < list_size(lista_mutex); i++) {
            t_mutex* m = list_get(lista_mutex, i);
            if (m->pid_propietario == pid) {
                list_add(mutex_a_liberar, m);
            }
        }
    }
    pthread_mutex_unlock(&mutex_lista_mutex);

    for (int i = 0; i < list_size(mutex_a_liberar); i++) {
        t_mutex* m = list_get(mutex_a_liberar, i);

        pthread_mutex_lock(&mutex_lista_mutex);
        t_pcb* siguiente = NULL;
        if (!list_is_empty(m->cola_bloqueados)) {
            siguiente = list_remove(m->cola_bloqueados, 0);
            m->pid_propietario = siguiente->pid;
        } else {
            m->pid_propietario = -1;
        }
        pthread_mutex_unlock(&mutex_lista_mutex);

        log_info(logger, "## %d - Mutex '%s' liberado automáticamente por finalización del proceso dueño", pid, m->nombre);

        if (siguiente != NULL) {
            log_info(logger, "## %d - Toma el mutex '%s' (liberado por finalización de %d)", siguiente->pid, m->nombre, pid);
            log_info(logger, "## %d - Pasa del estado BLOCKED al estado READY", siguiente->pid);
            encolar_en_ready(siguiente);
        }
    }

    list_destroy(mutex_a_liberar); // solo destruye el contenedor temporal, no los t_mutex reales
}

// ------------------------------------ VERSION CONI ----------------------------------------
void liberar_mutex(t_mutex* mutex, t_pcb* proceso){
    pthread_mutex_lock(&mutex_lista_mutex);
    if(mutex->pid_propietario == proceso->pid){
        mutex->pid_propietario = -1;
        log_info(logger, "## %d Libera el Mutex %s", proceso->pid, mutex->nombre);

        if(!queue_is_empty(mutex->cola_bloqueados)){
            t_pcb* siguiente = queue_pop(mutex->cola_bloqueados);
            mutex->pid_propietario = siguiente->pid;
            log_info(logger, "## %d - Toma el mutex '%s' (liberado por finalización de %d)", siguiente->pid, m->nombre, pid);
        }

        if(proceso->prioridad_efectiva != proceso->prioridad){
            proceso->prioridad_efectiva = proceso->prioridad;
            log_info(logger, "%d Restaura su prioridad original: %d", proceso->pid, proceso->prioridad, proceso->prioridad);
        }
    }

    pthread_mutex_unlock(&mutex_lista_mutex);
}