#include <headers/kernel_scheduler_handler.h>

void* manejar_kernel_scheduler(t_kernel_scheduler* kernel_scheduler) {
    while (1) {
        Paquete* paquete = recibir_datos(kernel_scheduler->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos del kernel scheduler en socket %d", kernel_scheduler->socket);
            close(kernel_scheduler->socket);
            free(kernel_scheduler);
            return NULL;
        }
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion)
        {
            case CREAR_PROCESO:
                log_info(logger, "Código de operación CREAR_PROCESO recibido del kernel scheduler en socket %d", kernel_scheduler->socket);
                int pid = *(int*)paquete->campos[1].dato;
                char* path_programa = (char*)paquete->campos[2].dato;
                t_contexto_proceso* contexto = crear_contexto_proceso(pid, path_programa);
                list_add(lista_contextos, contexto);
                crear_tabla_segmentos(pid);
                break;
            default:
                log_warning(logger, "Código de operación desconocido recibido del kernel scheduler en socket %d: %d", kernel_scheduler->socket, codigo_operacion);
                break;
        }
    }
}

t_list* obtener_programa(char* path){
    t_list* programa = list_create();
    char* linea_codigo = malloc(sizeof(char)*100);
    char* path_carpeta = configuracion->scripts_basepath;
    char* path_completo = string_new();
    string_append(&path_completo, path_carpeta);
    string_append(&path_completo, path);
    FILE* archivo = fopen(path_completo, "r");
    size_t len = 0;
    ssize_t read;
    while((read = getline(&linea_codigo, &len, archivo)) != -1){
        list_add(programa,linea_codigo);
        linea_codigo = malloc(sizeof(char)*100);
    }
    free(linea_codigo);
    fclose(archivo);
    return programa;
}

void inicializar_registros(t_contexto_proceso* contexto) {
    contexto->registros.pc = 0;
    contexto->registros.ax = 0;
    contexto->registros.bx = 0;
    contexto->registros.cx = 0;
    contexto->registros.dx = 0;
    contexto->registros.eax = 0;
    contexto->registros.ebx = 0;
    contexto->registros.ecx = 0;
    contexto->registros.edx = 0;
    contexto->registros.si = 0;
    contexto->registros.di = 0;
}

t_contexto_proceso* crear_contexto_proceso(int pid, char* path_programa) {
    t_contexto_proceso* contexto = malloc(sizeof(t_contexto_proceso));
    contexto->pid = pid;
    inicializar_registros(contexto);
    contexto->programa = obtener_programa(path_programa);
    return contexto;
}