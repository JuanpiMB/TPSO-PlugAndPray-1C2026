#include <headers/io_handler.h>
#include <headers/recursos.h>



void* manejar_io(t_IO* io) {
    Paquete* paquete = recibir_datos(io->socket, logger);
    if (paquete == NULL || paquete->campos[0].dato == NULL) {
    log_error(logger, "No se pudo identificar el IO en socket %d", io->socket);
    close(io->socket);
    free(io);
    return NULL;
    }

    int codigo_operacion = *(int*)paquete->campos[0].dato;
    char* tipo = (char*)paquete->campos[1].dato;
    eliminar_paquete(paquete);

    pthread_mutex_lock(&mutex_io_sockets);

    if (strcmp(tipo, "SLEEP") == 0) {
        socket_io_sleep = io->socket;
        log_info(logger, "IO SLEEP conectado en socket %d", io->socket);
    } else if (strcmp(tipo, "STDIN") == 0) {
        socket_io_stdin = io->socket;
        log_info(logger, "IO STDIN conectado en socket %d", io->socket);
    } else if (strcmp(tipo, "STDOUT") == 0) {
        socket_io_stdout = io->socket;
        log_info(logger, "IO STDOUT conectado en socket %d", io->socket);
    } else {
        log_warning(logger, "Tipo de IO desconocido: %s", tipo);
        pthread_mutex_unlock(&mutex_io_sockets);
        close(io->socket);
        free(io);
        return NULL;
    }
    pthread_mutex_unlock(&mutex_io_sockets);

    while(1){
        Paquete* respuesta = recibir_datos(io->socket, logger);
        if (respuesta == NULL) {
            log_error(logger, "IO %s se desconectó", tipo);
            // Limpiar socket global
            pthread_mutex_lock(&mutex_io_sockets);
            if (strcmp(tipo, "SLEEP") == 0) socket_io_sleep = -1;
            else if (strcmp(tipo, "STDIN") == 0) socket_io_stdin = -1;
            else if (strcmp(tipo, "STDOUT") == 0) socket_io_stdout = -1;
            pthread_mutex_unlock(&mutex_io_sockets);
            close(io->socket);
            free(io);
            return NULL;
        }

        int codigo_respuesta = *(int*)respuesta->campos[0].dato;

        switch (codigo_respuesta){
            case IO_SLEEP:{
                int pid = *(int*)respuesta->campos[1].dato;
                if(despertar_proceso(pid)){
                    log_info(logger, " %d Fin de SLEEP. Pasa a READY.", pid);
                }
                else {
                    log_error(logger, "El proceso (PID: %d) no se encontro en la lista de bloqueados", pid);
                }
                break;
            }
            case IO_STDOUT:{
                int pid = *(int*)respuesta->campos[1].dato;
                if(despertar_proceso(pid)){
                    log_info(logger, "## %d - Fin de STDOUT, pasa a READY", pid);
                }
                else {
                    log_error(logger, "El proceso (PID: %d) no se encontro en la lista de bloqueados", pid);
                }
                break;
            }
            case IO_STDIN:
            //    int pid = *(int*)respuesta->campos[1].dato;
            break;

        }
    }

}

bool despertar_proceso(int pid){
    t_pcb* pcb = buscar_pcb_por_pid(pid);

    if(pcb == NULL){
        log_error(logger, "No se encontro PCB por PID: %d", pcb->pid);
        return false;
    }

    bool exito;

    pthread_mutex_lock(&mutex_block);
    exito = list_remove_element(estados->lista_block, pcb);
    pthread_mutex_unlock(&mutex_block);

    if(exito){
        pthread_mutex_lock(&mutex_ready);
        list_add(estados->lista_ready, pcb);
        pthread_mutex_unlock(&mutex_ready);
    }
    
    free(pcb);
    return exito;
}