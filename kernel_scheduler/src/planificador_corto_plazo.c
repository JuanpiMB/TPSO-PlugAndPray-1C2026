#include "headers/planificador_corto_plazo.h"
#include "headers/conexion.h"
#include <pthread.h>
#include <unistd.h>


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

    sem_post(&sem_planificador_listo);//avisa que ya se leyo el algoritmo planificador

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

                pthread_mutex_lock(&mutex_compactando);
                bool hay_compactacion = compactando;
                pthread_mutex_unlock(&mutex_compactando);

                if (hay_compactacion) {
                    pthread_mutex_unlock(&mutex_cpus);
                    pthread_mutex_lock(&mutex_ready);
                    list_add_in_index(estados->lista_ready, 0, proceso);
                    pthread_mutex_unlock(&mutex_ready);
                    sem_post(&sem_ready);
                    sem_post(&sem_cpus_libres);

                    // Espera real, sin polling — pero revalidando el flag por si el post
                    // que nos despertó pertenecía a una compactación anterior ya resuelta.
                    bool sigue_compactando;
                    do {
                        sem_wait(&sem_fin_compactacion);
                        pthread_mutex_lock(&mutex_compactando);
                        sigue_compactando = compactando;
                        pthread_mutex_unlock(&mutex_compactando);
                    } while (sigue_compactando);

                    continue;
                }

                t_cpu* cpu_libre = obtener_cpu_libre();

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
                pthread_mutex_lock(&cpu_libre->mutex_envio);
                enviar_pcb(proceso, cpu_libre->socket, logger);
                pthread_mutex_unlock(&cpu_libre->mutex_envio);
                pthread_mutex_unlock(&mutex_cpus);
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

                pthread_mutex_lock(&mutex_compactando);
                bool hay_compactacion = compactando;
                pthread_mutex_unlock(&mutex_compactando);

                if (hay_compactacion) {
                    pthread_mutex_unlock(&mutex_cpus);
                    pthread_mutex_lock(&mutex_ready);
                    list_add_in_index(estados->lista_ready, 0, proceso);
                    pthread_mutex_unlock(&mutex_ready);
                    sem_post(&sem_ready);
                    sem_post(&sem_cpus_libres);

                    // Espera real, sin polling — pero revalidando el flag por si el post
                    // que nos despertó pertenecía a una compactación anterior ya resuelta.
                    bool sigue_compactando;
                    do {
                        sem_wait(&sem_fin_compactacion);
                        pthread_mutex_lock(&mutex_compactando);
                        sigue_compactando = compactando;
                        pthread_mutex_unlock(&mutex_compactando);
                    } while (sigue_compactando);

                    continue;
                }

                t_cpu* cpu_libre = obtener_cpu_libre();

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
                pthread_mutex_lock(&cpu_libre->mutex_envio);
                enviar_pcb(proceso, cpu_libre->socket, logger);
                pthread_mutex_unlock(&cpu_libre->mutex_envio);
                pthread_mutex_unlock(&mutex_cpus);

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

                pthread_mutex_lock(&mutex_compactando);
                bool hay_compactacion = compactando;
                pthread_mutex_unlock(&mutex_compactando);

                if (hay_compactacion) {
                    pthread_mutex_unlock(&mutex_cpus);
                    pthread_mutex_lock(&mutex_ready);
                    list_add_in_index(estados->lista_ready, 0, proceso);
                    pthread_mutex_unlock(&mutex_ready);
                    sem_post(&sem_ready);
                    sem_post(&sem_cpus_libres);

                    // Espera real, sin polling — pero revalidando el flag por si el post
                    // que nos despertó pertenecía a una compactación anterior ya resuelta.
                    bool sigue_compactando;
                    do {
                        sem_wait(&sem_fin_compactacion);
                        pthread_mutex_lock(&mutex_compactando);
                        sigue_compactando = compactando;
                        pthread_mutex_unlock(&mutex_compactando);
                    } while (sigue_compactando);

                    continue;
                }

                t_cpu* cpu_libre = obtener_cpu_libre();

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
                pthread_mutex_lock(&cpu_libre->mutex_envio);
                enviar_pcb(proceso, cpu_libre->socket, logger);
                pthread_mutex_unlock(&cpu_libre->mutex_envio);
                pthread_mutex_unlock(&mutex_cpus);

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

bool enviar_interrupcion(int identificador_cpu, int motivo) {
    bool resultado;
    t_cpu* cpu = obtener_cpu_por_id(identificador_cpu);
    if (cpu == NULL) {
        log_error(logger, "Enviar interrupción: CPU %d no encontrada", identificador_cpu);
        return false;
    }
    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = INTERRUPCION;
    list_add(datos, &codigo_operacion);
    TipoDato tipo_codigo = INT;
    list_add(tipos, &tipo_codigo);

    list_add(datos, &motivo);//envia el motivo de la interrupcion
    list_add(tipos, &tipo_codigo);

    pthread_mutex_lock(&cpu->mutex_envio);
    resultado = enviar_paquete(cpu->socket, logger, datos, tipos);
    pthread_mutex_unlock(&cpu->mutex_envio);

    list_destroy(datos);
    list_destroy(tipos);

    return resultado;
}

t_cpu* obtener_cpu_libre(){
    t_cpu* cpu_libre = NULL;
    for (int i = 0; i < list_size(lista_cpus); i++) {
        t_cpu* cpu = list_get(lista_cpus, i);
        if (!cpu->ocupado) {
            cpu_libre = cpu;
            cpu->ocupado = true;
            cpu_libre->ejecutando_activamente = true;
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

        evaluar_desalojo_prioridad_ready(pcb);

    } else {
        pthread_mutex_lock(&mutex_ready);
        list_add(estados->lista_ready, pcb);
        pthread_mutex_unlock(&mutex_ready);
    }
    log_info(logger, "## %d - Pasa a READY", pcb->pid);
    sem_post(&sem_ready);
}

void encolar_en_ready_al_principio(t_pcb* pcb) {
    if (algoritmo_actual == MULTINIVEL) {
        if (pcb->prioridad_efectiva < 0 || pcb->prioridad_efectiva >= cantidad_niveles) {
            log_error(logger, "## %d - prioridad_efectiva (%d) fuera de rango, hay %d colas configuradas",
                      pcb->pid, pcb->prioridad_efectiva, cantidad_niveles);
            // Ajuste defensivo para no crashear; revisar la config si esto aparece en los logs
            pcb->prioridad_efectiva = cantidad_niveles - 1;
        }
        pthread_mutex_lock(&mutex_colas_multinivel);
        list_add_in_index(colas_multinivel[pcb->prioridad_efectiva]->cola->elements, 0, pcb);
        pthread_mutex_unlock(&mutex_colas_multinivel);

    } else {
        pthread_mutex_lock(&mutex_ready);
        list_add_in_index(estados->lista_ready, 0, pcb);
        pthread_mutex_unlock(&mutex_ready);
    }
    log_info(logger, "## %d - Pasa a READY", pcb->pid);
}

// Busca (sin remover) un pcb por pid en EXEC o en la(s) cola(s) de Ready.
// Devuelve NULL si no está en ninguna (ej: bloqueado esperando otro mutex, en SLEEP, en NEW, o ya no existe)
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

        pthread_mutex_lock(&mutex_colas_multinivel);
        t_list* elementos = colas_multinivel[nivel_anterior]->cola->elements;
        for (int i = 0; i < list_size(elementos); i++) {
            if (list_get(elementos, i) == pcb) {
                list_remove(elementos, i);
                queue_push(colas_multinivel[nueva_prioridad_efectiva]->cola, pcb);
                break;
            }
        }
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

void evaluar_desalojo_prioridad_ready(t_pcb* nuevo){
    if (algoritmo_actual != MULTINIVEL) return;

    if(!configuracion->queue_preemption) return;

    t_cpu* cpu = buscar_cpu_menor_prioridad();

    if(cpu == NULL) return;

    t_pcb* en_ejecucion = buscar_pcb_activo(cpu->pid_actual);

    if(en_ejecucion == NULL) return;

    if(nuevo->prioridad_efectiva < en_ejecucion->prioridad_efectiva){
        log_info(logger, "## (%d) Prioridad: %d - Desalojado por cola mas prioritaria por el proceso %d con prioridad %d",
            en_ejecucion->pid, en_ejecucion->prioridad_efectiva, nuevo->pid, nuevo->prioridad_efectiva);

        enviar_interrupcion(cpu->identificador, INTRP_PRIORIDAD);
    }
}

// Evalúa si un pcb que acaba de bajar su prioridad efectiva (ej. al liberar un mutex y recuperar su prioridad original) debería ceder la CPU a algún 
// proceso ya esperando en una cola de mejor prioridad. A diferencia de evaluar_desalojo_prioridad (que compara un PCB nuevo contra el peor CPU ocupado),
// acá el PCB que "empeoró" ya está en EXEC, así que hay que ver si sigue mereciendo quedarse.
void evaluar_desalojo_por_baja_prioridad_exec(t_pcb* pcb_bajado) {
    if (algoritmo_actual != MULTINIVEL) return;
    if (!configuracion->queue_preemption) return;

    // Buscar la CPU donde está corriendo pcb_bajado. Si no está en EXEC (por ejemplo, se bajó la prioridad de un proceso que estaba en otra cola,
    // no en ejecución), no hay nada que desalojar.
    t_cpu* cpu = NULL;
    pthread_mutex_lock(&mutex_cpus);
    for (int i = 0; i < list_size(lista_cpus); i++) {
        t_cpu* candidata = list_get(lista_cpus, i);
        if (candidata->ocupado && candidata->pid_actual == pcb_bajado->pid) {
            cpu = candidata;
            break;
        }
    }
    pthread_mutex_unlock(&mutex_cpus);

    if (cpu == NULL) return; // no está en EXEC

    pthread_mutex_lock(&mutex_colas_multinivel);
    bool hay_mejor_candidato = false;
    t_pcb* candidato_encontrado = NULL;
    for (int nivel = 0; nivel < pcb_bajado->prioridad_efectiva; nivel++) {
        t_list* elementos = colas_multinivel[nivel]->cola->elements;
        if (list_size(elementos) > 0) {
            hay_mejor_candidato = true;
            candidato_encontrado = list_get(elementos, 0); // el primero en esa cola, solo para el log
            break;
        }
    }
    pthread_mutex_unlock(&mutex_colas_multinivel);

    if (!hay_mejor_candidato) return;

    log_info(logger, "## (%d) Prioridad: %d - Desalojado por cola mas prioritaria por el proceso %d con prioridad %d",
        pcb_bajado->pid, pcb_bajado->prioridad_efectiva, candidato_encontrado->pid, candidato_encontrado->prioridad_efectiva);
    
    enviar_interrupcion(cpu->identificador, INTRP_PRIORIDAD);
}