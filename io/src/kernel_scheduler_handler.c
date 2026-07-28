#include <headers/kernel_scheduler_handler.h>

int socket_io_sleep = -1;
int socket_io_stdin = -1;
int socket_io_stdout = -1;
pthread_mutex_t mutex_io_sockets = PTHREAD_MUTEX_INITIALIZER;

void* manejar_kernel_scheduler(t_kernel_scheduler* kernel_scheduler) {
     log_info(logger, "Manejando conexión con Kernel Scheduler en socket %d", kernel_scheduler->socket);
     enviar_identificacion_modulo(kernel_scheduler->socket, NUEVA_IO, logger, tipo);
     while (1) {
        Paquete* paquete = recibir_datos(kernel_scheduler->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos de Kernel Scheduler en socket %d", kernel_scheduler->socket);
            close(kernel_scheduler->socket);
            free(kernel_scheduler);
            return NULL;
        }
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion)
        {
            case IO_SLEEP:{
                int pid = *(int*)paquete->campos[1].dato;
                log_info(logger, "Kernel Scheduler solicitó operación de IO_SLEEP en socket %d, PID: %d", kernel_scheduler->socket, pid);
                int tiempo_sleep = *(int*)paquete->campos[2].dato;
                log_info(logger, "Duración del sleep solicitada por Kernel Scheduler: %d segundos", tiempo_sleep);
                usleep(tiempo_sleep*1000);
                log_info(logger, "Sleep completado para Kernel Scheduler en socket %d", kernel_scheduler->socket);
                enviar_fin_sleep(kernel_scheduler->socket);
                break;
                }
            case IO_STDIN:{
                int pid = *(int*)paquete->campos[1].dato;
                log_info(logger, "Kernel Scheduler solicitó operación de IO_STDIN en socket %d, PID: %d", kernel_scheduler->socket, pid);
                int tam_bytes = *(int*)paquete->campos[2].dato;
                log_info(logger, "Tamaño máximo de bytes para entrada de teclado solicitado por Kernel Scheduler: %d bytes", tam_bytes);
                char* input = recibir_input_teclado(tam_bytes);
                enviar_input_teclado(kernel_scheduler->socket, pid, input);
                //free(input); Ya se esta liberando en la propia funcion
                break;
                }
            case IO_STDOUT:{ 
                int pid = *(int*)paquete->campos[1].dato;
                log_info(logger, "Kernel Scheduler solicitó operación de IO_STDOUT en socket %d, PID: %d", kernel_scheduler->socket, pid);
                char* mensaje_stdout = (char*)paquete->campos[2].dato;
                log_info(logger, "Mensaje recibido para IO_STDOUT: %s", mensaje_stdout);
                printf("%s", mensaje_stdout);
                enviar_fin_stdout(kernel_scheduler->socket, pid);
                break;
                }
            default:
                log_warning(logger, "Código de operación desconocido recibido de Kernel Scheduler en socket %d: %d", kernel_scheduler->socket, codigo_operacion);
                break;
        }
    }
}

char* recibir_input_teclado(int tam_bytes){
    char *input = string_new();
    string_append(&input,readline(">"));
    int len_input = string_length(input);
    if(len_input > tam_bytes){
        log_warning(logger, "El comando ingresado excede el tamaño máximo permitido de %d bytes. Se truncará el comando a %d bytes.", tam_bytes, tam_bytes);
        input[tam_bytes] = '\0';
        log_info(logger, "Comando truncado: %s", input);
    }
    else if (len_input < tam_bytes) {
        char* end_string = string_new();
        for (int i = len_input; i < tam_bytes; i++) {
            string_append(&end_string, "\0");
        }
        log_info(logger, "Comando ingresado: %s", input);
        free(end_string);
    }

    return input;
}

void enviar_input_teclado(int socket, int pid, char* input_teclado){
    int codigo_operacion = IO_STDIN;
    char* input = input_teclado;
    int tipo_int = INT;
    t_list* datos_respuesta = list_create();
    t_list* tipos_respuesta = list_create();
    list_add(datos_respuesta, &codigo_operacion);
    list_add(tipos_respuesta, (void*)INT);
    list_add(datos_respuesta, &pid);
    list_add(tipos_respuesta, &tipo_int);
    list_add(datos_respuesta, input);
    list_add(tipos_respuesta, (void*)CHAR_PTR);
    enviar_paquete(socket, logger, datos_respuesta, tipos_respuesta);
    list_destroy(datos_respuesta);
    list_destroy(tipos_respuesta);
    free(input);
}

void enviar_fin_sleep(int socket){
    int codigo_operacion = IO_SLEEP;
    t_list* datos_respuesta = list_create();
    t_list* tipos_respuesta = list_create();
    list_add(datos_respuesta, &codigo_operacion);
    list_add(tipos_respuesta, (void*)INT);
    enviar_paquete(socket, logger, datos_respuesta, tipos_respuesta);
    list_destroy(datos_respuesta);
    list_destroy(tipos_respuesta);
}

void enviar_fin_stdout(int socket, int pid){
    int codigo_operacion = IO_STDOUT;

    t_list* datos_respuesta = list_create();
    t_list* tipos_respuesta = list_create();

    int tipo = INT;

    list_add(datos_respuesta, &codigo_operacion);
    list_add(tipos_respuesta, &tipo);

    list_add(datos_respuesta, &pid);
    list_add(tipos_respuesta, &tipo);

    enviar_paquete(socket, logger, datos_respuesta, tipos_respuesta);

    list_destroy(datos_respuesta);
    list_destroy(tipos_respuesta);
}