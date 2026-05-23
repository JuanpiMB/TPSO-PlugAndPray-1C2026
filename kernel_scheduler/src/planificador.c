#include "headers/planificador.h"

void* hilo_planificador_corto_plazo(void* args){
    int algoritmo = identificar_algoritmo_planificacion(configuracion->algoritmo_planificacion);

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

                // 6. Enviar a CPU (simula dispatch)
                enviar_pcb(proceso, cpu_libre->socket_cpu_dispatch, logger);
            }
            break;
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

void enviar_interrupcion(int identificador_cpu) {
    t_cpu* cpu = obtener_cpu_por_id(identificador_cpu);
    if (cpu == NULL) {
        log_error(logger, "Enviar interrupción: CPU %d no encontrada", cpu->identificador);
        return;
    }
    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = INTERRUPCION;
    list_add(datos, &codigo_operacion);
    TipoDato tipo_codigo = INT;
    list_add(tipos, &tipo_codigo);
    Paquete* paquete = crear_paquete(1, datos, tipos);
    size_t tamano_buffer = 0;
    uint8_t* buffer = serializar_paquete(paquete, &tamano_buffer);
    enviar_datos(cpu->socket_cpu_interrupt, buffer, tamano_buffer);
    free(buffer);
    free(paquete);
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














