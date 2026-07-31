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
        int direccion_fisica;
        switch (codigo_operacion)
        {
            case CREAR_PROCESO:
                log_info(logger, "Código de operación CREAR_PROCESO recibido del kernel scheduler en socket %d", kernel_scheduler->socket);
                pid = *(int*)paquete->campos[1].dato;
                char* path_programa = (char*)paquete->campos[2].dato;
                t_contexto_proceso* contexto = crear_contexto_proceso(pid, path_programa);
                if (contexto == NULL) {
                    log_error(logger, "Error al crear contexto para PID %d", pid);
                    enviar_confirmacion_proceso_creado(kernel_scheduler->socket, pid, false);
                    break;
                }
                list_add(lista_contextos, contexto);
                crear_tabla_segmentos(pid);

                log_info(logger, "## PID: %d - Proceso Creado", pid);
                enviar_confirmacion_proceso_creado(kernel_scheduler->socket, pid, true);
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
                if (hilos_esperando_compactacion > 0) {
                    sem_post(&sem_esperar_compactacion);
                }
                avisar_fin_de_compactacion_a_scheduler();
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
                direccion_fisica = *(int*)paquete->campos[2].dato;
                int tam = *(int*)paquete->campos[3].dato;
                leer_en_memoria(direccion_fisica, pid, tam, LEER_DE_MEMORIA_IO);
                break;
            case PEDIDO_ESCRITURA_IO:
                pid = *(int*)paquete->campos[1].dato;
                direccion_fisica = *(int*)paquete->campos[2].dato;
                tam = *(int*)paquete->campos[3].dato;
                char* datos = (char*)paquete->campos[4].dato;
                escribir_en_memoria(direccion_fisica, datos, tam, pid);
                avisar_fin_escritura_io(pid);
                break;
            case PONER_SWAP:
                pid = *(int*)paquete->campos[1].dato;
                log_info(logger, "Código de operación PONER_SWAP recibido del kernel scheduler en socket %d: pid=%d", kernel_scheduler->socket, pid);
                pedir_segmentos_para_mover_a_swap(pid);
                break;
            case SACAR_SWAP:
                pid = *(int*)paquete->campos[1].dato;
                crear_hilo_desuspension(pid);
                break;
            default:
                log_warning(logger, "Código desconocido: %d", codigo_operacion);
                break;
        }
        eliminar_paquete(paquete);
    }
    return NULL;
}

t_list* obtener_programa(char* path){
    t_list* programa = list_create();
    char* linea_codigo = NULL;
    char* path_carpeta = configuracion->scripts_basepath;
    char* path_completo = string_new();
    string_append(&path_completo, path_carpeta);
    string_append(&path_completo, path);
    FILE* archivo = fopen(path_completo, "r");
    free(path_completo);
    size_t len = 0;
    ssize_t read;
    while((read = getline(&linea_codigo, &len, archivo)) != -1){
        list_add(programa,linea_codigo);
        linea_codigo = NULL;
        len = 0;
    }
    //free(linea_codigo); No es necesario liberarlo porque estaria vacio (=NULL)
    fclose(archivo);
    //free(path_completo);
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
    list_destroy_and_destroy_elements(contexto->programa, free);
    free(contexto);
    t_tabla_segmentos* tabla = obtener_tabla_segmentos(pid);
    t_list* segmentos = tabla->segmentos;
    while(list_size(segmentos) > 0){
        t_segmento* segmento = list_get(tabla->segmentos, 0);
        eliminar_segmento(pid, segmento->id);
    }

    list_destroy(segmentos);

    for (int i = 0; i < list_size(tabla->bloques_segmentos); i++) {
        t_bloque_segmento* bloque_segmento = list_get(tabla->bloques_segmentos, i);
        marcar_bloque_libre(bloque_segmento->num_bloque);
    }
    list_destroy_and_destroy_elements(tabla->bloques_segmentos, free);
    list_remove_element(lista_tablas_segmentos, tabla);
    free(tabla);
}

void avisar_fin_de_compactacion_a_scheduler() {
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = FIN_COMPACTACION;
    int tipo_codigo = INT;
    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo);
    enviar_paquete(kernel_scheduler->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

void avisar_fin_escritura_io(int pid){
    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo = RESPUESTA_ESCRITURA_IO;
    int tipo_int = INT;

    list_add(datos, &codigo);
    list_add(tipos, &tipo_int);

    list_add(datos, &pid);
    list_add(tipos, &tipo_int);

    enviar_paquete(kernel_scheduler->socket, logger, datos, tipos);

    list_destroy(datos);
    list_destroy(tipos);
}

void enviar_confirmacion_proceso_creado(int socket_scheduler, int pid, bool exito) {
    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = CONFIRMACION_CREAR_PROCESO; // nuevo código, agregalo a tu enum compartido
    TipoDato tipo_int = INT;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_int);
    list_add(datos, &pid);
    list_add(tipos, &tipo_int);
    int exito_int = (int) exito;
    list_add(datos, &exito_int);
    list_add(tipos, &tipo_int);

    enviar_paquete(socket_scheduler, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}