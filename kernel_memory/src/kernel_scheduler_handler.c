#include "headers/kernel_scheduler_handler.h"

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
        switch (codigo_operacion) {
<<<<<<< HEAD
            case CREAR_PROCESO:
                log_info(logger, "CREAR_PROCESO: pid=%d, path=%s", 
                         *(int*)paquete->campos[1].dato, (char*)paquete->campos[2].dato);
=======
            case CREAR_PROCESO: {
                log_info(logger, "Código de operación CREAR_PROCESO recibido del kernel scheduler en socket %d", kernel_scheduler->socket);
>>>>>>> implemento_BLOCK/IO
                int pid = *(int*)paquete->campos[1].dato;
                char* path_programa = strdup((char*)paquete->campos[2].dato);
                t_contexto_proceso* contexto = crear_contexto_proceso(pid, path_programa);
<<<<<<< HEAD
                if (contexto == NULL) {
                    log_error(logger, "Error al crear contexto para PID %d", pid);
                    free(path_programa);
                    break;
                }
                list_add(lista_contextos, contexto);
                log_info(logger, "Contexto creado para PID %d", pid);
                free(path_programa);
=======
                if (contexto != NULL) {
                    list_add(lista_contextos, contexto);
                    log_info(logger, "## PID: %d - Proceso Creado", pid);
                } else {
                    log_error(logger, "Error al crear contexto para PID %d", pid);
                }
>>>>>>> implemento_BLOCK/IO
                break;
            }
            default:
<<<<<<< HEAD
                log_warning(logger, "Código desconocido: %d", codigo_operacion);
=======
                log_warning(logger, "Código de operación desconocido recibido del kernel scheduler en socket %d: %d",
                            kernel_scheduler->socket, codigo_operacion);
>>>>>>> implemento_BLOCK/IO
                break;
        }
        eliminar_paquete(paquete);
    }
    return NULL;
}

<<<<<<< HEAD
// Obtiene el programa (lista de instrucciones) desde el archivo
t_list* obtener_programa(char* path) {
    // Construir ruta completa
    char* path_completo = string_new();
    string_append(&path_completo, configuracion->scripts_basepath);
    string_append(&path_completo, path);
    
    log_info(logger, "Intentando abrir: %s", path_completo);
    FILE* archivo = fopen(path_completo, "r");
    free(path_completo);  // ya no lo necesitamos
    
    if (archivo == NULL) {
        log_error(logger, "No se pudo abrir el archivo %s", path);
        return NULL;
    }
    
    t_list* programa = list_create();
    char* linea = NULL;
    size_t len = 0;
    ssize_t read;
    
    while ((read = getline(&linea, &len, archivo)) != -1) {
        // Eliminar el '\n' final
        if (read > 0 && linea[read-1] == '\n')
            linea[read-1] = '\0';
        // Agregar una copia de la línea
        list_add(programa, strdup(linea));
    }
    free(linea);
    fclose(archivo);
    
    log_info(logger, "Archivo leído: %d instrucciones", list_size(programa));
=======
t_list* obtener_programa(char* path) {
    t_list* programa = list_create();
    if (programa == NULL) return NULL;

    // Construir ruta completa con separador
    char* path_completo = string_from_format("%s/%s", configuracion->scripts_basepath, path);
    if (path_completo == NULL) {
        log_error(logger, "Error al construir la ruta para %s", path);
        list_destroy(programa);
        return NULL;
    }

    FILE* archivo = fopen(path_completo, "r");
    if (archivo == NULL) {
        log_error(logger, "No se pudo abrir el archivo de pseudocódigo: %s", path_completo);
        free(path_completo);
        list_destroy(programa);
        return NULL;
    }

    char* linea = NULL;
    size_t len = 0;
    ssize_t read;
    while ((read = getline(&linea, &len, archivo)) != -1) {
        // Eliminar el salto de línea final
        if (read > 0 && linea[read - 1] == '\n')
            linea[read - 1] = '\0';
        char* linea_duplicada = strdup(linea);
        list_add(programa, linea_duplicada);
        linea = NULL;  // Libero para que getline asigne nueva memoria
        len = 0;
    }
    free(linea);
    fclose(archivo);
    free(path_completo);
>>>>>>> implemento_BLOCK/IO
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
    if (contexto == NULL) return NULL;
>>>>>>> implemento_BLOCK/IO
    contexto->pid = pid;
    inicializar_registros(contexto);
    contexto->programa = obtener_programa(path_programa);
    if (contexto->programa == NULL) {
        log_error(logger, "No se pudo cargar el programa para PID %d", pid);
        free(contexto);
        return NULL;
    }

    contexto->segmentos = list_create();
>>>>>>> implemento_BLOCK/IO
    return contexto;
}