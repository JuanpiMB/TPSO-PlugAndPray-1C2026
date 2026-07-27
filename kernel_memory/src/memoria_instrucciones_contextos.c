#include <headers/memoria_instrucciones_contextos.h>

// Funcion principal para manejar las peticiones de la CPU en la memoria de instrucciones y contextos

void memoria_instrucciones_contextos_peticiones_cpu(t_cpu* cpu) {

    Paquete* paquete = NULL;
    int pid = 0;
    char* pid_str = NULL;
    t_contexto_proceso* contexto = NULL;
    t_segmento* segmento = NULL;
    int id_segmento = 0;

    while(cpu->conectada){

        paquete = recibir_datos(cpu->socket, logger);
        if(paquete == NULL){
            goto desconexion_de_cpu;
        }

        int codigo_operacion = *(int*)paquete->campos[0].dato;

        switch (codigo_operacion)
        {
            case PEDIDO_INSTRUCCION:

                pid = *(int*)paquete->campos[1].dato;
                int pc = *(int*)paquete->campos[2].dato;

                pid_str = string_itoa(pid);

                pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                contexto = dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str);
                if (contexto == NULL) {
                    goto error_de_contexto;
                }

                pthread_mutex_lock(&contexto->mutex_contexto);

                pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                char* instruccion = obtener_instruccion(contexto, pc);
                if(instruccion == NULL){
                    log_error(logger, "Instrucción no encontrada para proceso con PID %d en CPU socket %d", pid, cpu->socket);
                    pthread_mutex_unlock(&contexto->mutex_contexto);
                    goto limpieza_paquete;
                }

                pthread_mutex_unlock(&contexto->mutex_contexto);

                enviar_instruccion(cpu->socket, instruccion);

                break;
            
            case PEDIDO_CONTEXTO:

                pid = *(int*)paquete->campos[1].dato;

                pid_str = string_itoa(pid);

                pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                contexto = dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str);
                if (contexto == NULL) {
                    goto error_de_contexto;
                }

                pthread_mutex_lock(&contexto->mutex_contexto);

                pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                enviar_contexto(contexto, cpu->socket, logger);
            
                pthread_mutex_unlock(&contexto->mutex_contexto);

                break;

            case ACTUALIZAR_CONTEXTO:

                pid = *(int*)paquete->campos[1].dato;
                pid_str = string_itoa(pid);

                pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                contexto = dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str);
                if (contexto == NULL) {
                    goto error_de_contexto;
                }

                pthread_mutex_lock(&contexto->mutex_contexto);

                pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                actualizar_contexto(paquete, contexto);

                pthread_mutex_unlock(&contexto->mutex_contexto);

                log_info(logger, "Contexto de proceso con PID %d actualizado desde CPU socket %d", pid, cpu->socket);

                break;

            case PEDIDO_DATOS_SEGMENTO:

                pid = *(int*)paquete->campos[1].dato;
                id_segmento = *(int*)paquete->campos[2].dato;

                pid_str = string_itoa(pid);

                pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                t_contexto_proceso* contexto = dictionary_get(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str);
                if (contexto == NULL) {
                    log_error(logger, "No se encontró el contexto para PID %d en la memoria de datos y usuario", pid);
                    pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);
                    goto limpieza_paquete;
                }
                
                pthread_mutex_lock(&contexto->mutex_contexto);

                pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                segmento = obtener_segmento(id_segmento, contexto->tabla_segmentos->segmentos);
                if (segmento == NULL) {
                    log_error(logger, "No se encontró el segmento con ID %d para PID %d en la memoria de datos y usuario", id_segmento, pid);
                    pthread_mutex_unlock(&contexto->mutex_contexto);
                    goto limpieza_paquete;
                }

                enviar_datos_segmento(cpu->socket, segmento, logger);

                pthread_mutex_unlock(&contexto->mutex_contexto);

                break;

            default:
                log_warning(logger, "Código de operación desconocido recibido de la CPU en socket %d: %d", cpu->socket, codigo_operacion);
                pid = -1;
                goto limpieza_paquete;
        }

        free(pid_str);
        pid_str = NULL;

        eliminar_paquete(paquete);
        paquete = NULL;
    }

    return;

    desconexion_de_cpu:

        list_remove_element(memoria_instrucciones_contextos->lista_cpus, cpu);

        log_info(logger, "CPU desconectada en socket %d", cpu->socket);

        close(cpu->socket);
        free(cpu);

        return;

    error_de_contexto:

        log_error(logger, "Error de contexto para proceso con PID %d en CPU socket %d", pid, cpu->socket);
        pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

    limpieza_paquete:

        eliminar_paquete(paquete);

    avisar_error_cpu:

        avisar_error_cpu(cpu->socket, pid);

    avisar_error_scheduler:

        avisar_error_scheduler(pid);

    limpiar_contexto:

        if (contexto != NULL) {
            eliminar_proceso(pid_str);

            free(pid_str);

            return;
        }
        
        free(pid_str);
    generar_nuevo_hilo_cpu:

        generar_hilo_nueva_cpu_memoria_instrucciones_contextos(cpu);

        return;
}

//-------------------------------------------------------------------------------------------------------------------------------------------------------------
// Funcion principal para manejar las peticiones del kernel scheduler en la memoria de instrucciones y contextos

void memoria_instrucciones_contextos_peticiones_kernel_scheduler(t_kernel_scheduler* kernel_scheduler){

    Paquete* paquete = NULL;
    int pid = 0;
    char* pid_str = NULL;
    char* path_programa = NULL;
    t_contexto_proceso* contexto = NULL;

    while(1){

        paquete = recibir_datos(kernel_scheduler->socket, logger);
        if(paquete == NULL){
            log_error(logger, "Error al recibir datos del kernel scheduler en socket %d", kernel_scheduler->socket);
            
            goto desconexion_kernel_scheduler;
        }

        int codigo_operacion = *(int*)paquete->campos[0].dato;

        switch (codigo_operacion)
        {
            case CREAR_PROCESO:

                log_info(logger, "Código de operación CREAR_PROCESO recibido del kernel scheduler en socket %d", kernel_scheduler->socket);

                pid = *(int*)paquete->campos[1].dato;
                path_programa = (char*)paquete->campos[2].dato;
                
                contexto = crear_contexto_proceso(pid, path_programa);
                if (contexto == NULL) {
                    goto error_crear_proceso;
                }

                pid_str = string_itoa(pid);

                pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                dictionary_put(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str, contexto);

                pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

                break;

            case ELIMINAR_PROCESO:

                pid = *(int*)paquete->campos[1].dato;

                pid_str = string_itoa(pid);

                log_info(logger, "Código de operación ELIMINAR_PROCESO recibido del kernel scheduler en socket %d: pid=%d", kernel_scheduler->socket, pid);

                eliminar_proceso(pid_str);

                break;

            default:
                log_warning(logger, "Código de operación desconocido recibido del kernel scheduler en socket %d: %d", kernel_scheduler->socket, codigo_operacion);
                break;
        }

    free(pid_str);
    pid_str = NULL;

    eliminar_paquete(paquete);
    paquete = NULL;
    }

    desconexion_kernel_scheduler:

        log_error(logger, "Desconectando kernel scheduler en socket %d", kernel_scheduler->socket);

        close(kernel_scheduler->socket);
        free(kernel_scheduler);

        return;

    error_crear_proceso:

        log_error(logger, "Error al crear proceso en kernel scheduler socket %d", kernel_scheduler->socket);

        free(pid_str);

    avisar_error_scheduler:

        avisar_error_scheduler(pid);

    limpieza_paquete:

        eliminar_paquete(paquete);

    generar_nuevo_hilo_kernel_scheduler:

        generar_hilo_nuevo_kernel_scheduler_memoria_instrucciones_contextos(kernel_scheduler);

        return;

}


//-------------------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones de inicialización y manejo de estructuras de memoria de instrucciones y contextos

t_memoria_instrucciones_contextos* memoria_instrucciones_contextos = NULL;

void inicializar_memoria_instrucciones_contextos() {

    memoria_instrucciones_contextos = malloc(sizeof(t_memoria_instrucciones_contextos));

    memoria_instrucciones_contextos->diccionario_contextos_ejecucion = dictionary_create();

    memoria_instrucciones_contextos->lista_cpus = list_create();

    memoria_instrucciones_contextos->kernel_scheduler = NULL;
    
    pthread_mutex_init(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion, NULL);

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
    free(path_completo);

    return programa;
}

void inicializar_registros(t_contexto_proceso* contexto) {
    contexto->registros->pc = 0;
    contexto->registros->ax = 0;
    contexto->registros->bx = 0;
    contexto->registros->cx = 0;
    contexto->registros->dx = 0;
    contexto->registros->eax = 0;
    contexto->registros->ebx = 0;
    contexto->registros->ecx = 0;
    contexto->registros->edx = 0;
    contexto->registros->si = 0;
    contexto->registros->di = 0;
}

//-------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones de manejo de contextos de proceso

t_contexto_proceso* crear_contexto_proceso(int pid, char* path_programa) {

    t_contexto_proceso* contexto = malloc(sizeof(t_contexto_proceso));
    if (!contexto) {
        log_error(logger, "No se pudo asignar memoria para contexto");
        return NULL;
    }

    contexto->pid = pid;
    contexto->instrucciones = obtener_programa(path_programa);
    if (contexto->instrucciones == NULL) {
        log_error(logger, "No se pudo cargar el programa para PID %d", pid);
        free(contexto);
        return NULL;
    }

    pthread_mutex_init(&contexto->mutex_contexto, NULL);

    contexto->registros = malloc(sizeof(t_registros));

    inicializar_registros(contexto);

    t_tabla_segmentos* tabla = crear_tabla_segmentos();

    contexto->tabla_segmentos = tabla;

    return contexto;
}

t_tabla_segmentos* crear_tabla_segmentos(){

    t_tabla_segmentos* tabla = malloc(sizeof(t_tabla_segmentos));

    tabla->segmentos = list_create();
    tabla->bloques_segmentos = list_create();

    return tabla;
}

void eliminar_proceso(char* pid_str){

    pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

    t_contexto_proceso* contexto = dictionary_remove(memoria_instrucciones_contextos->diccionario_contextos_ejecucion, pid_str);

    pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

    if (contexto == NULL) {
        log_error(logger, "No se encontró el contexto para PID %s", pid_str);
        return;
    }    

    pthread_mutex_lock(&contexto->mutex_contexto);

    list_destroy_and_destroy_elements(contexto->instrucciones, free);

    free(contexto->registros);

    t_list* segmentos = contexto->tabla_segmentos->segmentos;

    while(list_size(segmentos) > 0){
        t_segmento* segmento = list_remove(segmentos, 0); 
        segmento->id = -1;
        list_add(memoria_usuario_datos->lista_segmentos_libres, segmento);
        juntar_segmentos_vecinos(segmento);
    }

    list_destroy(segmentos);

    for (int i = 0; i < list_size(contexto->tabla_segmentos->bloques_segmentos); i++) {
        t_bloque_segmento* bloque_segmento = list_get(contexto->tabla_segmentos->bloques_segmentos, i);
        marcar_bloque_libre(bloque_segmento->num_bloque);
    }

    list_destroy_and_destroy_elements(contexto->tabla_segmentos->bloques_segmentos, free);
    free(contexto->tabla_segmentos);

    pthread_mutex_unlock(&contexto->mutex_contexto);

    pthread_mutex_destroy(&contexto->mutex_contexto);

    free(contexto);

    return;
}

void actualizar_contexto(Paquete* paquete, t_contexto_proceso* contexto) {

    contexto->pid = *(int*)paquete->campos[1].dato;
    contexto->registros->pc = *(uint32_t*)paquete->campos[2].dato;
    contexto->registros->ax = *(uint8_t*)paquete->campos[3].dato;
    contexto->registros->bx = *(uint8_t*)paquete->campos[4].dato;
    contexto->registros->cx = *(uint8_t*)paquete->campos[5].dato;
    contexto->registros->dx = *(uint8_t*)paquete->campos[6].dato;
    contexto->registros->eax = *(uint32_t*)paquete->campos[7].dato;
    contexto->registros->ebx = *(uint32_t*)paquete->campos[8].dato;
    contexto->registros->ecx = *(uint32_t*)paquete->campos[9].dato;
    contexto->registros->edx = *(uint32_t*)paquete->campos[10].dato;
    contexto->registros->si = *(uint32_t*)paquete->campos[11].dato;
    contexto->registros->di = *(uint32_t*)paquete->campos[12].dato;

}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones de manejo de instrucciones

bool validar_pc(t_contexto_proceso* contexto, int pc) {
    return pc >= 0 && pc < list_size(contexto->instrucciones);
}

char* obtener_instruccion(t_contexto_proceso* contexto, int pc) {

    if (!validar_pc(contexto, pc)) {
        log_error(logger, "PC %d fuera de rango para proceso con PID %d", pc, contexto->pid);
        return NULL;
    }

    char* instruccion = list_get(contexto->instrucciones, pc);


    return instruccion;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones de envio y recepcion de datos entre la memoria de instrucciones y contextos y las CPUs

void avisar_error_cpu(int socket_cpu, int pid) {

    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = ERROR_CPU;
    int tipo_codigo_operacion = INT;
    int tipo_pid = INT;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);

    list_add(datos, &pid);
    list_add(tipos, &tipo_pid);

    enviar_paquete(socket_cpu, logger, datos, tipos);

    list_destroy(datos);
    list_destroy(tipos);
}

void enviar_instruccion(int socket_cpu, char* instruccion) {

    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = PEDIDO_INSTRUCCION;
    int tipo_codigo_operacion = INT;
    int tipo_instruccion = CHAR_PTR;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);

    list_add(datos, instruccion);
    list_add(tipos, &tipo_instruccion);

    enviar_paquete(socket_cpu, logger, datos, tipos);

    list_destroy(datos);
    list_destroy(tipos);
}

void enviar_contexto(t_contexto_proceso* contexto, int socket, t_log* logger) {

    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = PEDIDO_CONTEXTO;
    int tipo_codigo_operacion = INT;
    int tipo_pid = INT;
    int tipo_registros_i32 = UINT32;
    int tipo_registros_i8 = UINT8;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);

    list_add(datos, &contexto->pid);
    list_add(tipos, &tipo_pid);

    list_add(datos, &contexto->registros->pc);
    list_add(tipos, &tipo_registros_i32);

    list_add(datos, &contexto->registros->ax);
    list_add(tipos, &tipo_registros_i8);

    list_add(datos, &contexto->registros->bx);
    list_add(tipos, &tipo_registros_i8);

    list_add(datos, &contexto->registros->cx);
    list_add(tipos, &tipo_registros_i8);

    list_add(datos, &contexto->registros->dx);
    list_add(tipos, &tipo_registros_i8);

    list_add(datos, &contexto->registros->eax);
    list_add(tipos, &tipo_registros_i32);

    list_add(datos, &contexto->registros->ebx);
    list_add(tipos, &tipo_registros_i32);

    list_add(datos, &contexto->registros->ecx);
    list_add(tipos, &tipo_registros_i32);

    list_add(datos, &contexto->registros->edx);
    list_add(tipos, &tipo_registros_i32);

    list_add(datos, &contexto->registros->si);
    list_add(tipos, &tipo_registros_i32);

    list_add(datos, &contexto->registros->di);
    list_add(tipos, &tipo_registros_i32);

    enviar_paquete(socket, logger, datos, tipos);

    list_destroy(datos);
    list_destroy(tipos);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
// Funciones de envio y recepcion de datos entre la memoria de instrucciones y contextos y el kernel scheduler

void avisar_error_scheduler(int pid) {

    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = ERROR_CPU;
    int tipo_codigo_operacion = INT;
    int tipo_pid = INT;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);

    list_add(datos, &pid);
    list_add(tipos, &tipo_pid);

    enviar_paquete(memoria_instrucciones_contextos->kernel_scheduler->socket, logger, datos, tipos);

    list_destroy(datos);
    list_destroy(tipos);
}