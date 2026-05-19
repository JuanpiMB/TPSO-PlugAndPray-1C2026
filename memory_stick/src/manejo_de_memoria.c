#include <headers/manejo_de_memoria.h>

char* leer_memoria(int inicio, int bytes) {
    char* buffer = malloc(bytes);
    if (buffer == NULL) {
        fprintf(stderr, "Error al asignar memoria\n");
        return NULL;
    }
    memcpy(buffer, memoria + inicio, bytes);
    return buffer;
}

void* escribir_memoria(int inicio, void* datos, int bytes) {
    memcpy(memoria + inicio, datos, bytes);
    return memoria + inicio;
}