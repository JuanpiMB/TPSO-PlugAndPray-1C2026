#include "headers/ciclo_instruccion.h"
#include "headers/registros.h"

// Las globales que usa execute/decode (declaradas en ciclo_instruccion.c)
extern bool desalojar_cpu;
extern bool pc_modificado;
extern t_log* logger;  // la global que todos usan

// Helper: simula un ciclo (decode + execute) sobre un PCB, sin fetch ni red
void probar_instruccion(char* instruccion, t_pcb* pcb) {
    pc_modificado = false;

    log_info(logger, "----------------------------------------");
    log_info(logger, "Instruccion: %s", instruccion);

    t_list* decodificada = decode(instruccion);
    execute(decodificada, pcb);
    list_destroy_and_destroy_elements(decodificada, free);

    // Replica el incremento de pc que hace el ciclo real
    if (!pc_modificado && !desalojar_cpu) {
        pcb->registros.pc++;
    }

    log_registros(&pcb->registros);
}

int main(void) {
    logger = log_create("test_execute.log", "TEST", true, LOG_LEVEL_INFO);

    // PCB de prueba con todo en cero
    t_pcb pcb = {0};
    pcb.pid = 1;

    // Script de prueba (solo instrucciones locales, sin syscalls)
    probar_instruccion("SET AX 6", &pcb);    // AX = 6
    probar_instruccion("SET BX 2", &pcb);    // BX = 2
    probar_instruccion("SUM AX BX", &pcb);   // AX = 6 + 2 = 8
    probar_instruccion("SUB AX BX", &pcb);   // AX = 8 - 2 = 6
    probar_instruccion("SET CX 1", &pcb);    // CX = 1
    probar_instruccion("JNZ CX 0", &pcb);    // CX != 0 -> PC salta a 0
    probar_instruccion("JNZ DX 0", &pcb);    // DX == 0 -> no salta, PC++

    log_destroy(logger);
    return 0;
}