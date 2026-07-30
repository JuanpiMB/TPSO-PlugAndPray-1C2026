#include <headers/stdout.h>

void enviar_fin_stdout(int socket, int pid){
    int codigo_operacion = FIN_STDOUT;
    t_list* datos_respuesta = list_create();
    t_list* tipos_respuesta = list_create();
    int tipo_int = INT;

    list_add(datos_respuesta, &codigo_operacion);
    list_add(tipos_respuesta, &tipo_int);

    list_add(datos_respuesta, &pid);
    list_add(tipos_respuesta, &tipo_int);

    enviar_paquete(socket, logger, datos_respuesta, tipos_respuesta);

    list_destroy(datos_respuesta);
    list_destroy(tipos_respuesta);
}