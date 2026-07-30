#include <headers/stdin.h>

char* recibir_input_teclado(int tam_bytes){
    char* raw_input = string_new();
    string_append(&raw_input,readline(">"));
    int len_input = string_length(raw_input);

    char* input = malloc (tam_bytes);

    if(len_input >= tam_bytes){
        if (len_input > tam_bytes) log_warning(logger, "El comando ingresado excede el tamaño máximo permitido de %d bytes. Se truncará el comando a %d bytes.", tam_bytes, tam_bytes);
    
        memcpy(input, raw_input, tam_bytes);
        log_info(logger, "Comando truncado: %.*s", tam_bytes, input);
    } else {
        memcpy(input, raw_input, len_input);
        memset(input, '\0', tam_bytes - len_input);
        log_info(logger, "Comando ingresado: %.*s", tam_bytes, input);
    }
    free(raw_input);
    return input;
}

void enviar_input_teclado(int socket, int pid, char* input_teclado, int tam_bytes){
    int codigo_operacion = FIN_STDIN;
    int tipo_int = INT;
    int tipo_buffer = RAW_BUFFER;

    t_raw_buffer raw;
    raw.buffer = input_teclado;
    raw.tam = tam_bytes;

    t_list* datos_respuesta = list_create();
    t_list* tipos_respuesta = list_create();

    list_add(datos_respuesta, &codigo_operacion);
    list_add(tipos_respuesta, &tipo_int);

    list_add(datos_respuesta, &pid);
    list_add(tipos_respuesta, &tipo_int);

    list_add(datos_respuesta, &raw);
    list_add(tipos_respuesta, &tipo_buffer);

    enviar_paquete(socket, logger, datos_respuesta, tipos_respuesta);
    list_destroy(datos_respuesta);
    list_destroy(tipos_respuesta);
}