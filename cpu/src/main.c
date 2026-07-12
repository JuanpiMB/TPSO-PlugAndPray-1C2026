#include <headers/main.h>

int main(int argc, char* argv[]) {
    inicializar_cpu(argc, argv);
    while (1) {
        sem_wait(&sem_pcb_disponible);
        sem_wait(&sem_contexto_listo);
        t_pcb* pcb_actualizado = ciclo_de_instrucciones();
        if (pcb_actualizado == NULL) {
            log_error(logger, "Error al ejecutar el ciclo de instrucciones");
            continue;
        }

        int pid_devuelto = pcb_actualizado->pid;

        pcb_en_ejecucion = NULL;
        
        free(pcb_actualizado);
        
        log_info(logger, "Recursos del PCB liberados");

        enviar_pcb(pid_devuelto, motivo_desalojo);
    }
    sleep(1000000);
    return 0;
}
