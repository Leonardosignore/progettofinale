#include "fifo_queue.h"


// Funzione per inizializzare una coda FIFO
// La coda FIFO è rappresentata da una struttura che contiene un puntatore alla testa e alla coda della lista
// La testa rappresenta il primo elemento della coda, mentre la coda rappresenta l'ultimo elemento
// Se la coda è vuota, entrambi i puntatori sono NULL
fifo_t * fifo_init (queue_t * root){
    if (root == NULL) return NULL; 

    fifo_t * fifo_queue = malloc (sizeof(fifo_t));

    if (fifo_queue == NULL) xtermina("errore malloc",QUI);

    fifo_queue -> head = root;
    fifo_queue -> tail = root; 

    return fifo_queue;
}

// Funzione per creare un nuovo nodo della coda
// Il nodo contiene un codice e un puntatore al nodo successivo
// Se il codice è negativo, viene stampato un errore e il programma termina
queue_t * queue_crea_nodo (int codice){

    if (codice < 0) fprintf (stderr, "errore codice da inserire in queue");

    queue_t * nodo = malloc (sizeof(queue_t));
    if (nodo == NULL) xtermina("errore malloc\n",QUI);

    nodo -> codice = codice;
    nodo -> next = NULL;
    return nodo;
}


// Funzione per estrarre un nodo dalla coda FIFO
// Se la coda è vuota, ritorna -1
// Altrimenti, rimuove il nodo in testa e ritorna il suo codice
int queue_estrai (fifo_t * q){

    if (q == NULL) return -1;

    if (q->head == NULL) return -1; //lista vuota

    queue_t* nodo_rimosso = q->head;
    int codice_nodo_rimosso = nodo_rimosso -> codice; //salvo il codice del nodo estratto

    q -> head = q -> head -> next; //elimino il nodo in testa

    if (q -> head == NULL) q -> tail = NULL;

    free(nodo_rimosso); //libero la memoria del nodo rimosso

    return codice_nodo_rimosso;
    
}


// Funzione per inserire un nuovo nodo nella coda FIFO
// Se la coda è NULL, ritorna -1
// Altrimenti, crea un nuovo nodo con il codice specificato e lo aggiunge alla coda
int queue_inserisci (fifo_t * q, int codice){

    if (q == NULL) return -1; 

    queue_t * nodo_da_aggiungere = queue_crea_nodo (codice);
    if (nodo_da_aggiungere == NULL) xtermina("errore creazione nodo\n",QUI);

    if (q -> tail == NULL) {
        q -> tail = nodo_da_aggiungere;
        q -> head = q -> tail; 
    } else {
        q -> tail -> next = nodo_da_aggiungere;
        q -> tail = nodo_da_aggiungere;
    }

    return 0; 
}

// Funzione per verificare se la coda FIFO è vuota
// Ritorna 1 se la coda è vuota, altrimenti ritorna 0
int queue_isEmpty(fifo_t *q) {
    return q->head == NULL || q->tail == NULL; 
}