#include "headers/ciclo_instruccion.h"

bool desalojar_cpu;
bool flag_interrupt;

//Puede cambiar a retornar otra cosa
t_pcb* ciclo_de_instrucciones() {
    while (!flag_interrupt && !desalojar_cpu) {
        fetch(pcb_en_ejecucion);
        t_list* instruccion_decodificada = decode (instruccion_actual);
        execute(instruccion_decodificada, pcb_en_ejecucion);
    }
    desalojar_cpu = false;
    return pcb_en_ejecucion;
}

void fetch(t_pcb* pcb) {
    pedir_instruccion();
    sem_wait(&sem_instruccion_recibida);
}

t_list* decode(char* instruccion) {
    t_list* instruccion_decodificada = list_create();
    // Decodificar la instrucción
    char* instruccion_string = string_new();
    string_append(&instruccion_string, instruccion);
    char** instruccion_separada = string_split(instruccion_string, " ");
    trim_instruccion(instruccion_separada);
    int* codigo_instruccion = malloc(sizeof(int));
    list_add(instruccion_decodificada, instruccion_separada[0]);

    if (string_equals_ignore_case((char*) list_get(instruccion_decodificada, 0), "NOOP")){
        *codigo_instruccion = NOOP;
        list_replace(instruccion_decodificada, 0, codigo_instruccion);
    } else if (string_equals_ignore_case((char*) list_get(instruccion_decodificada, 0), "INIT_PROC")){
        *codigo_instruccion = INIT_PROC;
        list_replace(instruccion_decodificada, 0, codigo_instruccion);
        list_add(instruccion_decodificada, instruccion_separada[1]); // Esto seria el arcivo de instrucciones
        list_add(instruccion_decodificada, instruccion_separada[2]); // Esto seria el tamaño del proceso
    } 
      else if (string_equals_ignore_case((char*) list_get(instruccion_decodificada, 0), "EXIT")){
        *codigo_instruccion = EXIT;
        list_replace(instruccion_decodificada, 0, codigo_instruccion);
    } else {
        log_error(logger,"Instrucción no válida");
        *codigo_instruccion = EXIT;
        list_replace(instruccion_decodificada, 0, codigo_instruccion);
    }
    string_array_destroy(instruccion_separada);  // libera el array y cada string
    free(instruccion_string);

    return instruccion_decodificada;
}

// Puede cambiar a retornar otra cosa
void execute(t_list* instruccion_decodificada, t_pcb* pcb) {
    int codigo_instruccion = *(int*) list_get(instruccion_decodificada, 0);
    switch (codigo_instruccion) {
        case NOOP:
            log_info(logger, "Ejecutando NOOP");
            pcb->pc++;
            break;
        case INIT_PROC:
            log_info(logger, "Ejecutando INIT_PROC");
            pcb->pc++;
            enviar_syscall_INIT_PROC(instruccion_decodificada);
            desalojar_cpu = true;
            break;
        case EXIT:
            log_info(logger, "Ejecutando EXIT");
            desalojar_cpu = true;
            enviar_syscall_EXIT();
            break;
        case SET:
            log_info(logger, "Ejecutando SET");
            break;
        case MOV_IN:
            log_info(logger, "Ejecutando MOV_IN");
            break;
        case MOV_OUT:
            log_info(logger, "Ejecutando MOV_OU");
            break;
        case SUM:
            log_info(logger, "Ejecutando SUM");
            break;
        case SUB:
            log_info(logger, "Ejecutando SUB");
            break;
        case JNZ:
            log_info(logger, "Ejecutando JNZ");
            break;
        case COPY_MEM:
            log_info(logger, "Ejecutando COPY_MEM");
            break;
        default:
            log_error(logger, "Instrucción no válida");
    }
}

void trim_instruccion(char** instruccion) {
    // Elimina espacios al inicio y al final de la instrucción
    for (int i = 0; i < string_array_size(instruccion); i++) {
        string_trim(&(instruccion[i]));
    }
}

void pedir_instruccion() {
    int codigo_operacion = PEDIDO_INSTRUCCION;
    int tipo_pid = INT;
    int tipo_pc = INT;
    t_list* datos = list_create();
    t_list* tipos = list_create();
    list_add(datos, &codigo_operacion);
    list_add(datos, &pcb_en_ejecucion->pid);
    list_add(datos, &pcb_en_ejecucion->pc);
    list_add(tipos, &codigo_operacion);
    list_add(tipos, &tipo_pid);
    list_add(tipos, &tipo_pc);
    enviar_paquete(kernel_memory->socket, logger, datos, tipos);
}

void enviar_syscall_INIT_PROC(t_list* instruccion_decodificada) {
    char* nombreProcesoAEjecutar = (char*) list_get(instruccion_decodificada, 1);
    int tam_proceso = atoi((char*) list_get(instruccion_decodificada, 2));

    int codigo_de_operacion = SYSCALL_INIT_PROC;

    t_list* datos = list_create();
    t_list* tipos = list_create();

    list_add(datos, &codigo_de_operacion); //0
    list_add(datos, nombreProcesoAEjecutar); //1
    list_add(datos, &tam_proceso); //2

    TipoDato tipo_codigo = INT;
    TipoDato tipo_nombreProcesoAEjecutar = CHAR_PTR;
    TipoDato tipo_tam_proceso = INT;

    list_add(tipos, &tipo_codigo);
    list_add(tipos, &tipo_nombreProcesoAEjecutar);
    list_add(tipos, &tipo_tam_proceso);

    enviar_paquete(kernel_scheduler->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);    
}

void enviar_syscall_EXIT() {
    int codigo_de_operacion = SYSCALL_EXIT;

    t_list* datos = list_create();
    t_list* tipos = list_create();

    list_add(datos, &codigo_de_operacion);
    list_add(datos, &pcb_en_ejecucion->pid);

    TipoDato tipo_codigo = INT;
    TipoDato tipo_pid = INT;

    list_add(tipos, &tipo_codigo);
    list_add(tipos, &tipo_pid);

    enviar_paquete(kernel_scheduler->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);    
}