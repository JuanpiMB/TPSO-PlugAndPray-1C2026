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




void* hilo_planificador_corto_plazo(void* args){
    int algoritmo = identificar_algoritmo_planificacion(configuracion->planification_algorithm);

    switch (algoritmo)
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
                pthread_mutex_lock(&mutex_ready);
                t_pcb* proceso = NULL;
                int nivel_cola = -1;
                for (int i = 0; i < cantidad_colas(configuracion->queues_algorithms); i++) {
                    if (!list_is_empty(estados->lista_ready)) {
                        proceso = list_remove(estados->lista_ready, i);
                        nivel_cola = i;
                        break;
                    }
                }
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
                    log_error(logger, "ERROR: No hay CPU libre. Devolviendo proceso a Ready.");

                    // IMPORTANTE: Devolver el proceso a su cola original, no a cualquier lado
                    pthread_mutex_lock(&mutex_ready);
                    list_add_in_index(&estados->lista_ready[nivel_cola], 0, proceso);
                    pthread_mutex_unlock(&mutex_ready);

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
