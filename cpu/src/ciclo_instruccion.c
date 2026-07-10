#include "headers/ciclo_instruccion.h"
#include "headers/registros.h"

bool desalojar_cpu;
bool flag_interrupt;
bool pc_modificado;

//Puede cambiar a retornar otra cosa
t_pcb* ciclo_de_instrucciones() {
    while (!flag_interrupt && !desalojar_cpu) {
        pc_modificado = false;

        fetch(pcb_en_ejecucion);
        t_list* instruccion_decodificada = decode (instruccion_actual);
        execute(instruccion_decodificada, pcb_en_ejecucion);
        list_destroy_and_destroy_elements(instruccion_decodificada, free);

        if (!pc_modificado && !desalojar_cpu){
            pcb_en_ejecucion->registros.pc++;   // punto, no flecha (registros por valor)
        }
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
    char* instruccion_string = string_duplicate(instruccion);//duplico para ir copiando
    char** instruccion_separada = string_split(instruccion_string, " ");
    trim_instruccion(instruccion_separada);

    char* nombre_instruccion = instruccion_separada[0];
    int* codigo_instruccion = malloc(sizeof(int));//puntero a la instruccion
    list_add(instruccion_decodificada, codigo_instruccion);//guardo el puntero a la instruccion

    if (string_equals_ignore_case(nombre_instruccion, "NOOP")){
        *codigo_instruccion = NOOP;//cambio el valor al que apunta el puntero codigo_instruccion, asi la lista lo puede leer correctamente
    } 
    else if (string_equals_ignore_case(nombre_instruccion, "INIT_PROC")){
        *codigo_instruccion = INIT_PROC;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); // Esto seria el arcivo de instrucciones
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[2])); // Esto seria el tamaño del proceso
    } 
      else if (string_equals_ignore_case(nombre_instruccion, "EXIT")){
        *codigo_instruccion = EXIT;
    }
    else if (string_equals_ignore_case(nombre_instruccion, "SET")){
        *codigo_instruccion = SET;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); // Esto seria el registro a modificar
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[2])); // Esto seria el valor pasado como parametro
    } 
    else if (string_equals_ignore_case(nombre_instruccion, "SUM")){
        *codigo_instruccion = SUM;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); // Esto seria el registro destino
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[2])); // Esto seria el registro origen
    }
    else if (string_equals_ignore_case(nombre_instruccion, "SUB")){
        *codigo_instruccion = SUB;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); // Esto seria el registro destino
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[2])); // Esto seria el resgistro origen
    } 
    else if (string_equals_ignore_case(nombre_instruccion, "JNZ")){
        *codigo_instruccion = JNZ;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); // Esto seria el registro a comparar
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[2])); // Esto seria la nueva instruccion
    }
    else {
        log_error(logger,"Instrucción no válida: %s", nombre_instruccion);
        *codigo_instruccion = EXIT;
    }
    
    string_array_destroy(instruccion_separada);  // libera el array y cada string
    free(instruccion_string);

    return instruccion_decodificada;
}

// Puede cambiar a retornar otra cosa
void execute(t_list* instruccion_decodificada, t_pcb* pcb) {
    int codigo_instruccion = *(int*) list_get(instruccion_decodificada, 0);
    t_registros* reg = &pcb->registros;

    switch (codigo_instruccion) {
        case NOOP:
            log_info(logger, "## PID: %d - Ejecutando: NOOP", pcb->pid);
            break;
        case INIT_PROC:
            log_info(logger, "## PID: %d - Ejecutando: INIT_PROC", pcb->pid);
            escribir_registro(reg, "PC", leer_registro(reg, "PC") + 1);//incremento el pc
            enviar_syscall_INIT_PROC(instruccion_decodificada);
            desalojar_cpu = true;
            pc_modificado = true;
            break;
        case EXIT:
            log_info(logger, "## PID: %d - Ejecutando: EXIT", pcb->pid);
            desalojar_cpu = true;
            enviar_syscall_EXIT();
            break;
        case SET: {
            char* registro = list_get(instruccion_decodificada, 1);
            uint32_t valor = atoi(list_get(instruccion_decodificada, 2));
            log_info(logger, "## PID: %d - Ejecutando: SET - %s %u", pcb->pid, registro, valor);
            escribir_registro(reg, registro, valor);
            if (string_equals_ignore_case(registro, "PC")) pc_modificado = true;
            break;
        }
        case SUM: {
            char* registro_destino = list_get(instruccion_decodificada, 1);
            char* registro_origen = list_get(instruccion_decodificada, 2);
            log_info(logger, "## PID: %d - Ejecutando: SUM - %s %s", pcb->pid, registro_destino, registro_origen);
            uint32_t resultado = leer_registro(reg, registro_destino) + leer_registro(reg, registro_origen);
            escribir_registro(reg, registro_destino, resultado);
            break;
        }
        case SUB: {
            char* registro_destino = list_get(instruccion_decodificada, 1);
            char* registro_origen = list_get(instruccion_decodificada, 2);
            log_info(logger, "## PID: %d - Ejecutando: SUB - %s %s", pcb->pid, registro_destino, registro_origen);
            uint32_t resultado = leer_registro(reg, registro_destino) - leer_registro(reg, registro_origen);
            escribir_registro(reg, registro_destino, resultado);
            break;
        }
        case JNZ: {
            char* registro = list_get(instruccion_decodificada, 1);
            uint32_t nueva_instruccion = atoi(list_get(instruccion_decodificada, 2));
            log_info(logger, "## PID: %d - Ejecutando: JNZ - %s %u", pcb->pid, registro, nueva_instruccion);
            if (leer_registro(reg, registro) != 0){
                escribir_registro(reg, "PC", nueva_instruccion);
                pc_modificado = true;
            }
            break;
        }
        default:
            log_error(logger, "## PID: %d - Instrucción no válida", pcb->pid);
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
    int tipo_pc = UINT32;
    t_list* datos = list_create();
    t_list* tipos = list_create();
    list_add(datos, &codigo_operacion);
    list_add(datos, &pcb_en_ejecucion->pid);
    list_add(datos, &pcb_en_ejecucion->registros.pc);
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