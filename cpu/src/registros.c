#include "headers/registros.h"

uint32_t leer_registro (t_registros* reg, char* nombre){
    if (string_equals_ignore_case(nombre,"PC")) return reg->pc;
    if (string_equals_ignore_case(nombre,"AX")) return reg->ax;
    if (string_equals_ignore_case(nombre,"BX")) return reg->bx;
    if (string_equals_ignore_case(nombre,"CX")) return reg->cx;
    if (string_equals_ignore_case(nombre,"DX")) return reg->dx;
    if (string_equals_ignore_case(nombre,"EAX")) return reg->eax;
    if (string_equals_ignore_case(nombre,"EBX")) return reg->ebx;
    if (string_equals_ignore_case(nombre,"ECX")) return reg->ecx;
    if (string_equals_ignore_case(nombre,"EDX")) return reg->edx;
    if (string_equals_ignore_case(nombre,"SI")) return reg->si;
    if (string_equals_ignore_case(nombre,"DI")) return reg->di;
    
    log_error(logger, "Registro no válido en lectura: %s", nombre);
    return 0;
}

void escribir_registro (t_registros* reg, char* nombre, uint32_t valor){
    if (string_equals_ignore_case(nombre,"PC")) reg->pc = valor;
    else if (string_equals_ignore_case(nombre,"AX")) reg->ax = (uint8_t) valor;
    else if (string_equals_ignore_case(nombre,"BX")) reg->bx = (uint8_t) valor;
    else if (string_equals_ignore_case(nombre,"CX")) reg->cx = (uint8_t) valor;
    else if (string_equals_ignore_case(nombre,"DX")) reg->dx = (uint8_t) valor;
    else if (string_equals_ignore_case(nombre,"EAX")) reg->eax = valor;
    else if (string_equals_ignore_case(nombre,"EBX")) reg->ebx = valor;
    else if (string_equals_ignore_case(nombre,"ECX")) reg->ecx = valor;
    else if (string_equals_ignore_case(nombre,"EDX")) reg->edx = valor;
    else if (string_equals_ignore_case(nombre,"SI")) reg->si = valor;
    else if (string_equals_ignore_case(nombre,"DI")) reg->di = valor;

    else log_error(logger, "Registro no válido en escritura: %s", nombre);
}

uint32_t tamano_registro(char* nombre) {
    if (string_equals_ignore_case(nombre, "AX") || string_equals_ignore_case(nombre, "BX") ||
        string_equals_ignore_case(nombre, "CX") || string_equals_ignore_case(nombre, "DX"))
        return 1;      // los uint8_t
    return 4;          // PC, EAX..EDX, SI, DI — los uint32_t
}

//para pruebas unitarias

void log_registros(t_registros* reg) {
    log_info(logger, "Registros -> PC:%u | AX:%u BX:%u CX:%u DX:%u | EAX:%u EBX:%u ECX:%u EDX:%u | SI:%u DI:%u",
        reg->pc, reg->ax, reg->bx, reg->cx, reg->dx,
        reg->eax, reg->ebx, reg->ecx, reg->edx,
        reg->si, reg->di);
}