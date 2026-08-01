#include <headers/memoria_instrucciones_contextos.h>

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

    char* linea_codigo = NULL;
    char* path_carpeta = configuracion->scripts_basepath;
    char* path_completo = string_new();

    string_append(&path_completo, path_carpeta);
    string_append(&path_completo, path);

    FILE* archivo = fopen(path_completo, "r");
    size_t len = 0;
    ssize_t read;

    while((read = getline(&linea_codigo, &len, archivo)) != -1){
        list_add(programa,string_duplicate(linea_codigo));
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
        pthread_mutex_lock(&memoria_usuario_datos->mutex_lista_segmentos_libres);
        list_add(memoria_usuario_datos->lista_segmentos_libres, segmento);
        pthread_mutex_unlock(&memoria_usuario_datos->mutex_lista_segmentos_libres);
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

void loggear_estado_contextos() {
    log_info(logger, "========== ESTADO DE LOS CONTEXTOS ==========");

    // 1. Bloqueamos el diccionario global para que nadie agregue/borre procesos mientras leemos
    pthread_mutex_lock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

    // 2. Extraemos todos los contextos a una lista temporal
    t_list* contextos = dictionary_elements(memoria_instrucciones_contextos->diccionario_contextos_ejecucion);

    if (list_size(contextos) == 0) {
        log_info(logger, "No hay procesos en memoria actualmente.");
    }

    // 3. Recorremos la lista e imprimimos los datos
    for (int i = 0; i < list_size(contextos); i++) {
        t_contexto_proceso* contexto_actual = list_get(contextos, i);

        // Bloqueamos el contexto individual por si una CPU justo le está actualizando los registros
        pthread_mutex_lock(&contexto_actual->mutex_contexto);

        int pid = contexto_actual->pid;
        int cant_instrucciones = list_size(contexto_actual->instrucciones);
        int cant_segmentos = list_size(contexto_actual->tabla_segmentos->segmentos);

        log_info(logger, "PID: %4d | Instrucciones: %4d | Segmentos asignados: %4d", 
                 pid, cant_instrucciones, cant_segmentos);

        pthread_mutex_unlock(&contexto_actual->mutex_contexto);
    }

    // 4. Limpiamos la lista temporal y soltamos el candado global
    list_destroy(contextos);
    pthread_mutex_unlock(&memoria_instrucciones_contextos->mutex_diccionario_contextos_ejecucion);

    log_info(logger, "=============================================");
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

void enviar_confirmacion_proceso_creado(int socket_scheduler, int pid, bool exito) {
    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = CONFIRMACION_CREAR_PROCESO;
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