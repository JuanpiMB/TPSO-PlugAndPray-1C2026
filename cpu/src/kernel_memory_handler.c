#include <headers/kernel_memory_handler.h>

void* manejar_kernel_memory(t_kernel_memory* kernel_memory) {
    enviar_identificacion_modulo(kernel_memory->socket, NUEVA_CPU, logger, &identificador_modulo);
    while (1) {
        Paquete* paquete = recibir_datos(kernel_memory->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos del kernel memory en socket %d", kernel_memory->socket);
            close(kernel_memory->socket);
            free(kernel_memory);
            return NULL;
        }
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion)
        {
            case PEDIDO_INSTRUCCION:
                char* instruccion = (char*)paquete->campos[1].dato;
                instruccion_actual = strdup(instruccion);
                sem_post(&sem_instruccion_recibida);
                break;
            case PEDIDO_CONTEXTO:
                guardar_contexto(paquete);
                break;
            case DEVOLVER_DATOS_SEGMENTO:{
                int resultado_operacion = *(int*)paquete->campos[2].dato;
                bool exito = (resultado_operacion != 0);

                if(exito){
                    int direccion_fisica = *(int*)paquete->campos[1].dato;
                    dirfisica_resultado_compartido = (uint32_t)direccion_fisica;
                    log_info(logger, "Traduccion recibida de Kernel Memory: dir_fisica=%u", dirfisica_resultado_compartido);
                    
                } else log_error(logger, "Error de traduccion recibido de Kernel Memory (SEG_FAULT)");
                resultado_traduccion_memoria = exito;
                sem_post(&traduccion_devuelta);
                break;
            }
            case ENVIAR_LISTA_STICKS: {
                int cant_sticks_kernel = *(int*)paquete->campos[1].dato;
                for (int i = 0; i < cant_sticks_kernel; i++) {
                    int tam = *(int*)paquete->campos[2 + i].dato;
                    conectar_siguiente_memory_stick(tam);
                }
                break;
            }
            case AVISO_NUEVA_MEMORY_STICK: {
                int tam = *(int*)paquete->campos[1].dato;
                conectar_siguiente_memory_stick(tam);
                enviar_respuesta_mstick_con_tamaño(kernel_memory->socket);
                break;
            }
            case ENVIAR_TAM_MAX_SEGMENTO: {
                tam_max_segmento = *(int*)paquete->campos[1].dato;
                log_info(logger, "Tamaño máximo de segmento recibido: %d", tam_max_segmento);
                sem_post(&sem_tam_max_segmento_listo);
                break;
            }
            case ERROR_CPU:{
                log_error(logger, "Contexto NULL del proceso (co_op: ERROR_CPU)");
                break;
            }
            case ERROR_SCHEDULER:{
                log_error(logger, "Contexto NULL del proceso (cod_op: ERROR_SCHEDULER)");
            }
            default:
                log_warning(logger, "Código de operación desconocido recibido del kernel memory en socket %d: %d", kernel_memory->socket, codigo_operacion);
                break;
        }
        eliminar_paquete(paquete);
    }
}

void guardar_contexto(Paquete* paquete) {
    if (pcb_en_ejecucion == NULL) {
        log_error(logger, "guardar_contexto: pcb_en_ejecucion es NULL");
        return;
    }
    if (paquete->num_campos < 13) {
        log_error(logger, "guardar_contexto: Paquete de contexto incompleto");
        return;
    }

    int pid = *(int*)paquete->campos[1].dato;
    pcb_en_ejecucion->pid = pid;
    pcb_en_ejecucion->registros.pc = *(uint32_t*)paquete->campos[2].dato;
    pcb_en_ejecucion->registros.ax = *(uint8_t*)paquete->campos[3].dato;
    pcb_en_ejecucion->registros.bx = *(uint8_t*)paquete->campos[4].dato;
    pcb_en_ejecucion->registros.cx = *(uint8_t*)paquete->campos[5].dato;
    pcb_en_ejecucion->registros.dx = *(uint8_t*)paquete->campos[6].dato;
    pcb_en_ejecucion->registros.eax = *(uint32_t*)paquete->campos[7].dato;
    pcb_en_ejecucion->registros.ebx = *(uint32_t*)paquete->campos[8].dato;
    pcb_en_ejecucion->registros.ecx = *(uint32_t*)paquete->campos[9].dato;
    pcb_en_ejecucion->registros.edx = *(uint32_t*)paquete->campos[10].dato;
    pcb_en_ejecucion->registros.si = *(uint32_t*)paquete->campos[11].dato;
    pcb_en_ejecucion->registros.di = *(uint32_t*)paquete->campos[12].dato;

    log_info(logger, "Contexto del proceso con PID %d recibido y guardado", pid);
    sem_post(&sem_contexto_listo);
}

void enviar_respuesta_mstick_con_tamaño(int socket){
    t_list* datos = list_create();
    t_list* tipos = list_create();

    int codigo_operacion = AVISO_NUEVA_MEMORY_STICK;
    int tipo_codigo_operacion = INT;

    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo_operacion);

    enviar_paquete(socket, logger, datos, tipos);

    list_destroy(datos);
    list_destroy(tipos);
}