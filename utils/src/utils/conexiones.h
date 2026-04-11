#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <commons/collections/list.h>

typedef struct
{
    uint32_t size;
    uint32_t offset;
    void *stream;
} t_buffer;

typedef struct
{
    t_opcode codigo_operacion;
    t_buffer *buffer;

} t_paquete;

// creación / destrucción
t_paquete *crear_paquete(t_opcode codigo_op);
void eliminar_paquete(t_paquete* paquete);

// agregar datos
void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio);
int paquete_addString(t_paquete* paquete, char* str);
int paquete_addUInt32(t_paquete* paquete, uint32_t value);

// lectura
char* leer_string_buffer(t_buffer* buffer);
uint32_t paquete_getUInt32(t_buffer* buffer);

// envío / recepción
int enviar_paquete(t_paquete* paquete, int socket_cliente);
void* serializar_paquete(t_paquete* paquete, uint32_t bytes);

t_list* recibir_paquete(int socket_cliente);
void* recibir_buffer(int* size, int socket_cliente);


