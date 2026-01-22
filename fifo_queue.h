#include "xerrori.h"

typedef struct queue {
    int codice; 
    struct queue * next;
} queue_t;

typedef struct fifo {
    queue_t * head; 
    queue_t * tail;
} fifo_t;

fifo_t * fifo_init (queue_t * root);
queue_t * queue_crea_nodo (int codice);
int queue_estrai (fifo_t * q);
int queue_inserisci (fifo_t * q, int codice);
int queue_isEmpty (fifo_t * q);