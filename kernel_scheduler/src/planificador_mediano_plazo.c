#include "headers/planificador_mediano_plazo.h"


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

    

}


void* hilo_planificador_mediano_plazo(void *args){
    
}