#include "headers/planificador_mediano_plazo.h"
#include <errno.h>

extern sem_t sem_desuspension;
/*
// Funcion que devuelve la diferencia en milisegundos de dos tiempos diferentes
static long diferencia_milisegundos(struct timespec inicio, struct timespec final){
    long diferencia_segundos = final.tv_sec - inicio.tv_sec;
    long diferencia_nanosegundos = final.tv_nsec - inicio.tv_nsec;
    return diferencia_segundos * 1000 + diferencia_nanosegundos / 1000000;
}

// Verifica hace cuanto tiempo esta en BLOCKED para pasarlo a SUSPENDED
static void revisar_tiempo_en_blocked(){
    struct timespec ahora;
    clock_gettime(CLOCK_MONOTONIC, &ahora);

    t_list* procesos_a_suspender = list_create();
    pthread_mutex_lock(&mutex_block);

    for(int i = 0; i < list_size(estados->lista_block); i++){
        t_pcb* proceso = list_get(estados->lista_block, i);
        long tiempo_bloqueado = diferencia_milisegundos(proceso->entra_a_block, ahora);
        if(tiempo_bloqueado >= configuracion->suspension_timeout){
            list_add(procesos_a_suspender, proceso);
        }
    }

    for(int i = 0; i < list_size(procesos_a_suspender); i++){
        t_pcb* proceso = list_get(procesos_a_suspender, i);
         //primero hay que sacarlo del block
        list_remove_element(estados->lista_block, proceso);
        
        pthread_mutex_lock(&mutex_suspended_block);
        list_add(estados->lista_suspended_block, proceso);
        pthread_mutex_unlock(&mutex_suspended_block);

        //setteo el momento en el que entra a suspended
        clock_gettime(CLOCK_MONOTONIC, &proceso->inicio_susp);

        log_info(logger, "## %i - Pasa del estado BLOCK al estado SUSP.BLOCK", proceso->pid);

        avisar_a_memoria_poner_en_swap(proceso);
    }

    list_destroy(procesos_a_suspender);
    pthread_mutex_unlock(&mutex_block);
}

// es INTENTAR porque debe haber memoria disponible suficiente
static void intentar_desuspender(){
    t_list* suspendidos = list_create();

//agrego todos los suspendidos a una lista temporal
   pthread_mutex_lock(&mutex_suspend_block);
   for (int i = 0; i < list_size(estados->lista_suspend_block); i++) {
        list_add(suspendidos, list_get(estados->lista_suspend_block, i));
    }
    pthread_mutex_unlock(&mutex_suspend_block); 

    if (list_is_empty(suspendidos)) { // si no hay ningun proceso suspendido entonces lo termina
        list_destroy(suspendidos);
        return;
    }

    list_sort(suspendidos, comparar_suspendidos); // los compara y los ordena por prioridad/tiempo en susp

    // ahora va a recorrer en orden toda la lista y ver si puede desuspenderlo
    for(int i = 0; i < list_size(suspendidos); i++){
        t_pcb* pcb = list_get(suspendidos, i);

        if(!chequear_si_hay_suficiente_espacio){
            continue; // no hay espacio en memoria
        }

        // si llego aca es porque hay espacio, asi que puede desuspender
        bool esta_en_suspended_block = false;
        pthread_mutex_lock(&mutex_suspended_block);
        if (list_remove_element(estados->lista_suspend_block, pcb)) {
            esta_en_suspend_block = true;
        }
        pthread_mutex_unlock(&mutex_suspend_block);

// SOLO en caso de que no estuviese en SUSPENDED BLOCK
        if (!estaba_en_suspend_block) {
            pthread_mutex_lock(&mutex_suspend_ready);
            if (!list_remove_element(estados->lista_suspend_ready, pcb)) {
                // No debería pasar, pero por si acaso
                pthread_mutex_unlock(&mutex_suspend_ready);
                continue;
            }
            pthread_mutex_unlock(&mutex_suspend_ready);
        }

        avisar_a_memoria_sacar_de_swap(pcb);

        if(esta_en_suspended_block){
            pthread_mutex_lock(&mutex_block);
            list_add(estados->lista_block, pcb);
            pthread_mutex_unlock(&mutex_block);

            clock_gettime(CLOCK_MONOTONIC, &pcb->timestamp_entrada_block);
            log_info(logger, "## %d - Pasa del estado SUSP.BLOCK al estado BLOCK", pcb->pid);
        } else{
            encolar_en_ready(pcb);
        }
    }
    list_destroy(suspendidos);
}


static bool comparar_suspendidos(void* a, void* b){
    t_pcb* pa = (t_pcb*)a;
    t_pcb* pb = (t_pcb*)b;

    if(pa->prioridad_efectiva != pb->prioridad_efectiva){
        return pa->prioridad_efectiva > pb->prioridad_efectiva; // me devuelve true si la prioridad del primero que le pase es mayor al segundo
    }//si la prioridad es igual =>

    // va a devolver true si el primero lleva mas tiempo suspendido, y false si es el segundo
    struct timespec cero = {0, 0};
    long diferencia_pa = diferencia_milisegundos(pa->inicio_susp, cero);
    long diferencia_pb = diferencia_milisegundos(pb->inicio_susp, cero);
    return diferencia_pa > diferencia_pb;
}

void* hilo_planificador_mediano_plazo(void *args){
   struct timespec timeout;

   while(1){
    revisar_tiempo_en_blocked();

    usleep(60000);
   }
}
*/


//----------------------------------------------------
static void dormir_milisegundos(int milisegundos) {
    struct timespec restante = {.tv_sec = milisegundos / 1000, .tv_nsec = (milisegundos % 1000) * 1000000L};

    while (nanosleep(&restante, &restante) == -1 && errno == EINTR) {

    }
}

static t_pcb* buscar_pcb_en_lista_sin_lock(t_list* lista, int pid) {
    for (int i = 0; i < list_size(lista); i++) {
        t_pcb* pcb = list_get(lista, i);

        if (pcb->pid == pid) {
            return pcb;
        }
    }

    return NULL;
}

static void* hilo_timer_suspension(void* argumento) {
    t_timer_suspension* timer = argumento;

    dormir_milisegundos(timer->timeout_ms);

    bool debe_suspender = false;
    int pid = timer->pid;

    pthread_mutex_lock(&mutex_block);

    t_pcb* pcb = buscar_pcb_en_lista_sin_lock(
        estados->lista_block,
        timer->pid
    );

    if (pcb != NULL &&
        pcb->estado == ESTADO_BLOCK &&
        pcb->generacion_block == timer->generacion) {

        pthread_mutex_lock(&mutex_suspended_block);

        list_remove_element(estados->lista_block, pcb);
        list_add(estados->lista_suspended_block, pcb);

        pcb->estado = ESTADO_SUSP_BLOCK;
        pcb->suspension_completa = false;

        clock_gettime(CLOCK_MONOTONIC, &pcb->inicio_suspension);

        pthread_mutex_unlock(&mutex_suspended_block);

        debe_suspender = true;
    }

    pthread_mutex_unlock(&mutex_block);

    if (debe_suspender) {
        log_info(
            logger,
            "## (%d) Pasa del estado BLOCK al estado SUSP. BLOCK",
            pid
        );

        avisar_a_memoria_poner_en_swap_por_pid(pcb);
    }

    free(timer);
    return NULL;
}

void ingresar_proceso_a_block(t_pcb* pcb) {
    t_timer_suspension* timer = malloc(sizeof(t_timer_suspension));

    if (timer == NULL) {
        log_error(
            logger,
            "No se pudo reservar el timer de suspensión para PID %d",
            pcb->pid
        );
        return;
    }

    pthread_mutex_lock(&mutex_block);

    pcb->estado = ESTADO_BLOCK;
    pcb->generacion_block++;

    clock_gettime(CLOCK_MONOTONIC, &pcb->entra_a_block);

    list_add(estados->lista_block, pcb);

    timer->pid = pcb->pid;
    timer->generacion = pcb->generacion_block;
    timer->timeout_ms = configuracion->suspension_timeout;

    pthread_mutex_unlock(&mutex_block);

    log_info(
        logger,
        "## (%d) Pasa del estado EXEC al estado BLOCK",
        pcb->pid
    );

    pthread_t hilo;

    if (pthread_create(
            &hilo,
            NULL,
            hilo_timer_suspension,
            timer
        ) != 0) {

        log_error(
            logger,
            "No se pudo crear timer de suspensión para PID %d",
            pcb->pid
        );

        free(timer);
        return;
    }

    pthread_detach(hilo);
}