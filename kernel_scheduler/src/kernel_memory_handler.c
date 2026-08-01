#include <headers/kernel_memory_handler.h>

t_segmento_devuelto_compactacion seg_devuelto;

void* manejar_kernel_memory() {
    log_info(logger, "Valor de NUEVA_KERNEL_SCHEDULER: %d", NUEVA_KERNEL_SCHEDULER); // debugging
    log_info(logger, "Manejando conexión con Kernel Memory en socket %d", kernel_memory->socket);
    
    
    // HARDCODEADO PORQUE SINO A VECES FUNCIONA Y A VECES RECIBE 0
    enviar_identificacion_modulo(kernel_memory->socket, NUEVA_KERNEL_SCHEDULER, logger, NULL);
    
    seg_devuelto.pid = -1;
    seg_devuelto.num_segmento = -1;
    seg_devuelto.tam = -1;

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
                seg_devuelto.pid = *(int*)paquete->campos[1].dato;
                seg_devuelto.tam = *(int*)paquete->campos[2].dato;
                seg_devuelto.num_segmento = *(int*)paquete->campos[3].dato;

                pthread_mutex_lock(&mutex_compactando);
                compactando = true;
                pthread_mutex_unlock(&mutex_compactando);

                log_info(logger, "## Inicio de compactación");

                int cpus_a_desalojar = 0;
                pthread_mutex_lock(&mutex_cpus);
                int cantidad = list_size(lista_cpus);
                for (int i = 0; i < cantidad; i++) {
                    t_cpu* cpu = list_get(lista_cpus, i);
                    if (cpu->ocupado) {
                        enviar_interrupcion(cpu->identificador, MOTIVO_COMPACTACION);
                        cpus_a_desalojar++;
                    }
                }
                pthread_mutex_unlock(&mutex_cpus);

                pthread_mutex_lock(&mutex_compactacion_pendiente);
                cpus_pendientes_compactacion = cpus_a_desalojar;
                bool ya_todas_listas = (cpus_a_desalojar == 0);
                pthread_mutex_unlock(&mutex_compactacion_pendiente);

                if (ya_todas_listas) {
                    avisar_a_kernel_memory_de_compactacion();
                }
                break;
            }
            case FIN_COMPACTACION:{
                pthread_mutex_lock(&mutex_compactando);
                compactando = false;
                pthread_mutex_unlock(&mutex_compactando);

                log_info(logger, "## Fin de compactación");
                sem_post(&sem_fin_compactacion);
                enviar_escritura_mem_km(seg_devuelto.pid, seg_devuelto.num_segmento, seg_devuelto.tam);
                //no hace nada mas porque todos los procesos estan en ready y las cpus libres, entonces ya entrarian de vuelta a ejecutarse en el 
                //planificador de corto plazo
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
                
                //ASIGNACION_SEGMENTO usa 0=éxito/-1=fallo
                if (resultado == 0) {
                    pthread_mutex_lock(&mutex_exec);
                    list_add(estados->lista_exec, pedido->pcb);
                    pthread_mutex_unlock(&mutex_exec);

                    pthread_mutex_lock(&pedido->cpu->mutex_envio);
                    enviar_pcb(pedido->pcb, pedido->cpu->socket, logger);
                    pthread_mutex_unlock(&pedido->cpu->mutex_envio);
                    pedido->cpu->ejecutando_activamente = true;
                } else {
                    log_error(logger, "SYSCALL_MEM_ALLOC falló para PID %d (resultado %d) - finalizando proceso", pid, resultado);
                    enviar_eliminar_proceso(pedido->pcb->pid);
                    free(pedido->pcb->path_programa);
                    free(pedido->pcb);
                    liberar_cpu(pedido->cpu);
                }

                eliminar_pedido_mem_alloc(pid);
                break;
            }
            case ELIMINAR_SEGMENTO: {
                int pid = *(int*)paquete->campos[1].dato;
                int resultado = *(int*)paquete->campos[2].dato;
                t_pedido_mem_free* pedido = buscar_pedido_mem_free(pid);

                if (pedido == NULL){
                    log_error(logger, "ELIMINAR_SEGMENTO: No se ha encontrado pedido para PID %d", pid);
                    break;
                }

                //1=éxito (al revés que ASIGNACION_SEGMENTO, que usa 0=éxito)
                if (resultado == 1) {
                    pthread_mutex_lock(&mutex_exec);
                    list_add(estados->lista_exec, pedido->pcb);
                    pthread_mutex_unlock(&mutex_exec);

                    pthread_mutex_lock(&pedido->cpu->mutex_envio);
                    enviar_pcb(pedido->pcb, pedido->cpu->socket, logger);
                    pthread_mutex_unlock(&pedido->cpu->mutex_envio);
                    pedido->cpu->ejecutando_activamente = true;
                } else {
                    log_error(logger, "SYSCALL_MEM_FREE falló para PID %d", pid);
                    enviar_eliminar_proceso(pedido->pcb->pid);
                    free(pedido->pcb->path_programa);
                    free(pedido->pcb);
                    liberar_cpu(pedido->cpu);
                }

                eliminar_pedido_mem_free(pid);
                break;
            }
            default:
                log_warning(logger, "Código de operación desconocido recibido de Kernel Memory en socket %d: %d", kernel_memory->socket, codigo_operacion);
                break;
        }
            eliminar_paquete(paquete);
    }

}

void avisar_a_kernel_memory_de_compactacion(){
    t_list* datos_a_enviar = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = COMPACTACION;
    int tipo_codigo = INT;
    list_add(datos_a_enviar, &codigo_operacion);
    list_add(tipos, &tipo_codigo);
    enviar_paquete(kernel_memory->socket, logger, datos_a_enviar, tipos);
    list_destroy(datos_a_enviar);
    list_destroy(tipos);
}