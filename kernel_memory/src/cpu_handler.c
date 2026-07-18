#include <headers/cpu_handler.h>

void* manejar_cpu(t_cpu* cpu) {
    while (1) {
        Paquete* paquete = recibir_datos(cpu->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos de la CPU en socket %d", cpu->socket);
            close(cpu->socket);
            free(cpu);
            return NULL;
        }
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion)
        {
            case PEDIDO_INSTRUCCION:
                int pid = *(int*)paquete->campos[1].dato;
                int pc = *(int*)paquete->campos[2].dato;
                t_contexto_proceso* contexto_instruccion = buscar_contexto_proceso(pid);
                if (contexto_instruccion == NULL) {
                    log_error(logger, "Contexto de proceso con PID %d no encontrado para pedido de instrucción en CPU socket %d", pid, cpu->socket);
                    break;
                }
                if (pc < 0 || pc >= list_size(contexto_instruccion->programa)) {
                    log_error(logger, "PC %d fuera de rango para proceso con PID %d en CPU socket %d", pc, pid, cpu->socket);
                    break;
                }
                char* instruccion = list_get(contexto_instruccion->programa, pc);
                enviar_instruccion(cpu->socket, instruccion);
                break;
            case PEDIR_CONTEXTO:
                int pid_contexto = *(int*)paquete->campos[1].dato;
                t_contexto_proceso* contexto = buscar_contexto_proceso(pid_contexto);
                if (contexto == NULL) {
                    log_error(logger, "Contexto de proceso con PID %d no encontrado para pedido de contexto en CPU socket %d", pid_contexto, cpu->socket);
                    break;
                }
                enviar_contexto(contexto, cpu->socket, logger);
                break;
            case ACTUALIZAR_CONTEXTO:
                int pid_envio = *(int*)paquete->campos[1].dato;
                t_contexto_proceso* contexto_envio = buscar_contexto_proceso(pid_envio);
                if (contexto_envio == NULL) {
                    log_error(logger, "Contexto de proceso con PID %d no encontrado para envío de contexto desde CPU socket %d", pid_envio, cpu->socket);
                    break;
                }
                recibir_contexto(paquete, contexto_envio);
                log_info(logger, "Contexto de proceso con PID %d actualizado desde CPU socket %d", pid_envio, cpu->socket);
                break;
            case PEDIDO_DATOS_SEGMENTO:{
                int pid = *(int*)paquete->campos[1].dato;
                int id_segmento = *(int*)paquete->campos[2].dato;
                int desplazamiento = *(int*)paquete->campos[3].dato;
                int tamano = *(int*)paquete->campos[4].dato;
                
                t_segmento* segmento = obtener_segmento_de_tabla_proceso(pid, id_segmento);
                if (segmento == NULL || desplazamiento + tamano > segmento->tam) {
                   log_error(logger, "SEG_FAULT: pid %d, segmento %d, desplazamiento %d, tamano %d", pid, id_segmento, desplazamiento, tamano);
                    responder_traduccion(cpu->socket, 0, 0);
                    break;
                }
                
                int direccion_fisica = segmento->inicio + desplazamiento;
                responder_traduccion(cpu->socket, direccion_fisica, 1);
                break;
            }
            default:
                log_warning(logger, "Código de operación desconocido recibido de la CPU en socket %d: %d", cpu->socket, codigo_operacion);
                break;
        }
    }
}

t_contexto_proceso* buscar_contexto_proceso(int pid){
    bool _es_pid(t_contexto_proceso* contexto) {
        return contexto->pid == pid;
    }
    return (t_contexto_proceso*)list_find(lista_contextos, (void*)_es_pid);
}

void enviar_instruccion(int socket, char* instruccion) {
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = PEDIDO_INSTRUCCION;
    int tipo_codigo_operacion = INT;
    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);
    int tipo_instruccion = CHAR_PTR;
    list_add(datos, instruccion);
    list_add(tipos, &tipo_instruccion);
    enviar_paquete(socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

void enviar_contexto(t_contexto_proceso* contexto, int socket, t_log* logger) {
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = PEDIR_CONTEXTO;
    int tipo_codigo_operacion = INT;
    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);
    int tipo_pid = INT;
    list_add(datos, &contexto->pid);
    list_add(tipos, &tipo_pid);
    TipoDato tipo_registros_i32 = UINT32;
    TipoDato tipo_registros_i8 = UINT8;
    list_add(datos, &contexto->registros.pc);
    list_add(tipos, &tipo_registros_i32);
    list_add(datos, &contexto->registros.ax);
    list_add(tipos, &tipo_registros_i8);
    list_add(datos, &contexto->registros.bx);
    list_add(tipos, &tipo_registros_i8);
    list_add(datos, &contexto->registros.cx);
    list_add(tipos, &tipo_registros_i8);
    list_add(datos, &contexto->registros.dx);
    list_add(tipos, &tipo_registros_i8);
    list_add(datos, &contexto->registros.eax);
    list_add(tipos, &tipo_registros_i32);
    list_add(datos, &contexto->registros.ebx);
    list_add(tipos, &tipo_registros_i32);
    list_add(datos, &contexto->registros.ecx);
    list_add(tipos, &tipo_registros_i32);
    list_add(datos, &contexto->registros.edx);
    list_add(tipos, &tipo_registros_i32);
    list_add(datos, &contexto->registros.si);
    list_add(tipos, &tipo_registros_i32);
    list_add(datos, &contexto->registros.di);
    list_add(tipos, &tipo_registros_i32);

    enviar_paquete(socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}

void recibir_contexto(Paquete* paquete, t_contexto_proceso* contexto) {
    contexto->pid = *(int*)paquete->campos[1].dato;
    contexto->registros.pc = *(uint32_t*)paquete->campos[2].dato;
    contexto->registros.ax = *(uint8_t*)paquete->campos[3].dato;
    contexto->registros.bx = *(uint8_t*)paquete->campos[4].dato;
    contexto->registros.cx = *(uint8_t*)paquete->campos[5].dato;
    contexto->registros.dx = *(uint8_t*)paquete->campos[6].dato;
    contexto->registros.eax = *(uint32_t*)paquete->campos[7].dato;
    contexto->registros.ebx = *(uint32_t*)paquete->campos[8].dato;
    contexto->registros.ecx = *(uint32_t*)paquete->campos[9].dato;
    contexto->registros.edx = *(uint32_t*)paquete->campos[10].dato;
    contexto->registros.si = *(uint32_t*)paquete->campos[11].dato;
    contexto->registros.di = *(uint32_t*)paquete->campos[12].dato;
}

void responder_traduccion(int socket, int dir_fisica, int resultado_operacion) {
    t_list* datos = list_create();
    t_list* tipos = list_create();

    int tipo_int = INT;
    int codigo_operacion = DEVOLVER_DATOS_SEGMENTO;
    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_int);

    list_add(datos, &dir_fisica);
    list_add(tipos, &tipo_int);

    list_add(datos, &resultado_operacion);
    list_add(tipos, &tipo_int);

    if (!enviar_paquete(socket, logger, datos, tipos)) {
        log_error(logger, "Error al enviar la traduccion al CPU en socket %d", socket);
    }
    list_destroy(datos);
    list_destroy(tipos);
}