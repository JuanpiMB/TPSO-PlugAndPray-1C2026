#include <headers/swap.h>

void crear_archivo_swap(){
    char* path_swap = configuracion->swap_file_path;
    FILE* swap_file;
    swap_file = fopen(path_swap, "a+");
    if (swap_file == NULL) {
        free(path_swap);
        return;
    }
    int swap_file_desc = fileno(swap_file);
    int cant_bytes = configuracion->swap_file_size;
    ftruncate(swap_file_desc, cant_bytes);
    mapeo_swap = mmap(0, cant_bytes, PROT_READ | PROT_WRITE, MAP_SHARED, swap_file_desc, 0);
    if (mapeo_swap == MAP_FAILED) {
            fclose(swap_file);
            return;
        }
    fclose(swap_file);
    return;
}

bool escribir_archivo_swap(int num_bloque, char* datos){
    char* inicio_bloque = (char*)mapeo_swap + (num_bloque * configuracion->block_size);
    memcpy(inicio_bloque, datos, configuracion->block_size);
    if (msync(inicio_bloque, configuracion->block_size, MS_SYNC) == -1) {
        return false;
    }
    log_info(logger, "## Escritura del bloque: %d", num_bloque);
    return true;
}

void leer_archivo_swap(int num_bloque, char* buffer){
    char* inicio_bloque = (char*)mapeo_swap + (num_bloque * configuracion->block_size);
    memcpy(buffer, inicio_bloque, configuracion->block_size);
    log_info(logger, "## Lectura del bloque: %d", num_bloque);
}