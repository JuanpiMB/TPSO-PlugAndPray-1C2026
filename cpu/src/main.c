#include <headers/main.h>

int main(int argc, char* argv[]) {
    inicializar_cpu(argc, argv);
    while (1) {
        sem_wait(&sem_contexto_listo); 
        ciclo_de_instrucciones();  // Modifica el global pcb_en_ejecucion
        enviar_pcb();   // usa la variable global
        log_info(logger, "PCB enviado al kernel scheduler");
    }
    sleep(1000000);
    return 0;
}