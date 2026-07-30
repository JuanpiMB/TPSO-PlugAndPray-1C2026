#include <headers/kernel_memory_handler.h>

void* manejar_kernel_memory() {
    log_info(logger, "Valor de NUEVA_KERNEL_SCHEDULER: %d", NUEVA_KERNEL_SCHEDULER); // debugging
    log_info(logger, "Manejando conexión con Kernel Memory en socket %d", kernel_memory->socket);
    
    
    // HARDCODEADO PORQUE SINO A VECES FUNCIONA Y A VECES RECIBE 0
    enviar_identificacion_modulo(kernel_memory->socket, 5, logger, NULL);
    
    while (1) {
        Paquete* paquete = recibir_datos(kernel_memory->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos de Kernel Memory en socket %d", kernel_memory->socket);
            close(kernel_memory->socket);
            free(kernel_memory);
            return NULL;
        }

        int codigo_operacion = *(int*)paquete->campos[0].dato;
        switch (codigo_operacion)
        {
            case RESPUESTA_LECTURA_IO:{
                int pid = *(int*)paquete->campos[1].dato;
                void* datos = paquete->campos[2].dato;
                int tamano = (int)paquete->campos[2].tamano;

                envio_paquete_io_stdout(pid, datos, tamano);
                break;
            }
            case RESPUESTA_ESCRITURA_IO:{
                int pid = *(int*)paquete->campos[1].dato;
                despertar_proceso(pid);

                break;
            }
            case CONFIRMACION_CREAR_PROCESO:{
                int pid = *(int*)paquete->campos[1].dato;
                int resultado = *(int*)paquete->campos[2].dato;
                t_pcb* pcb = buscar_pcb_por_pid(pid);

                if (pcb == NULL){
                    log_error(logger, "CONFIRMACION_CREAR_PROCESO: No se ha encontrado el pcb con el pid buscado %d", pid);
                    break;
                }

                pcb->confirmacion_contexto_creado = (resultado != 0);
                sem_post(&pcb->contexto_creado);
                break;
            }
            case COMPACTACION:{
                log_info(logger, "Compactacion");
                break;
            }
            case ASIGNACION_SEGMENTO:{
                int pid = *(int*)paquete->campos[1].dato;
                int resultado = *(int*)paquete->campos[2].dato;
                t_pedido_mem_alloc* pedido = buscar_pedido_mem_alloc(pid);

                if (pedido == NULL){
                    log_error(logger, "ASIGNACION_SEGMENTO: No se ha encontrado el pcb con el pid buscado %d", pid);
                    break;
                }

                if (resultado == 1) {
                    pthread_mutex_lock(&mutex_exec);
                    list_add(estados->lista_exec, pedido->pcb);
                    pthread_mutex_unlock(&mutex_exec);

                    pthread_mutex_lock(&pedido->cpu->mutex_envio);
                    enviar_pcb(pedido->pcb, pedido->cpu->socket, logger);
                    pthread_mutex_unlock(&pedido->cpu->mutex_envio);
                } else {
                    log_error(logger, "SYSCALL_MEM_ALLOC falló para PID %d (resultado %d)", pid, resultado);
                    // decisión de diseño pendiente: finalizar el proceso? el enunciado no lo especifica
                }
                
                log_info(logger, "Compactacion");//eliminar

                eliminar_pedido_mem_alloc(pid);
                break;
            }
            default:
                log_warning(logger, "Código de operación desconocido recibido de Kernel Memory en socket %d: %d", kernel_memory->socket, codigo_operacion);
                break;
        }
            eliminar_paquete(paquete);
    }

}

