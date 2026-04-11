# include <utils/conexiones.h>

/////////////////////

t_paquete *crear_paquete(int codigo_op) {
    t_paquete* paquete = malloc(sizeof(t_paquete)); // reservo memoria para el paquete 
    if (paquete == NULL) return NULL; // en caso de que falle el malloc

    paquete -> codigo_operacion = codigo_op; // guardo el TIPO de paquete

    paquete -> buffer = malloc(sizeof(t_buffer)); // reservo memoria para el buffer del paquete (contiene tamaño y datos)
    if (paquete -> buffer == NULL){ // si falla este malloc quiero liberar lo que reserve asi no pierdo memoria
        free(paquete); 
        return NULL;
    }

    paquete -> buffer -> size = 0; // inicializo el tamaño 
    paquete -> buffer -> stream = NULL;  // inicializo los datos , no hay memoria todavia 

    return paquete; 
}

void eliminar_paquete(t_paquete* paquete) // borro todos los datos del paquete
{
	free(paquete->buffer->stream);
	free(paquete->buffer);
	free(paquete);
}

void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio)
{
    // agranda el buffer
    void* nuevo_stream = realloc(paquete -> buffer -> stream, paquete -> buffer -> size + tamanio + sizeof(int));

    if (nuevo_stream == NULL) return; // evito perder el puntero original

    paquete -> buffer -> stream = nuevo_stream; // actualizo el puntero al nuevo bloque de memoria 

    memcpy((char*)paquete -> buffer -> stream + paquete-> buffer->size, &tamanio, sizeof(int)); // guardo el tamaño del dato

    memcpy((char*)paquete -> buffer->stream + paquete -> buffer-> size + sizeof(int),valor,tamanio); // copio el dato real

    paquete -> buffer -> size += tamanio+ sizeof(int);  // actualizo tamaño total del buffer
}

void paquete_addString(t_paquete* paquete, char* str)
{
    uint32_t length = strlen(str) + 1; // incluye '\0'

    // primero guardo el tamaño
    agregar_a_paquete(paquete, &length, sizeof(uint32_t));

    // después el string
    agregar_a_paquete(paquete, str, length);
}


char* leer_string_buffer(t_buffer * buffer){
    uint32_t length = paquete_getUInt32(buffer);  // leo el tamaño 

    char *str = malloc(length);  // reservo memoria para el string
    if (str == NULL) return NULL; 

    memcpy(str, (char*)buffer -> stream + buffer -> offset, length); // copio el string desde e lbuffer

    buffer -> offset += length; // avanza el puntero
    
    return str; 
}
int paquete_addUInt32(t_paquete *paquete, uint32_t value){
    return agregar_a_paquete(paquete, &value , sizeof(uint32_t)); // agrega un entero de 32 bits
}
int paquete_getUInt32(t_buffer *buffer){
    uint32_t value; 

    memcpy(&value, (char*)buffer-> stream + buffer -> offset , sizeof(uint32_t)); //le 4 bytes del buffer, los guarda en value
    buffer -> offset += sizeof(uint32_t); // avanza el puntero
    return value; 
}

int enviar_paquete(t_paquete* paquete, int socket_cliente)
{
	uint32_t bytes = paquete->buffer->size + 2*sizeof(uint32_t); // calculo la cantidad de bytes a enviar

	void* a_enviar = serializar_paquete(paquete, bytes); // convierto el paquete en un bloque continuo de memoria
    if(a_enviar == NULL) return -1; 

    uint32_t enviados = 0; 

    while (enviados < bytes){ // envio TODO el paquete, send por su cuenta solo puede enviar una parte
        int resultado = send(socket_cliente,(char*)a_enviar + enviados, bytes - enviados, 0);
                        //    a donde         desde donde                cuanto falta     flags
        if(resultado <= 0){ // error o desconexion
            free(a_enviar); 
            return -1;
        }
        enviados += resultado; 
    }
	free(a_enviar);
    return 0;
}


void* serializar_paquete(t_paquete* paquete, uint32_t bytes)
{
    void* buffer = malloc(bytes); //resservo memoria para el paquete serializado
    if(buffer == NULL) return NULL; // verifico error de memoria

    uint32_t offset = 0; //una variable para poder moverme dentro del buffer
 
    memcpy((char*)buffer + offset, &(paquete->codigo_operacion), sizeof(uint32_t)); // copio el codigo de operacion al inico del buffer
    offset += sizeof(uint32_t);  // avanzo el "cursor"

    memcpy((char*)buffer + offset, &(paquete->buffer->size), sizeof(uint32_t)); // copio el tamaño del stream
    offset += sizeof(uint32_t); 

    memcpy((char*)buffer + offset, paquete->buffer->stream,paquete->buffer->size);  // copio los datos reales del paquete

    return buffer; 
}


t_list* recibir_paquete(int socket_cliente)
{
	uint32_t size;
	uint32_t desplazamiento = 0;
	void * buffer;
	t_list* valores = list_create();
	uint32_t tamanio;
    uint32_t codigo_operacion;

	// recibo el codigo de operacion 
    if(recv(socket_cliente, &codigo_operacion, sizeof(uint32_t), MSG_WAITALL) <= 0){
        return NULL; 
    }

    // recibo tamaño total del buffer 
    buffer = recibir_buffer((int*)&size, socket_cliente); 
    if (buffer == NUL) return NULL; 

    // recorrer el buffer
    while (desplazamiento < size){
        // leo tamaño del dato
        memcpy(&tamanio, (char*)buffer + desplazamiento, sizeof(uint32_t)); 
        desplazamiento+= sizeof(uint32_t); 
    

        // reservar memoria 
        char* valor = malloc(tamanio + 1); 
        if(valor == NULL) break; 

        // copiar datos
        memcpy(valor, (char*)buffer + desplazamiento, tamanio); 
        valor[tamanio] = '\0'; // verifica que esa un string valido

        desplazamiento += tamanio; 

        //agrego a la lista 
        list_add(valores,valor);
    }

    free(buffer); 
    return valores; 
}



void* recibir_buffer(int* size, int socket_cliente)
{
	void * buffer;

	recv(socket_cliente, size, sizeof(int), MSG_WAITALL);
	buffer = malloc(*size);
	recv(socket_cliente, buffer, *size, MSG_WAITALL);

	return buffer;
}



