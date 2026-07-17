#include "headers/planificador_corto_plazo.h"
#include "headers/conexion.h"
#include <pthread.h>
#include <unistd.h>


// ======== IMPLEMENTO TIMER

typedef struct {
    t_cpu* cpu;                // CPU a la que se le asignó el proceso
    int quantum_ms;            // quantum en milisegundos
    pthread_t timer_thread;    // hilo del temporizador
    bool activo;               // si el timer sigue vigente
} t_quantum_timer;

static t_list* timers_activos = NULL;      // lista de timers activos
static pthread_mutex_t mutex_timers = PTHREAD_MUTEX_INITIALIZER;


// Ejecuta cuando el quantum expira
static void quantum_expirado(t_cpu* cpu) {
    log_info(logger, "## [RR] Quantum expirado para CPU %d", cpu->identificador);
    enviar_interrupcion(cpu->identificador, INTRP_QUANTUM);
}


// Hilo del temporizador: duerme el quantum y luego ejecuta la expiración si sigue activo - desaloja de cpu
static void* timer_quantum_thread(void* arg) {
    t_quantum_timer* timer = (t_quantum_timer*)arg;
    usleep(timer->quantum_ms * 1000);
    
    pthread_mutex_lock(&mutex_timers);
    if (timer->activo) {
        timer->activo = false;
        quantum_expirado(timer->cpu);
    }
    list_remove_element(timers_activos, timer);
    pthread_mutex_unlock(&mutex_timers);
    
    free(timer);
    return NULL;
}


//se llama al enviar un proceso a esa CPU
static void iniciar_timer_quantum(t_cpu* cpu, int quantum_ms) {
    t_quantum_timer* timer = malloc(sizeof(t_quantum_timer));
    timer->cpu = cpu;
    timer->quantum_ms = quantum_ms;
    timer->activo = true;
    
    pthread_mutex_lock(&mutex_timers);
    if (timers_activos == NULL) timers_activos = list_create();
    list_add(timers_activos, timer);
    pthread_mutex_unlock(&mutex_timers);
    
    pthread_create(&timer->timer_thread, NULL, timer_quantum_thread, timer);
    pthread_detach(timer->timer_thread);
}

//cuando el proceso termina antes del quantum - no se elimina el quantum sino que desactiva la alert al cumplirse el quantum
void cancelar_timer_quantum(t_cpu* cpu) {
    pthread_mutex_lock(&mutex_timers);
    if (timers_activos) {
        for (int i = 0; i < list_size(timers_activos); i++) {
            t_quantum_timer* timer = list_get(timers_activos, i);
            if ((timer->cpu == cpu) && (timer->activo == true)) {
                timer->activo = false;      // desactiva la expiración
                break;
            }
        }
    }
    pthread_mutex_unlock(&mutex_timers);
}


int cantidad_colas(t_list*);


// ======== TIMER DE SLEEP (mismo patrón que el de quantum) ========
/*
typedef struct {
    int pid;
    int tiempo_ms;
    pthread_t timer_thread;
    bool activo;
} t_sleep_timer;

static t_list* timers_sleep_activos = NULL;
static pthread_mutex_t mutex_timers_sleep = PTHREAD_MUTEX_INITIALIZER;


static void sleep_expirado(int pid) {
    log_info(logger, "## %d - Fin de SLEEP, pasa a READY", pid);
    despertar_proceso(pid);
}

static void* timer_sleep_thread(void* arg) {
    t_sleep_timer* timer = (t_sleep_timer*)arg;
    usleep(timer->tiempo_ms * 1000);

    pthread_mutex_lock(&mutex_timers_sleep);
    if (timer->activo) {
        timer->activo = false;
        sleep_expirado(timer->pid);
    }
    list_remove_element(timers_sleep_activos, timer);
    pthread_mutex_unlock(&mutex_timers_sleep);

    free(timer);
    return NULL;
}

// Se llama al recibir SYSCALL_SLEEP
void iniciar_timer_sleep(int pid, int tiempo_ms) {
    t_sleep_timer* timer = malloc(sizeof(t_sleep_timer));
    timer->pid = pid;
    timer->tiempo_ms = tiempo_ms;
    timer->activo = true;

    pthread_mutex_lock(&mutex_timers_sleep);
    if (timers_sleep_activos == NULL) timers_sleep_activos = list_create();
    list_add(timers_sleep_activos, timer);
    pthread_mutex_unlock(&mutex_timers_sleep);

    pthread_create(&timer->timer_thread, NULL, timer_sleep_thread, timer);
    pthread_detach(timer->timer_thread);
}

// Para terminar un proceso mientras está dormido
void cancelar_timer_sleep(int pid) {
    pthread_mutex_lock(&mutex_timers_sleep);
    if (timers_sleep_activos) {
        for (int i = 0; i < list_size(timers_sleep_activos); i++) {
            t_sleep_timer* timer = list_get(timers_sleep_activos, i);
            if (timer->pid == pid && timer->activo) {
                timer->activo = false;
                break;
            }
        }
    }
    pthread_mutex_unlock(&mutex_timers_sleep);
}

//mueve el PCB de BLOCKED a READY
void despertar_proceso(int pid) {
    t_pcb* pcb = NULL;
    pthread_mutex_lock(&mutex_block);
    for (int i = 0; i < list_size(estados->lista_block); i++) {
        t_pcb* candidato = list_get(estados->lista_block, i);
        if (candidato->pid == pid) {
            pcb = list_remove(estados->lista_block, i);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_block);

    if (pcb == NULL) {
        log_error(logger, "despertar_proceso: PID %d no encontrado en BLOCKED", pid);
        return;
    }

    encolar_en_ready(pcb);
}
*/

static int algoritmo_actual;
static t_cola_prioridades** colas_multinivel = NULL;
static int cantidad_niveles = 0;
static pthread_mutex_t mutex_colas_multinivel = PTHREAD_MUTEX_INITIALIZER;


void* hilo_planificador_corto_plazo(void* args){
    algoritmo_actual = identificar_algoritmo_planificacion(configuracion->planification_algorithm);

    if (algoritmo_actual == MULTINIVEL) {
        cantidad_niveles = cantidad_colas(configuracion->queues_algorithms);
        colas_multinivel = malloc(sizeof(t_cola_prioridades*) * cantidad_niveles);
        for (int i = 0; i < cantidad_niveles; i++) {
            colas_multinivel[i] = malloc(sizeof(t_cola_prioridades));
            colas_multinivel[i]->cola = queue_create();
            char* algo = (char*) list_get(configuracion->queues_algorithms, i);
            strncpy(colas_multinivel[i]->algoritmos, algo, sizeof(colas_multinivel[i]->algoritmos) - 1);
            colas_multinivel[i]->algoritmos[sizeof(colas_multinivel[i]->algoritmos) - 1] = '\0';
            colas_multinivel[i]->quantum = configuracion->rr_quantum;
        }
    }

    switch (algoritmo_actual)
    {
        case FIFO:
            while (1) {
                // 1. Esperar que haya proceso en READY
                sem_wait(&sem_ready);

                // 2. Esperar que haya CPU disponible
                sem_wait(&sem_cpus_libres);

                // 3. Tomar el primer proceso de READY
                pthread_mutex_lock(&mutex_ready);
                t_pcb* proceso = list_remove(estados->lista_ready, 0);
                pthread_mutex_unlock(&mutex_ready);

                if (proceso == NULL) {
                    log_error(logger, "ERROR: Se esperaba un proceso en READY, pero estaba vacío");
                    sem_post(&sem_cpus_libres); // Revertir uso de CPU
                    continue;
                }

                // 4. Buscar CPU libre
                pthread_mutex_lock(&mutex_cpus);
                t_cpu* cpu_libre = obtener_cpu_libre();
                pthread_mutex_unlock(&mutex_cpus);

                if (cpu_libre == NULL) {
                    log_error(logger, "ERROR: Semáforo permitió planificar pero no hay CPU libre");

                    // Devolver el proceso a READY
                    pthread_mutex_lock(&mutex_ready);
                    list_add_in_index(estados->lista_ready, 0, proceso);
                    pthread_mutex_unlock(&mutex_ready);

                    // Restaurar semáforos
                    sem_post(&sem_ready);
                    sem_post(&sem_cpus_libres);
                    continue;
                }

                // 5. Mover proceso a EXEC
                pthread_mutex_lock(&mutex_exec);
                list_add(estados->lista_exec, proceso);
                pthread_mutex_unlock(&mutex_exec);

                log_info(logger, "## %d - Pasa del estado READY al estado EXEC", proceso->pid);

                log_info(logger, "FIFO: Enviando proceso PID %d a CPU ID %d", proceso->pid, cpu_libre->identificador);

                // 6. Enviar a CPU
                enviar_pcb(proceso, cpu_libre->socket, logger);
            }
            break;

        case ROUND_ROBIN:
            while (1) {
                // 1. Esperar que haya proceso en READY
                sem_wait(&sem_ready);

                // 2. Esperar que haya CPU disponible
                sem_wait(&sem_cpus_libres);

                // 3. Tomar el primer proceso de READY
                pthread_mutex_lock(&mutex_ready);
                t_pcb* proceso = list_remove(estados->lista_ready, 0);
                pthread_mutex_unlock(&mutex_ready);

                if (proceso == NULL) {
                    log_error(logger, "ERROR: Se esperaba un proceso en READY, pero estaba vacío");
                    sem_post(&sem_cpus_libres);
                    continue;
                }

                // 4. Buscar CPU libre
                pthread_mutex_lock(&mutex_cpus);
                t_cpu* cpu_libre = obtener_cpu_libre();
                pthread_mutex_unlock(&mutex_cpus);

                if (cpu_libre == NULL) {
                    log_error(logger, "ERROR: Semáforo permitió planificar pero no hay CPU libre");
                    pthread_mutex_lock(&mutex_ready);
                    list_add_in_index(estados->lista_ready, 0, proceso);
                    pthread_mutex_unlock(&mutex_ready);
                    sem_post(&sem_ready);
                    sem_post(&sem_cpus_libres);
                    continue;
                }

                // 5. Mover proceso a EXEC
                pthread_mutex_lock(&mutex_exec);
                list_add(estados->lista_exec, proceso);
                pthread_mutex_unlock(&mutex_exec);
                log_info(logger, "## %d - Pasa del estado READY al estado EXEC", proceso->pid);
                log_info(logger, "RR: Enviando proceso PID %d a CPU ID %d (quantum=%d ms)", 
                         proceso->pid, cpu_libre->identificador, configuracion->rr_quantum);

                // 6. Enviar a CPU
                enviar_pcb(proceso, cpu_libre->socket, logger);

                // 7. Iniciar temporizador para esta CPU (solo para contar el tiempo)
                iniciar_timer_quantum(cpu_libre, configuracion->rr_quantum);
            }
            break;

        case MULTINIVEL:
            while (1){
                // 1. Esperar que haya proceso en READY
                sem_wait(&sem_ready);

                // 2. Esperar que haya CPU disponible
                sem_wait(&sem_cpus_libres);

                // 3. Recorre hasta la CANTIDAD_COLAS leída del config
                pthread_mutex_lock(&mutex_colas_multinivel);
                t_pcb* proceso = NULL;
                int nivel_cola = -1;
                for (int i = 0; i < cantidad_niveles; i++) {
                    if (!queue_is_empty(colas_multinivel[i]->cola)) {
                        proceso = queue_pop(colas_multinivel[i]->cola);
                        nivel_cola = i;
                        break;
                    }
                }
                pthread_mutex_unlock(&mutex_colas_multinivel);
                
                if (proceso == NULL) {
                    log_error(logger, "ERROR: Se esperaba un proceso en READY, pero estaba vacío");
                    sem_post(&sem_cpus_libres);
                    continue;
                }

                // 4. Buscar CPU libre
                pthread_mutex_lock(&mutex_cpus);
                t_cpu* cpu_libre = obtener_cpu_libre();
                pthread_mutex_unlock(&mutex_cpus);

                if (cpu_libre == NULL) {
                    log_error(logger, "ERROR: No hay CPU libre. Devolviendo proceso a Ready.");

                    // IMPORTANTE: Devolver el proceso a su cola original, no a cualquier lado
                    pthread_mutex_lock(&mutex_colas_multinivel);
                    list_add_in_index(colas_multinivel[nivel_cola]->cola->elements, 0, proceso);
                    pthread_mutex_unlock(&mutex_colas_multinivel);

                    sem_post(&sem_ready);
                    sem_post(&sem_cpus_libres);
                    continue;
                }

                // 5. Mover proceso a EXEC
                pthread_mutex_lock(&mutex_exec);
                list_add(estados->lista_exec, proceso);
                pthread_mutex_unlock(&mutex_exec);

                log_info(logger, "## %d - Pasa de READY (Cola %d) a EXEC", proceso->pid, nivel_cola);
                log_info(logger, "MULTINIVEL: Enviando PID %d a CPU ID %d", proceso->pid, cpu_libre->identificador);

                // 6. Enviar a CPU
                enviar_pcb(proceso, cpu_libre->socket, logger);

                // Guardamos el pid del proceso en caso de desalojo por prioridades
                cpu_libre->pid_actual = proceso->pid;

                // 7. Evaluar si la cola específica requiere Quantum
                char* algoritmo_de_esta_cola = (char*) list_get(configuracion->queues_algorithms, nivel_cola);
                
                if (strcmp(algoritmo_de_esta_cola, "RR") == 0) {
                    // Solo iniciamos timer si esta cola específica es RR
                    iniciar_timer_quantum(cpu_libre, configuracion->rr_quantum);
                } 
                // Si es FIFO, no hacemos nada extra, el proceso corre hasta que decida salir
            }

        default:
            log_error(logger, "Algoritmo de planificación desconocido.");
            break;
    }

    return NULL;
}


int identificar_algoritmo_planificacion(char* algoritmo_planificacion){
    if (strcmp(algoritmo_planificacion, "FIFO") == 0)
        return FIFO;
    else if (strcmp(algoritmo_planificacion, "RR") == 0)
        return ROUND_ROBIN;
    else if (strcmp(algoritmo_planificacion, "CMN") == 0)
        return MULTINIVEL;
    else
        return -1;
}

pthread_t iniciar_hilo_planificador_corto_plazo(){
    pthread_t hilo;
    if (pthread_create(&hilo, NULL, hilo_planificador_corto_plazo, NULL) != 0) {
        log_error(logger, "Error al crear el hilo planificador de corto plazo");
        return -1;
    }
    return hilo;
}

t_cpu* obtener_cpu_por_id(int id) {
    for (int i = 0; i < list_size(lista_cpus); i++) {
        t_cpu* cpu = list_get(lista_cpus, i);
        if (cpu->identificador == id) {
            return cpu;
        }
    }
    return NULL;
}

void enviar_interrupcion(int identificador_cpu, int motivo) {
    t_cpu* cpu = obtener_cpu_por_id(identificador_cpu);
    if (cpu == NULL) {
        log_error(logger, "Enviar interrupción: CPU %d no encontrada", identificador_cpu);
        return;
    }
    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = INTERRUPCION;
    list_add(datos, &codigo_operacion);
    TipoDato tipo_codigo = INT;
    list_add(tipos, &tipo_codigo);

    list_add(datos, &motivo);//envia el motivo de la interrupcion
    list_add(tipos, &tipo_codigo);

    enviar_paquete(cpu->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

t_cpu* obtener_cpu_libre(){
    t_cpu* cpu_libre = NULL;
    for (int i = 0; i < list_size(lista_cpus); i++) {
        t_cpu* cpu = list_get(lista_cpus, i);
        if (!cpu->ocupado) {
            cpu_libre = cpu;
            cpu->ocupado = true;
            break;
        }
    }
    return cpu_libre;
}

int cantidad_colas (t_list* algoritmos_colas){
    return list_size(algoritmos_colas);
}

void encolar_en_ready(t_pcb* pcb) {
    if (algoritmo_actual == MULTINIVEL) {
        if (pcb->prioridad_efectiva < 0 || pcb->prioridad_efectiva >= cantidad_niveles) {
            log_error(logger, "## %d - prioridad_efectiva (%d) fuera de rango, hay %d colas configuradas",
                      pcb->pid, pcb->prioridad_efectiva, cantidad_niveles);
            // Ajuste defensivo para no crashear; revisar la config si esto aparece en los logs
            pcb->prioridad_efectiva = cantidad_niveles - 1;
        }
        pthread_mutex_lock(&mutex_colas_multinivel);
        queue_push(colas_multinivel[pcb->prioridad_efectiva]->cola, pcb);
        pthread_mutex_unlock(&mutex_colas_multinivel);

        evaluar_desalojo_prioridad(pcb);

    } else {
        pthread_mutex_lock(&mutex_ready);
        list_add(estados->lista_ready, pcb);
        pthread_mutex_unlock(&mutex_ready);
    }
    log_info(logger, "## %d - Pasa a READY", pcb->pid);
    sem_post(&sem_ready);
}

// Busca (sin remover) un pcb por pid en EXEC o en la(s) cola(s) de Ready.
// Devuelve NULL si no está en ninguna (ej: bloqueado esperando otro mutex, en SLEEP, o ya no existe)
t_pcb* buscar_pcb_activo(int pid) {
    pthread_mutex_lock(&mutex_exec);
    for (int i = 0; i < list_size(estados->lista_exec); i++) {
        t_pcb* candidato = list_get(estados->lista_exec, i);
        if (candidato->pid == pid) {
            pthread_mutex_unlock(&mutex_exec);
            return candidato;
        }
    }
    pthread_mutex_unlock(&mutex_exec);

    if (algoritmo_actual == MULTINIVEL) {
        pthread_mutex_lock(&mutex_colas_multinivel);
        for (int nivel = 0; nivel < cantidad_niveles; nivel++) {
            t_list* elementos = colas_multinivel[nivel]->cola->elements;
            for (int i = 0; i < list_size(elementos); i++) {
                t_pcb* candidato = list_get(elementos, i);
                if (candidato->pid == pid) {
                    pthread_mutex_unlock(&mutex_colas_multinivel);
                    return candidato;
                }
            }
        }
        pthread_mutex_unlock(&mutex_colas_multinivel);
    } else {
        pthread_mutex_lock(&mutex_ready);
        for (int i = 0; i < list_size(estados->lista_ready); i++) {
            t_pcb* candidato = list_get(estados->lista_ready, i);
            if (candidato->pid == pid) {
                pthread_mutex_unlock(&mutex_ready);
                return candidato;
            }
        }
        pthread_mutex_unlock(&mutex_ready);
    }
    return NULL;
}

// Cambia la prioridad efectiva de un pcb y, si está físicamente sentado en una cola
// de Multinivel, lo reubica a la cola correspondiente. Si está en EXEC, solo actualiza el campo.
void reubicar_por_prioridad(t_pcb* pcb, int nueva_prioridad_efectiva) {
    if (pcb->prioridad_efectiva == nueva_prioridad_efectiva) return;

    if (algoritmo_actual == MULTINIVEL) {
        int nivel_anterior = pcb->prioridad_efectiva;
        t_list* elementos = colas_multinivel[nivel_anterior]->cola->elements;

        pthread_mutex_lock(&mutex_colas_multinivel);
        for (int i = 0; i < list_size(colas_multinivel[nivel_anterior]); i++) {
            if (list_get(colas_multinivel[nivel_anterior], i) == pcb) {
                list_remove(colas_multinivel[nivel_anterior], i);
                queue_push(colas_multinivel[nueva_prioridad_efectiva]->cola, pcb);
                break;
            }
        }
        // Si no lo encontró en ninguna cola (estaba en EXEC), no hay nada físico que mover
        pthread_mutex_unlock(&mutex_colas_multinivel);
    }

    pcb->prioridad_efectiva = nueva_prioridad_efectiva;
}

t_cpu* buscar_cpu_menor_prioridad(){
    t_cpu* peor_cpu = NULL;
    int peor_prioridad = -1;

    pthread_mutex_lock(&mutex_cpus);

    for(int i = 0; i < list_size(lista_cpus); i++){
        t_cpu* cpu = list_get(lista_cpus, i);
        if(!cpu->ocupado)
            continue;

        t_pcb* pcb = buscar_pcb_activo(cpu->pid_actual);

        if(pcb == NULL)
            continue;
        
        if(peor_cpu == NULL || pcb->prioridad_efectiva > peor_prioridad){  // Porque la prioridad maxima es 0
            peor_cpu = cpu;
            peor_prioridad = pcb->prioridad_efectiva;
        }
    }

    pthread_mutex_unlock(&mutex_cpus);

    return peor_cpu;
}



void evaluar_desalojo_prioridad(t_pcb* nuevo){
    if (algoritmo_actual != MULTINIVEL){
        return;
    }

    if(!configuracion->queue_preemption){
        return;
    }

    t_cpu* cpu = buscar_cpu_menor_prioridad();

    if(cpu == NULL){
        return;
    }

    t_pcb* en_ejecucion = buscar_pcb_activo(cpu->pid_actual);

    if(en_ejecucion == NULL){
        return;
    }

    if(nuevo->prioridad_efectiva < en_ejecucion->prioridad_efectiva){
        log_info(logger, " %d, Prioridad : %d - Desalojado por cola mas prioritaria por el proceso %d con prioridad %d",
            en_ejecucion->pid, en_ejecucion->prioridad_efectiva, nuevo->pid, nuevo->prioridad_efectiva);

        enviar_interrupcion(cpu->identificador, INTRP_PRIORIDAD);
    }

}