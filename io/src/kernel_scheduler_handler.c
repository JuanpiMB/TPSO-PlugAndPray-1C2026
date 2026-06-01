#include <headers/kernel_scheduler_handler.h>
#include <readline/readline.h>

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
        switch (codigo_operacion) {
            case IO_SLEEP:
            {
                int pid = *(int*)paquete->campos[1].dato;
                int tiempo_sleep = *(int*)paquete->campos[2].dato;
                log_info(logger, "## PID: %d - Haciendo sleep por %d milisegundos.", pid, tiempo_sleep);
                usleep(tiempo_sleep * 1000);
                enviar_fin_sleep(kernel_scheduler->socket, pid);
                break;
            }
            case IO_STDIN:
            {
                int pid = *(int*)paquete->campos[1].dato;
                int tam_bytes = *(int*)paquete->campos[2].dato;
                log_info(logger, "## PID: %d - Ingrese %d caracteres:", pid, tam_bytes);
                char* input = recibir_input_teclado(tam_bytes);
                enviar_input_teclado(kernel_scheduler->socket, pid, input);
                free(input);
                break;
            }
            case IO_STDOUT:
            {
                int pid = *(int*)paquete->campos[1].dato;
                char* mensaje = (char*)paquete->campos[3].dato;
                log_info(logger, "## PID: %d - %s", pid, mensaje);
                printf("%s\n", mensaje);
                enviar_fin_stdout(kernel_scheduler->socket, pid);
                break;
            }
            default:
                log_warning(logger, "Código de operación desconocido: %d", codigo_operacion);
                break;
        }
        eliminar_paquete(paquete);
    }
}

char* recibir_input_teclado(int tam_bytes) {
    char *input = readline("> ");
    int len = strlen(input);
    if (len > tam_bytes) {
        log_warning(logger, "El comando excede %d bytes, se trunca.", tam_bytes);
        input[tam_bytes] = '\0';
    } else if (len < tam_bytes) {
        input = realloc(input, tam_bytes + 1);
        memset(input + len, 0, tam_bytes - len + 1);
    }
    return input;
}

void enviar_input_teclado(int socket, int pid, char* input_teclado) {
    int codigo = IO_STDIN;
    t_list* datos = list_create();
    t_list* tipos = list_create();
    list_add(datos, &codigo);           
    list_add(tipos, &(TipoDato){INT});
    list_add(datos, &pid);              
    list_add(tipos, &(TipoDato){INT});
    list_add(datos, input_teclado);     
    list_add(tipos, &(TipoDato){CHAR_PTR});
    enviar_paquete(socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

void enviar_fin_sleep(int socket, int pid) {
    int codigo = IO_SLEEP;
    t_list* datos = list_create();
    t_list* tipos = list_create();
    list_add(datos, &codigo);           
    list_add(tipos, &(TipoDato){INT});
    list_add(datos, &pid);             
    list_add(tipos, &(TipoDato){INT});
    enviar_paquete(socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

void enviar_fin_stdout(int socket, int pid) {
    int codigo = IO_STDOUT;
    t_list* datos = list_create();
    t_list* tipos = list_create();
    list_add(datos, &codigo);           
    list_add(tipos, &(TipoDato){INT});
    list_add(datos, &pid);              
    list_add(tipos, &(TipoDato){INT});
    enviar_paquete(socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}