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
                int pid = *(int*)paquete->campos[1].dato;
                char* instruccion = (char*)paquete->campos[2].dato;
                instruccion_actual = strdup(instruccion);
                sem_post(&sem_instruccion_recibida);
                break;
            case PEDIR_CONTEXTO:
                guardar_contexto(paquete);
                break;
                
            default:
                log_warning(logger, "Código de operación desconocido recibido del kernel memory en socket %d: %d", kernel_memory->socket, codigo_operacion);
                break;
        }
    }
}

void guardar_contexto(Paquete* paquete) {
    if (pcb_en_ejecucion == NULL) {
        log_error(logger, "guardar_contexto: pcb_en_ejecucion es NULL");
        return;
    }
    if (paquete->num_campos < 13) {
        log_error(logger, "Paquete de contexto incompleto");
        return;
    }

    int pid = *(int*)paquete->campos[1].dato;
    pcb_en_ejecucion->pid = pid;
    pcb_en_ejecucion->registros.pc = *(int*)paquete->campos[2].dato;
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