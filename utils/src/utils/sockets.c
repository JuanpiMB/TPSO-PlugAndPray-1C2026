#include <sockets/sockets.h>

int socket_crearTcpServer(char *host, char *port)
{
    int fd; // file descriptor del socket

    struct addrinfo hints, *server_info;

    memset(&hints, 0, sizeof(hints)); // limpia la estructura 
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE; // uso mi IP, servidor
    hints.ai_protocol = 0;
    hints.ai_canonname = NULL;

    getaddrinfo(host, port, &hints, &server_info); // traduzco a direccioens validas

    struct addrinfo *addr; // para recorrer la lista

    for (addr = server_info; addr != NULL; addr = addr->ai_next) // itero sobre todas las direcciones posibles
    {
        fd = socket(addr->ai_family, addr->ai_socktype, // creo el socket
                    addr->ai_protocol);
        if (fd == -1)
            continue;

        if (bind(fd, addr->ai_addr, addr->ai_addrlen) == 0) // intento asociar el socket al puerto
            break; // FUNCIONO

        
        close(fd); // no funciono y prueba con el siguiente
    }

    freeaddrinfo(server_info);

    if (addr == NULL)
        return -1;

    int listening = listen(fd, SOMAXCONN); // pone el socket en modo servidor

    if (listening == -1)
        return -1;

    return fd; // devuelve el socket listo
}

int socket_aceptar_conexion(int server_fd)
{
    struct sockaddr_in client_addr; // aca se guarda la info del cliente
    socklen_t client_addrlen = sizeof(struct sockaddr_in); // tamaño de la estructura

    int client_fd = accept(server_fd, (void *)&client_addr, &client_addrlen); // acepta la conexion

    return client_fd; // devuelvo socket del cliente
}
