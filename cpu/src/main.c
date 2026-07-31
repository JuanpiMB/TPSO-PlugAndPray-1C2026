#include <headers/main.h>

int main(int argc, char* argv[]) {
    inicializar_cpu(argc, argv);
    log_info(logger, "Espero el semaforo de tamaño maximo de segmento");
    sem_wait(&sem_tam_max_segmento_listo);//para saber que el kernel memory mando el tamaño maximo del segmento
    log_info(logger, "Recibido el semaforo de tamaño maximo de segmento");

    while (1) {
        log_info(logger, "Espero el semaforo de pcb disponible");
        sem_wait(&sem_pcb_disponible);
        log_info(logger, "Recibido el semaforo de pcb disponible");
        log_info(logger, "Espero el semaforo de contexto listo");
        sem_wait(&sem_contexto_listo);
        log_info(logger, "Recibido el semaforo de contexto listo");

        t_pcb* pcb_actualizado = ciclo_de_instrucciones();
        if (pcb_actualizado == NULL) {
            log_error(logger, "Error al ejecutar el ciclo de instrucciones");
            continue;
        }

        int pid_devuelto = pcb_actualizado->pid;

        pcb_en_ejecucion = NULL;
        free(pcb_actualizado);
        sem_post(&sem_cpu_libre);
        
        log_info(logger, "Recursos del PCB liberados");

        // Solo avisamos explícitamente al Kernel si fue por fin de Quantum (o Seg Fault).
        // Si fue SYSCALL o EXIT, el paquete ya viajó adentro de enviar_syscall().
        if (motivo_desalojo == MOTIVO_INTERRUPCION || motivo_desalojo == MOTIVO_SEG_FAULT) {
            enviar_pcb(pid_devuelto, motivo_desalojo);
        }
    }
    sleep(1000000);
    return 0;
}
