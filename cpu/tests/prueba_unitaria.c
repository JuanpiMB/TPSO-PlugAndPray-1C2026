#include "headers/ciclo_instruccion.h"
#include "headers/registros.h"
#include "headers/mmu.h"

// Las globales que usa execute/decode (declaradas en ciclo_instruccion.c)
extern bool desalojar_cpu;
extern bool pc_modificado;
extern t_log* logger;  // la global que todos usan

//t_list *tabla_segmentos_local;        // la poblará guardar_contexto; HOY la puebla el test
//uint32_t tam_sticks[] = {16, 32, 16}; // lo poblará el contrato con Memory; HOY hardcodeado
//int cant_sticks = 3;
//int tam_max_segmento = 16; // lo poblará INFO_MEMORIA; HOY fijo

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

    // ---------- Tests MMU ----------
    log_info(logger, "========== TESTS MMU ==========");

    int stick; uint32_t off; bool ok;

    tabla_segmentos_local = list_create();
    t_segmento* s0 = malloc(sizeof(t_segmento));
    s0->id = 0; s0->inicio = 0;  s0->tam = 20;
    t_segmento* s2 = malloc(sizeof(t_segmento));
    s2->id = 2; s2->inicio = 40; s2->tam = 10;    // id salteado a propósito (post MEM_FREE)
    list_add(tabla_segmentos_local, s0);
    list_add(tabla_segmentos_local, s2);

    uint32_t base, lim;
    ok = obtener_base_y_limite(0, &base, &lim);
    log_info(logger, "seg 0: ok=%d base=%u lim=%u (espero 1, 0, 20)", ok, base, lim);
    ok = obtener_base_y_limite(2, &base, &lim);
    log_info(logger, "seg 2: ok=%d base=%u lim=%u (espero 1, 40, 10)", ok, base, lim);
    ok = obtener_base_y_limite(1, &base, &lim);
    log_info(logger, "seg 1: ok=%d (espero 0 — no existe, SEG_FAULT)", ok);

    // descomposicion_dir_fisica sobre {16, 32, 16}
    ok = descomposicion_dir_fisica(20, &stick, &off);
    log_info(logger, "dir 20 -> ok=%d stick=%d off=%u (espero 1, 1, 4)", ok, stick, off);

    ok = descomposicion_dir_fisica(15, &stick, &off);
    log_info(logger, "dir 15 -> ok=%d stick=%d off=%u (espero 1, 0, 15)", ok, stick, off);

    ok = descomposicion_dir_fisica(16, &stick, &off);
    log_info(logger, "dir 16 -> ok=%d stick=%d off=%u (espero 1, 1, 0)  [costura]", ok, stick, off);

    ok = descomposicion_dir_fisica(63, &stick, &off);
    log_info(logger, "dir 63 -> ok=%d stick=%d off=%u (espero 1, 2, 15) [ultimo byte]", ok, stick, off);

    ok = descomposicion_dir_fisica(64, &stick, &off);
    log_info(logger, "dir 64 -> ok=%d (espero 0 = fuera de memoria)", ok);

    // validar_acceso (limite 100)
    log_info(logger, "validar(0,100,100)=%d (espero 1)", validar_acceso(0, 100, 100));
    log_info(logger, "validar(90,10,100)=%d (espero 1)", validar_acceso(90, 10, 100));
    log_info(logger, "validar(90,11,100)=%d (espero 0 SEG_FAULT)", validar_acceso(90, 11, 100));
    log_info(logger, "validar(100,1,100)=%d (espero 0 SEG_FAULT)", validar_acceso(100, 1, 100));

    // acceso_cruzado_sticks
    log_info(logger, "cruza(15,2)=%d (espero 1: bytes 15-16 cruzan)", acceso_cruzado_sticks(15, 2));
    log_info(logger, "cruza(17,30)=%d (espero 0: cabe en stick 1)", acceso_cruzado_sticks(17, 30));

    log_destroy(logger);
    return 0;
}