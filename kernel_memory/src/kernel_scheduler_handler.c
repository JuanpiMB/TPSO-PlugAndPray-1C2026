#include "headers/kernel_scheduler_handler.h"

void* manejar_kernel_scheduler(t_kernel_scheduler* kernel_scheduler) {
    while (1) {
        Paquete* paquete = recibir_datos(kernel_scheduler->socket, logger);
        if (paquete == NULL) {
            log_error(logger, "Error al recibir datos del kernel scheduler en socket %d", kernel_scheduler->socket);
            close(kernel_scheduler->socket);
            free(kernel_scheduler);
            return NULL;
        }
        int codigo_operacion = *(int*)paquete->campos[0].dato;
        int pid;
        int id_segmento;
        int tam_segmento;
        int direccion_fisica;
        switch (codigo_operacion)
        {
            case CREAR_PROCESO:
                log_info(logger, "Código de operación CREAR_PROCESO recibido del kernel scheduler en socket %d", kernel_scheduler->socket);
                pid = *(int*)paquete->campos[1].dato;
                char* path_programa = (char*)paquete->campos[2].dato;
                t_contexto_proceso* contexto = crear_contexto_proceso(pid, path_programa);
                if (contexto == NULL) {
                    log_error(logger, "Error al crear contexto para PID %d", pid);
                    free(path_programa);
                    break;
                }
                list_add(lista_contextos, contexto);
                crear_tabla_segmentos(pid);
                break;
            case CREAR_SEGMENTO:
                pid = *(int*)paquete->campos[1].dato;
                id_segmento = *(int*)paquete->campos[2].dato;
                tam_segmento = *(int*)paquete->campos[3].dato;
                log_info(logger, "Código de operación CREAR_SEGMENTO recibido del kernel scheduler en socket %d: pid=%d, id_segmento=%d, tam_segmento=%d", kernel_scheduler->socket, pid, id_segmento, tam_segmento);
                asignar_segmento(tam_segmento, pid, id_segmento);
                break;
            case COMPACTACION:
                compactacion();
                if (hilos_esperando_compactacion > 0) {
                    sem_post(&sem_esperar_compactacion);
                }
                avisar_fin_de_compactacion_a_scheduler();
                break;
            case ELIMINAR_SEGMENTO:
                pid = *(int*)paquete->campos[1].dato;
                id_segmento = *(int*)paquete->campos[2].dato;
                log_info(logger, "Código de operación ELIMINAR_SEGMENTO recibido del kernel scheduler en socket %d: pid=%d, id_segmento=%d", kernel_scheduler->socket, pid, id_segmento);
                eliminar_segmento(pid, id_segmento);
                break;

            case PEDIDO_LECTURA_IO:
                pid = *(int*)paquete->campos[1].dato;
                direccion_fisica = *(int*)paquete->campos[2].dato;
                int tam = *(int*)paquete->campos[3].dato;
                leer_en_memoria(direccion_fisica, pid, tam, LEER_DE_MEMORIA_IO);
                break;
            case PEDIDO_ESCRITURA_IO:
                pid = *(int*)paquete->campos[1].dato;
                direccion_fisica = *(int*)paquete->campos[2].dato;
                tam = *(int*)paquete->campos[3].dato;
                char* datos = (char*)paquete->campos[4].dato;
                escribir_en_memoria(direccion_fisica, datos, tam, pid);
                break;
            case PONER_SWAP:
                pid = *(int*)paquete->campos[1].dato;
                log_info(logger, "Código de operación PONER_SWAP recibido del kernel scheduler en socket %d: pid=%d", kernel_scheduler->socket, pid);
                pedir_segmentos_para_mover_a_swap(pid);
                break;
            case SACAR_SWAP:
                pid = *(int*)paquete->campos[1].dato;
                crear_hilo_desuspension(pid);
                break;
            default:
                log_warning(logger, "Código desconocido: %d", codigo_operacion);
                break;
        }
        eliminar_paquete(paquete);
    }
    return NULL;
}


void avisar_fin_de_compactacion_a_scheduler() {
    t_list* datos = list_create();
    t_list* tipos = list_create();
    int codigo_operacion = FIN_COMPACTACION;
    int tipo_codigo = INT;
    list_add(datos, &codigo_operacion);
    list_add(tipos, &tipo_codigo);
    enviar_paquete(kernel_scheduler->socket, logger, datos, tipos);
    list_destroy(datos);
    list_destroy(tipos);
}