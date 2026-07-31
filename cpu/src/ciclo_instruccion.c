#include "headers/ciclo_instruccion.h"

bool desalojar_cpu;
bool flag_interrupt;
bool pc_modificado;
int motivo_desalojo; 

//Puede cambiar a retornar otra cosa
t_pcb* ciclo_de_instrucciones() {
    flag_interrupt = false;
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

    if (flag_interrupt && !desalojar_cpu){//flag == true, cuando hay interrupcion
        motivo_desalojo = MOTIVO_INTERRUPCION;
        actualizar_contexto();
        flag_interrupt = false;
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
        *codigo_instruccion = NOOP; //cambio el valor al que apunta el puntero codigo_instruccion, asi la lista lo puede leer correctamente
    } 
    else if (string_equals_ignore_case(nombre_instruccion, "INIT_PROC")){
        *codigo_instruccion = INIT_PROC;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); // Esto seria el arcivo de instrucciones
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[2])); // Esto seria la prioridad del proceso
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
    else if (string_equals_ignore_case(nombre_instruccion, "MUTEX_CREATE")){
        *codigo_instruccion = MUTEX_CREATE;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); // Esto seria el nombre del mutex
    } 
      else if (string_equals_ignore_case(nombre_instruccion, "MUTEX_LOCK")){
        *codigo_instruccion = MUTEX_LOCK;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); // Esto seria el nombre del mutex
    }
    else if (string_equals_ignore_case(nombre_instruccion, "MUTEX_UNLOCK")){
        *codigo_instruccion = MUTEX_UNLOCK;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); // Esto seria el nombre del mutex
    }
    else if (string_equals_ignore_case(nombre_instruccion, "MEM_ALLOC")){
        *codigo_instruccion = MEM_ALLOC;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); // Esto seria el id del segmento
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[2])); // Esto seria el tamaño del segmento
    }
    else if (string_equals_ignore_case(nombre_instruccion, "MEM_FREE")){
        *codigo_instruccion = MEM_FREE;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); // Esto seria el id del segmento
    } 
    else if (string_equals_ignore_case(nombre_instruccion, "SLEEP")){
        *codigo_instruccion = SLEEP;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); // Esto seria el tiempo
    }
    else if (string_equals_ignore_case(nombre_instruccion, "STDOUT")){
        *codigo_instruccion = STDOUT;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); // Esto seria el registro con la dirección lógica
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[2])); // Esto seria el registro con el tamaño
    }
    else if (string_equals_ignore_case(nombre_instruccion, "STDIN")){
        *codigo_instruccion = STDIN;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); // Esto seria el registro con la dirección lógica
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[2])); // Esto seria el registro con el tamaño
    }
    else if (string_equals_ignore_case(nombre_instruccion, "MOV_IN")){
        *codigo_instruccion = MOV_IN;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); //Registro DESTINO: acá se guarda el valor LEIDO de la memoria apuntada por SI
    }
    else if (string_equals_ignore_case(nombre_instruccion, "MOV_OUT")){
        *codigo_instruccion = MOV_OUT;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); //Registro ORIGEN: su valor se ESCRIBE en la memoria apuntada por DI
    }
    else if (string_equals_ignore_case(nombre_instruccion, "COPY_MEM")){
        *codigo_instruccion = COPY_MEM;
        list_add(instruccion_decodificada, string_duplicate(instruccion_separada[1])); //Registro con el TAMAÑO: cantidad de bytes a copiar de memoria[SI] hacia memoria[DI]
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
        case INIT_PROC:{
            char* archivo_instrucciones = list_get(instruccion_decodificada, 1);
            char* prioridad = list_get(instruccion_decodificada, 2);
            log_info(logger, "## PID: %d - Ejecutando: INIT_PROC %s %s", pcb->pid, archivo_instrucciones, prioridad);
            escribir_registro(reg, "PC", leer_registro(reg, "PC") + 1);//incremento el pc
            pc_modificado = true;
            actualizar_contexto();
            enviar_syscall(SYSCALL_INIT_PROC, instruccion_decodificada);
            desalojar_cpu = true;
            break;
        }
        case EXIT:
            log_info(logger, "## PID: %d - Ejecutando: EXIT", pcb->pid);
            actualizar_contexto();
            enviar_syscall(SYSCALL_EXIT, instruccion_decodificada);
            motivo_desalojo = MOTIVO_EXIT;
            desalojar_cpu = true;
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
        case MUTEX_CREATE:{
            char* nombre_mutex = list_get(instruccion_decodificada, 1);
            log_info(logger, "## PID: %d - Ejecutando: MUTEX_CREATE - %s", pcb->pid, nombre_mutex);
            escribir_registro(reg, "PC", leer_registro(reg, "PC") + 1);
            pc_modificado = true;
            actualizar_contexto();
            enviar_syscall(SYSCALL_MUTEX_CREATE, instruccion_decodificada);
            motivo_desalojo = MOTIVO_SYSCALL;
            desalojar_cpu = true;
            break;
        }
        case MUTEX_LOCK:{
            char* nombre_mutex = list_get(instruccion_decodificada, 1);
            log_info(logger, "## PID: %d - Ejecutando: MUTEX_LOCK - %s", pcb->pid, nombre_mutex);
            escribir_registro(reg, "PC", leer_registro(reg, "PC") + 1);
            pc_modificado = true;
            actualizar_contexto();
            enviar_syscall(SYSCALL_MUTEX_LOCK, instruccion_decodificada);
            motivo_desalojo = MOTIVO_SYSCALL;
            desalojar_cpu = true;
            break;
        }
        case MUTEX_UNLOCK:{
            char* nombre_mutex = list_get(instruccion_decodificada, 1);
            log_info(logger, "## PID: %d - Ejecutando: MUTEX_UNLOCK - %s", pcb->pid, nombre_mutex);
            escribir_registro(reg, "PC", leer_registro(reg, "PC") + 1);
            pc_modificado = true;
            actualizar_contexto();
            enviar_syscall(SYSCALL_MUTEX_UNLOCK, instruccion_decodificada);
            motivo_desalojo = MOTIVO_SYSCALL;
            desalojar_cpu = true;
            break;
        }
        case MEM_ALLOC:{
            char* id_segmento = list_get(instruccion_decodificada, 1);
            char* tamano_segmento = list_get(instruccion_decodificada, 2);
            log_info(logger, "## PID: %d - Ejecutando: MEM_ALLOC - %s %s", pcb->pid, id_segmento, tamano_segmento);
            escribir_registro(reg, "PC", leer_registro(reg, "PC") + 1);
            pc_modificado = true;
            actualizar_contexto();
            enviar_syscall(SYSCALL_MEM_ALLOC, instruccion_decodificada);
            motivo_desalojo = MOTIVO_SYSCALL;
            desalojar_cpu = true;
            break;
        }
        case MEM_FREE:{
            char* id_segmento = list_get(instruccion_decodificada, 1);
            log_info(logger, "## PID: %d - Ejecutando: MEM_FREE - %s", pcb->pid, id_segmento);
            escribir_registro(reg, "PC", leer_registro(reg, "PC") + 1);
            pc_modificado = true;
            actualizar_contexto();
            enviar_syscall(SYSCALL_MEM_FREE, instruccion_decodificada);
            motivo_desalojo = MOTIVO_SYSCALL;
            desalojar_cpu = true;
            break;
        }
        case SLEEP: {
            char* tiempo = list_get(instruccion_decodificada, 1);
            log_info(logger, "## PID: %d - Ejecutando: SLEEP - %s", pcb->pid, tiempo);
            escribir_registro(reg, "PC", leer_registro(reg, "PC") + 1);
            pc_modificado = true;
            actualizar_contexto();
            enviar_syscall(SYSCALL_SLEEP, instruccion_decodificada);
            motivo_desalojo = MOTIVO_SYSCALL;
            desalojar_cpu = true;
            break;
        }
        case STDOUT:{
            char* registro_direccion = list_get(instruccion_decodificada, 1);
            char* registro_tamano = list_get(instruccion_decodificada, 2);

            uint32_t dir_logica = leer_registro(reg, registro_direccion);
            uint32_t tamano = leer_registro(reg, registro_tamano);

            log_info(logger, "## PID: %d - Ejecutando: STDOUT - %s %s", pcb->pid, registro_direccion, registro_tamano);

            uint32_t num_segmento;
            uint32_t desplazamiento;
            traducir_direccion(dir_logica, &num_segmento, &desplazamiento);

            uint32_t dir_fisica;

            if(!pedir_traduccion(pcb->pid, num_segmento, desplazamiento, tamano, &dir_fisica)){
                log_error(logger, "SEG_FAULT: segmento %u, desplazamiento %u, tamano %u", num_segmento, desplazamiento, tamano);
                motivo_desalojo = MOTIVO_SEG_FAULT;
                desalojar_cpu = true;
                break;
            }

            escribir_registro(reg, "PC", leer_registro(reg, "PC") + 1);
            pc_modificado = true;
            actualizar_contexto();

            enviar_syscall_stdout(pcb->pid, dir_fisica, tamano);

            motivo_desalojo = MOTIVO_SYSCALL;
            desalojar_cpu = true;
            break;
        }
        case STDIN:{
            char* registro_direccion = list_get(instruccion_decodificada, 1);
            char* registro_tamano = list_get(instruccion_decodificada, 2);

            uint32_t dir_logica = leer_registro(reg, registro_direccion);
            uint32_t tamano = leer_registro(reg, registro_tamano);

            log_info(logger, "## PID: %d - Ejecutando: STDIN - %s %s", pcb->pid, registro_direccion, registro_tamano);

            uint32_t num_segmento;
            uint32_t desplazamiento;
            traducir_direccion(dir_logica, &num_segmento, &desplazamiento);

            uint32_t dir_fisica;

            if(!pedir_traduccion(pcb->pid, num_segmento, desplazamiento, tamano, &dir_fisica)){
                log_error(logger, "SEG_FAULT: segmento %u, desplazamiento %u, tamano %u", num_segmento, desplazamiento, tamano);
                motivo_desalojo = MOTIVO_SEG_FAULT;
                desalojar_cpu = true;
                break;
            }

            escribir_registro(reg, "PC", leer_registro(reg, "PC") + 1);
            pc_modificado = true;
            actualizar_contexto();

            enviar_syscall_stdin(pcb->pid, dir_fisica, tamano);
            
            motivo_desalojo = MOTIVO_SYSCALL;
            desalojar_cpu = true;
            break;
        }
        case MOV_IN:{
            char* registro_destino = list_get(instruccion_decodificada, 1);
            log_info(logger, "## PID: %d - Ejecutando: MOV_IN - %s", pcb->pid, registro_destino);

            uint32_t direccion_logica = leer_registro(reg, "SI");
            uint32_t tamano = tamano_registro(registro_destino);
            uint32_t valor_a_escribir;

            if (!leer_memoria_logica(direccion_logica, tamano, &valor_a_escribir)) break;
            escribir_registro(reg, registro_destino, valor_a_escribir);
            break;
        }
        case MOV_OUT:{
            char* registro_origen = list_get(instruccion_decodificada, 1);
            log_info(logger, "## PID: %d - Ejecutando: MOV_OUT - %s", pcb->pid, registro_origen);

            uint32_t valor = leer_registro(reg, registro_origen);
            uint32_t tamano = tamano_registro(registro_origen);
            uint32_t direccion_a_escribir = leer_registro(reg, "DI");

            escribir_memoria_logica(direccion_a_escribir, &valor, tamano);
            break;
        }
        case COPY_MEM:{
            char* cant_escribir = list_get(instruccion_decodificada, 1);
            log_info(logger, "## PID: %d - Ejecutando: COPY_MEM - %s", pcb->pid, cant_escribir);

            uint32_t dir_origen = leer_registro(reg, "SI");
            uint32_t dir_destino = leer_registro(reg, "DI");
            uint32_t tamano = leer_registro(reg, cant_escribir);
            void* buffer = malloc(tamano);

            if(leer_memoria_logica(dir_origen, tamano, buffer)){
                escribir_memoria_logica(dir_destino, buffer, tamano);
            }
            free(buffer);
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
    int tipo_int = INT;
    int tipo_uint32 = UINT32;
    t_list* datos = list_create();
    t_list* tipos = list_create();
    list_add(datos, &codigo_operacion);
    list_add(datos, &pcb_en_ejecucion->pid);
    list_add(datos, &pcb_en_ejecucion->registros.pc);
    list_add(tipos, &tipo_int);
    list_add(tipos, &tipo_int);
    list_add(tipos, &tipo_uint32);
    enviar_paquete(kernel_memory->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

//no funciona para stdin ni para stdout
void enviar_syscall(int codigo_syscall, t_list* instruccion_decodificada){
    t_list* datos = list_create();
    t_list* tipos = list_create();

    TipoDato tipo_int = INT;
    TipoDato tipo_str = CHAR_PTR;

    list_add(datos, &codigo_syscall);
    list_add(tipos, &tipo_int);

    list_add(datos, &pcb_en_ejecucion->pid);
    list_add(tipos, &tipo_int);

    for(int i = 1; i < list_size(instruccion_decodificada); i++){
        list_add(datos, list_get(instruccion_decodificada, i));
        list_add(tipos, &tipo_str);
    }

    enviar_paquete(kernel_scheduler->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);    
}

void actualizar_contexto(){
    if (pcb_en_ejecucion == NULL) {
        log_error(logger, "actualizar_contexto: pcb_en_ejecucion es NULL");
        return;
    }

    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = ACTUALIZAR_CONTEXTO;
    int tipo_codigo_operacion = INT;
    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);
    int tipo_pid = INT;
    list_add(datos, &pcb_en_ejecucion->pid);
    list_add(tipos, &tipo_pid);
    TipoDato tipo_registros_i32 = UINT32;
    TipoDato tipo_registros_i8 = UINT8;
    list_add(datos, &pcb_en_ejecucion->registros.pc);
    list_add(tipos, &tipo_registros_i32);
    list_add(datos, &pcb_en_ejecucion->registros.ax);
    list_add(tipos, &tipo_registros_i8);
    list_add(datos, &pcb_en_ejecucion->registros.bx);
    list_add(tipos, &tipo_registros_i8);
    list_add(datos, &pcb_en_ejecucion->registros.cx);
    list_add(tipos, &tipo_registros_i8);
    list_add(datos, &pcb_en_ejecucion->registros.dx);
    list_add(tipos, &tipo_registros_i8);
    list_add(datos, &pcb_en_ejecucion->registros.eax);
    list_add(tipos, &tipo_registros_i32);
    list_add(datos, &pcb_en_ejecucion->registros.ebx);
    list_add(tipos, &tipo_registros_i32);
    list_add(datos, &pcb_en_ejecucion->registros.ecx);
    list_add(tipos, &tipo_registros_i32);
    list_add(datos, &pcb_en_ejecucion->registros.edx);
    list_add(tipos, &tipo_registros_i32);
    list_add(datos, &pcb_en_ejecucion->registros.si);
    list_add(tipos, &tipo_registros_i32);
    list_add(datos, &pcb_en_ejecucion->registros.di);
    list_add(tipos, &tipo_registros_i32);

    enviar_paquete(kernel_memory->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

void enviar_syscall_stdout(int pid, int dir_fisica, int tamano){
    t_list* datos = list_create();
    t_list* tipos = list_create();
    TipoDato tipo_int = INT;
    int codigo_syscall = SYSCALL_STDOUT;

    list_add(datos, &codigo_syscall);
    list_add(tipos, &tipo_int);
    list_add(datos, &pid);
    list_add(tipos, &tipo_int);
    list_add(datos, &dir_fisica);
    list_add(tipos, &tipo_int);
    list_add(datos, &tamano);
    list_add(tipos, &tipo_int);

    enviar_paquete(kernel_scheduler->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos); 
}

void enviar_syscall_stdin(int pid, int dir_fisica, int tamano){
    t_list* datos = list_create();
    t_list* tipos = list_create();
    TipoDato tipo_int = INT;
    int codigo_syscall = SYSCALL_STDIN;

    list_add(datos, &codigo_syscall);
    list_add(tipos, &tipo_int);
    list_add(datos, &pid);
    list_add(tipos, &tipo_int);
    list_add(datos, &dir_fisica);
    list_add(tipos, &tipo_int);
    list_add(datos, &tamano);
    list_add(tipos, &tipo_int);

    enviar_paquete(kernel_scheduler->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos); 
}