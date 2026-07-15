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
        int pid;
        int id_segmento;
        int tam_segmento;
        int direccion_logica;
        t_direccion_logica* dir_logica;
        switch (codigo_operacion)
        {
            case CREAR_PROCESO:
                log_info(logger, "Código de operación CREAR_PROCESO recibido del kernel scheduler en socket %d", kernel_scheduler->socket);
                pid = *(int*)paquete->campos[1].dato;
                char* path_programa = (char*)paquete->campos[2].dato;
                t_contexto_proceso* contexto = crear_contexto_proceso(pid, path_programa);
                if (contexto == NULL) {
                    log_error(logger, "Error al crear contexto para PID %d", pid);
                    free(path_programa);
                    break;
                }
                list_add(lista_contextos, contexto);
                crear_tabla_segmentos(pid);
                break;
            case CREAR_SEGMENTO:
                pid = *(int*)paquete->campos[1].dato;
                id_segmento = *(int*)paquete->campos[2].dato;
                tam_segmento = *(int*)paquete->campos[3].dato;
                log_info(logger, "Código de operación CREAR_SEGMENTO recibido del kernel scheduler en socket %d: pid=%d, id_segmento=%d, tam_segmento=%d", kernel_scheduler->socket, pid, id_segmento, tam_segmento);
                asignar_segmento(tam_segmento, pid, id_segmento);
                break;
            case COMPACTACION:
                compactacion();
                break;
            case ELIMINAR_SEGMENTO:
                pid = *(int*)paquete->campos[1].dato;
                id_segmento = *(int*)paquete->campos[2].dato;
                log_info(logger, "Código de operación ELIMINAR_SEGMENTO recibido del kernel scheduler en socket %d: pid=%d, id_segmento=%d", kernel_scheduler->socket, pid, id_segmento);
                eliminar_segmento(pid, id_segmento);
                break;
            case ELIMINAR_PROCESO:
                pid = *(int*)paquete->campos[1].dato;
                log_info(logger, "Código de operación ELIMINAR_PROCESO recibido del kernel scheduler en socket %d: pid=%d", kernel_scheduler->socket, pid);
                eliminar_proceso(pid);
                break;
            case PEDIDO_LECTURA_IO:
                pid = *(int*)paquete->campos[1].dato;
                direccion_logica = *(int*)paquete->campos[2].dato;
                int tam = *(int*)paquete->campos[3].dato;
                dir_logica = crear_direccion_logica(direccion_logica);
                leer_en_memoria(dir_logica, pid, tam, LEER_DE_MEMORIA_IO);
                free(dir_logica);
                break;
            case PEDIDO_ESCRITURA_IO:
                pid = *(int*)paquete->campos[1].dato;
                direccion_logica = *(int*)paquete->campos[2].dato;
                tam = *(int*)paquete->campos[3].dato;
                char* datos = (char*)paquete->campos[4].dato;
                dir_logica = crear_direccion_logica(direccion_logica);
                escribir_en_memoria(dir_logica, datos, tam, pid);
                free(dir_logica);
                break;
            case PONER_SWAP:
                pid = *(int*)paquete->campos[1].dato;
                log_info(logger, "Código de operación PONER_SWAP recibido del kernel scheduler en socket %d: pid=%d", kernel_scheduler->socket, pid);
                pedir_segmentos_para_mover_a_swap(pid);
                break;
            case SACAR_SWAP:
                pid = *(int*)paquete->campos[1].dato;
                log_info(logger, "Código de operación SACAR_SWAP recibido del kernel scheduler en socket %d: pid=%d", kernel_scheduler->socket, pid);
                break;
            default:
                log_warning(logger, "Código desconocido: %d", codigo_operacion);
                break;
        }
        eliminar_paquete(paquete);
    }
    return NULL;
}

// Obtiene el programa (lista de instrucciones) desde el archivo
t_list* obtener_programa(char* path){
    // Construir ruta completa
    t_list* programa = list_create();
    char* linea_codigo = malloc(sizeof(char)*100);
    char* path_carpeta = configuracion->scripts_basepath;
    char* path_completo = string_new();
    string_append(&path_completo, path_carpeta);
    string_append(&path_completo, path);
    
    log_info(logger, "Intentando abrir: %s", path_completo);
    FILE* archivo = fopen(path_completo, "r");
    free(path_completo);  // ya no lo necesitamos
    
    if (archivo == NULL) {
        log_error(logger, "No se pudo abrir el archivo %s", path);
        return NULL;
    }
    
    char* linea = NULL;
    size_t len = 0;
    ssize_t read;
    
    while ((read = getline(&linea, &len, archivo)) != -1) {
        // Eliminar el '\n' final
        if (read > 0 && linea[read-1] == '\n') linea[read-1] = '\0';
        // Agregar una copia de la línea
        list_add(programa, strdup(linea));
        linea = malloc(sizeof(char)*100);
    }
    free(linea);
    fclose(archivo);
    
    log_info(logger, "Archivo leído: %d instrucciones", list_size(programa));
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
    if (!contexto) {
        log_error(logger, "No se pudo asignar memoria para contexto");
        return NULL;
    }
    contexto->pid = pid;
    inicializar_registros(contexto);
    contexto->programa = obtener_programa(path_programa);
    if (contexto->programa == NULL) {
        log_error(logger, "No se pudo cargar el programa para PID %d", pid);
        free(contexto);
        return NULL;
    }
    return contexto;
}

t_contexto_proceso* obtener_contexto_proceso(int pid) {
    bool _es_pid(void* ptr){
        t_contexto_proceso* contexto = (t_contexto_proceso*) ptr;
        return contexto->pid == pid;
    }
    return list_find(lista_contextos, _es_pid);
}

void eliminar_proceso(int pid){
    t_contexto_proceso* contexto = obtener_contexto_proceso(pid);
    list_remove_element(lista_contextos, contexto);
    list_destroy(contexto->programa);
    free(contexto);
    t_tabla_segmentos* tabla = obtener_tabla_segmentos(pid);
    t_list* segmentos = tabla->segmentos;
    for (int i = 0; i < list_size(segmentos); i++){
        t_segmento* segmento = list_get(segmentos, i);
        eliminar_segmento(pid, segmento->id);
    }
    list_destroy(segmentos);
    list_remove_element(lista_tablas_segmentos, tabla);
    free(tabla);
}