#include "headers/syshandler.h"
#include "headers/estructuras.h"

// Función auxiliar para remover un PCB de una lista por PID
static t_pcb* remover_pcb_de_lista(t_list* lista, int pid) {
    for (int i = 0; i < list_size(lista); i++) {
        t_pcb* pcb = list_get(lista, i);
        if (pcb->pid == pid) return list_remove(lista, i);
    }
    return NULL;
}

static void bloquear_proceso_en_io(t_cpu* cpu, const char* tipo_io, t_list* datos_extra, t_list* tipos_extra) {
    int pid = cpu->pid_actual;
    char key[16];
    snprintf(key, sizeof(key), "%d", pid);
    t_pcb* pcb = dictionary_get(procesos_por_pid, key);
    if (!pcb) {
        log_error(logger, "No se encontró PCB para PID %d", pid);
        return;
    }

    // Sacar de EXEC
    pthread_mutex_lock(&mutex_exec);
    t_pcb* pcb_rem = remover_pcb_de_lista(estados->lista_exec, pid);
    pthread_mutex_unlock(&mutex_exec);
    if (!pcb_rem) {
        log_error(logger, "PCB no estaba en EXEC");
        return;
    }

    // Marcar bloqueado y pasar a BLOCK
    pcb_rem->bloqueado_en = strdup(tipo_io);
    pthread_mutex_lock(&mutex_block);
    list_add(estados->lista_block, pcb_rem);
    pthread_mutex_unlock(&mutex_block);
    log_info(logger, "## (%d) Pasa del estado EXEC al estado BLOCK (IO: %s)", pid, tipo_io);

    // Obtener socket del IO
    int* socket_ptr = dictionary_get(io_sockets, (char*)tipo_io);
    if (!socket_ptr) {
        log_error(logger, "No hay IO de tipo %s", tipo_io);
    } else {
        int io_socket = *socket_ptr;
        // Armar paquete: código de operación, PID, y parámetros extra
        t_list* datos = list_create();
        t_list* tipos = list_create();
        int codigo_op = (strcmp(tipo_io, "SLEEP") == 0) ? IO_SLEEP :
                        (strcmp(tipo_io, "STDIN") == 0) ? IO_STDIN : IO_STDOUT;
        list_add(datos, &codigo_op);        list_add(tipos, &(TipoDato){INT});
        list_add(datos, &pid);              list_add(tipos, &(TipoDato){INT});
        // Agrego parámetros extra
        for (int i = 0; i < list_size(datos_extra); i++) {
            list_add(datos, list_get(datos_extra, i));
            list_add(tipos, list_get(tipos_extra, i));
        }
        enviar_paquete(io_socket, logger, datos, tipos);
        list_destroy(datos);
        list_destroy(tipos);
    }

    // Libero la CPU
    cpu->ocupado = false;
    cpu->pid_actual = -1;
    sem_post(&sem_cpus_libres);
}

// Syscalls concretas
void manejar_syscall_sleep(t_cpu* cpu, int tiempo_ms) {
    t_list* datos = list_create();
    t_list* tipos = list_create();
    list_add(datos, &tiempo_ms);    list_add(tipos, &(TipoDato){INT});
    bloquear_proceso_en_io(cpu, "SLEEP", datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

void manejar_syscall_stdin(t_cpu* cpu, uint32_t dir_logica, uint32_t tamanio) {
    // Por ahora solo uso el tamaño
    t_list* datos = list_create();
    t_list* tipos = list_create();
    list_add(datos, &tamanio);      list_add(tipos, &(TipoDato){UINT32});
    bloquear_proceso_en_io(cpu, "STDIN", datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

void manejar_syscall_stdout(t_cpu* cpu, uint32_t dir_logica, uint32_t tamanio) {
    t_list* datos = list_create();
    t_list* tipos = list_create();
    list_add(datos, &dir_logica);   list_add(tipos, &(TipoDato){UINT32});
    list_add(datos, &tamanio);      list_add(tipos, &(TipoDato){UINT32});
    bloquear_proceso_en_io(cpu, "STDOUT", datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

// Desbloqueo al recibir respuesta del IO
void desbloquear_proceso(int pid, int codigo_io) {
    char key[16];
    snprintf(key, sizeof(key), "%d", pid);
    t_pcb* pcb = dictionary_get(procesos_por_pid, key);
    if (!pcb) {
        log_error(logger, "desbloquear_proceso: No existe PCB %d", pid);
        return;
    }

    // Remover de BLOCK
    pthread_mutex_lock(&mutex_block);
    t_pcb* pcb_rem = NULL;
    for (int i = 0; i < list_size(estados->lista_block); i++) {
        t_pcb* p = list_get(estados->lista_block, i);
        if (p->pid == pid) {
            pcb_rem = list_remove(estados->lista_block, i);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_block);

    if (!pcb_rem) {
        log_error(logger, "desbloquear_proceso: PID %d no estaba en BLOCK", pid);
        return;
    }

    // Liberar el string de bloqueado_en (si existe)
    if (pcb_rem->bloqueado_en) {
        free(pcb_rem->bloqueado_en);
        pcb_rem->bloqueado_en = NULL;
    }

    // Mover a READY
    pthread_mutex_lock(&mutex_ready);
    list_add(estados->lista_ready, pcb_rem);
    pthread_mutex_unlock(&mutex_ready);

    log_info(logger, "## (%d) finalizó IO y pasa a READY", pid);
    sem_post(&sem_ready);
}

// por ahora solo las defino
void manejar_syscall_mutex_create(t_cpu* cpu, char* nombre) { /* TODO */ }
void manejar_syscall_mutex_lock(t_cpu* cpu, char* nombre) { /* TODO */ }
void manejar_syscall_mutex_unlock(t_cpu* cpu, char* nombre) { /* TODO */ }
void manejar_syscall_mem_alloc(t_cpu* cpu, int id, int tam) { /* TODO */ }
void manejar_syscall_mem_free(t_cpu* cpu, int id) { /* TODO */ }
void manejar_syscall_exit(t_cpu* cpu) { /* TODO */ }