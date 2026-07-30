#include <headers/io_handler.h>


void* manejar_io(t_IO* io) {
    log_info(logger, "Manejando conexión con IO en socket %d", io->socket);    

    char* tipo_impr;
    if (io->tipo == IO_STDIN) tipo_impr = "IO STDIN";
    else if (io->tipo == IO_STDOUT) tipo_impr = "IO STDOUT";
    else if (io->tipo == IO_SLEEP) tipo_impr = "IO SLEEP";
    else tipo_impr = "Desconocido";
    log_info(logger, "Nueva IO conectada, de tipo: %s", tipo_impr);

    while(1){
        Paquete* respuesta = recibir_datos(io->socket, logger);
        if (respuesta == NULL) {
            pthread_mutex_lock(&mutex_ios);
            switch (io->tipo) {//para cerrar la io que se desconecto
                case IO_STDIN:  
                    if (io_stdin == io) io_stdin = NULL;
                    break;
                case IO_STDOUT:
                    if (io_stdout == io) io_stdout = NULL;
                    break;
                case IO_SLEEP:
                    if (io_sleep == io) io_sleep = NULL;
                    break;
            }
            pthread_mutex_unlock(&mutex_ios);

            log_error(logger, "IO se desconectó");
            close(io->socket);
            free(io);
            return NULL;
        }

        int codigo_respuesta = *(int*)respuesta->campos[0].dato;

        switch (codigo_respuesta){
            case FIN_SLEEP:{
                int pid = *(int*)respuesta->campos[1].dato;
                if(despertar_proceso(pid)){
                    log_info(logger, " %d Fin de SLEEP. Pasa a READY.", pid);
                }
                else {
                    log_error(logger, "El proceso (PID: %d) no se encontro en la lista de bloqueados", pid);
                }
                break;
            }
            case FIN_STDOUT:{
                int pid = *(int*)respuesta->campos[1].dato;
                if(despertar_proceso(pid)){
                    log_info(logger, "## %d - Fin de STDOUT, pasa a READY", pid);
                }
                else {
                    log_error(logger, "El proceso (PID: %d) no se encontro en la lista de bloqueados", pid);
                }
                break;
            }
            case FIN_STDIN:{ 
               int pid = *(int*)respuesta->campos[1].dato;
               void* buffer = respuesta->campos[2].dato;
               int tamano = (int)respuesta->campos[2].tamano;

               t_pedido_stdin* pedido = buscar_pedido_stdin(pid);
                if(pedido == NULL){
                    log_error(logger, "No se ha podido encontrar el proceso (PID: %d) en lista de STDIN", pid);
                    break;
                }

                envio_paquete_escritura_KM(pid, pedido->direccion_fisica, tamano, buffer);
                eliminar_pedido_stdin(pid);
                break;
            }

        }
        eliminar_paquete(respuesta);
    }
    return NULL;
}

bool despertar_proceso(int pid){
    t_pcb* pcb = buscar_pcb_por_pid(pid);

    if (pcb == NULL) {
        log_error(logger, "No se encontro PCB por PID: %d", pid);
        return false;
    }

    pthread_mutex_lock(&mutex_block);
    bool exito = list_remove_element(estados->lista_block, pcb);
    pthread_mutex_unlock(&mutex_block);

    if (exito) {
        log_info(logger, "## %d - Pasa del estado BLOCKED al estado READY", pid);
        encolar_en_ready(pcb);
    }
    return exito;
}

void envio_paquete_escritura_KM(int pid, int dirFisica, int tam, char* texto){
    t_list* lista_datos = list_create();
    t_list* lista_tipos = list_create();
    int tipo_int = INT;
    int tipo_raw = RAW_BUFFER;
    int codigo_operacion = PEDIDO_ESCRITURA_IO;

    t_raw_buffer raw;
    raw.buffer = texto;
    raw.tam = tam;

    list_add(lista_datos, &codigo_operacion);
    list_add(lista_tipos, &tipo_int);

    list_add(lista_datos, &pid);
    list_add(lista_tipos, &tipo_int);

    list_add(lista_datos, &dirFisica);
    list_add(lista_tipos, &tipo_int);

    list_add(lista_datos, &tam);
    list_add(lista_tipos, &tipo_int);

    list_add(lista_datos, &raw);
    list_add(lista_tipos, &tipo_raw);

    enviar_paquete(kernel_memory->socket, logger, lista_datos, lista_tipos);

    list_destroy(lista_datos);
    list_destroy(lista_tipos);
}