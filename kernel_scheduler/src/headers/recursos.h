#ifndef HEADER_RECURSOS_H_
#define HEADER_RECURSOS_H_

#include <headers/estructuras.h>

//void adquirir_recurso(t_recurso_mutex *recurso, t_pcb *requester);
//void liberar_recurso(t_recurso_mutex *recurso, t_pcb *proceso);
t_pcb* buscar_pcb_por_pid(int pid);


#endif /*HEADER_RECURSOS_H_*/