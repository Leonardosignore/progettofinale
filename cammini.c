#include "xerrori.h"
#include "fifo_queue.h"
#include <sys/times.h>



typedef struct {
  int codice;         // codice attore 
  char *nome;         // nome attore
  int anno;           // anno di nascita 
  int numcop;         // numero coprotagonisti 
  int *cop;           // array coprotagonisti
} attore;

//definizione dell'albero binario di ricerca
typedef struct abr {
    int codAttore; //codice dell'attore
    attore * padre; //puntatore alla struttura dati del padre
    struct abr* attoreSx;
    struct abr* attoreDx;
} abr_t;


//inizializza un nodo dell'albero binario di ricerca
abr_t * abr_init (int codice){
    abr_t * abr = malloc(sizeof(abr_t));
    if (abr == NULL) xtermina("errore MALLOC", QUI);
    abr -> padre = NULL;
    abr-> codAttore = codice;
    abr -> attoreSx = NULL; 
    abr -> attoreDx = NULL;

    return abr; 
}

//crea un nodo dell'albero binario di ricerca
abr_t * abr_crea_nodo(int codAttore, attore* padre) {
    abr_t* nodo = malloc(sizeof(abr_t));
    nodo->codAttore = codAttore;
    nodo -> padre = padre;
    nodo->attoreSx = NULL;
    nodo->attoreDx = NULL;
    return nodo;
}

//ignora i duplicati
abr_t * abr_inserisci_nodo(abr_t* abr, abr_t* nodo) {
    if (abr == NULL) {
        return nodo;
    } else if (nodo -> codAttore < abr->codAttore) {
        abr->attoreSx = abr_inserisci_nodo(abr->attoreSx, nodo);
    } else if (nodo ->codAttore > abr->codAttore) {
        abr->attoreDx = abr_inserisci_nodo(abr->attoreDx, nodo);
    } else {
        free(nodo); //nodo duplicato
    }
    return abr;
}


//ricerca all'interno dell' abr, restituisce il padre se lo trova -1 altrimenti
attore* abr_cerca_nodo(abr_t* abr, int codice) {
    if (abr == NULL) return NULL;
    if (abr->codAttore == codice) return abr -> padre;
    else if (codice > abr->codAttore) return abr_cerca_nodo(abr->attoreDx, codice);
    else return abr_cerca_nodo(abr->attoreSx, codice);
}


//rimuovo partendo dalle foglie
void abr_distruggi(abr_t* abr) {
    if (abr == NULL) return;
    abr_distruggi(abr->attoreSx);
    abr_distruggi(abr->attoreDx);
    free(abr);
}


typedef struct {
    char **lines;
    int index;           // Numero di elementi attualmente nel buffer
    int capacity;        // Capacità massima del buffer
    int read_pos;        // Posizione di lettura (per i consumatori)
    int write_pos;       // Posizione di scrittura (per il produttore)
    pthread_mutex_t *mutex;
    pthread_cond_t *empty;  // Segnala quando c'è spazio
    pthread_cond_t *full;   // Segnala quando ci sono dati
    int numConsumatori;
    attore** attori;
    int numAttori;
} buffer_t;

typedef struct {
    int a,b; 
    attore** attori;
    int numAttori; // Numero di attori
} data_bfs;


void buffer_put (buffer_t *buffer, char *line) {
        pthread_mutex_lock(buffer->mutex);
        
        // Attendo che ci sia spazio nel buffer
        while (buffer->index >= buffer->capacity) {
            pthread_cond_wait(buffer->full, buffer->mutex);
        }

        if (line == NULL) {
            buffer->lines[buffer->write_pos] = NULL; // Segnala la fine del buffer
            buffer->write_pos = (buffer->write_pos + 1) % buffer->capacity;
            buffer->index++;
            pthread_cond_broadcast(buffer->empty); // Segnala a tutti i consumatori che il produttore ha finito
            pthread_mutex_unlock(buffer->mutex);
            return;
        }

        // Aggiungo la riga al buffer
        buffer->lines[buffer->write_pos] = malloc(strlen(line) + 1);
        if (buffer->lines[buffer->write_pos] == NULL) {
            pthread_mutex_unlock(buffer->mutex);
            xtermina("errore malloc linea",QUI);
        }
        strcpy(buffer->lines[buffer->write_pos], line);

        buffer->write_pos = (buffer->write_pos + 1) % buffer->capacity;
        buffer->index++;

        free(line);

        pthread_cond_signal(buffer->empty); // Segnala che c'è un nuovo dato
        pthread_mutex_unlock(buffer->mutex);
}

char* buffer_get (buffer_t *buff){
        pthread_mutex_lock(buff->mutex);

        // Attendo che ci siano dati nel buffer
        while (buff->index == 0) {
            pthread_cond_wait(buff->empty, buff->mutex);
        }

        
        if(buff->lines[buff->read_pos] == NULL) {
            pthread_mutex_unlock(buff->mutex);
            return NULL; // Indica che il produttore ha finito
        }

        char *line = buff->lines[buff->read_pos];
        buff->read_pos = (buff->read_pos + 1) % buff->capacity;
        buff->index--;

        pthread_cond_signal(buff->full); // Segnala che c'è spazio disponibile
        pthread_mutex_unlock(buff->mutex);

        return line; 
}

attore** parseNomi (const char * nomefile, buffer_t *buff){
    //apro il file dei nomi degli attori
    FILE *fileNomi = xfopen(nomefile, "r", QUI);

    char *line = NULL;
    size_t len = 0;
    ssize_t read;
    
    int size = INITIAL_SIZE; 
    int attoriAllocati = 0;

    // Inizializzo l'array di attori
    attore **attori = malloc(sizeof(attore*) * size);
    if (attori == NULL) termina("errore malloc attori\n");

    //leggo tutto il file riga per riga
    // e creo un attore per ogni riga
    while ((read = getline(&line, &len, fileNomi)) != -1) {
        // Ridimensiona l'array se necessario
        if (attoriAllocati >= size) {
            size *= 2;
            attori = realloc(attori, size * sizeof(attore*));
            if (attori == NULL) termina("errore realloc attori");
        }
        
        // Alloca memoria per il nuovo attore
        attori[attoriAllocati] = malloc(sizeof(attore));
        if (attori[attoriAllocati] == NULL) termina("errore malloc attore");

        // Parsing della riga usando strtok
        char *token = strtok(line, "\t");
        if (token == NULL) {
            xtermina( "riga malformata:\n",QUI);
            free(attori[attoriAllocati]);
            continue;
        }
        int codice = atoi(token);

        token = strtok(NULL, "\t");
        if (token == NULL) {
            xtermina("riga malformata\n",QUI);
            free(attori[attoriAllocati]);
            continue;
        }
        char *nome = malloc(strlen(token) + 1);
        if (nome == NULL) termina("errore malloc nome");
        strcpy(nome, token);

        token = strtok(NULL, "\t");
        if (token == NULL) {
            xtermina("riga malformata\n", QUI);
            free(nome);
            free(attori[attoriAllocati]);
            continue;
        }
        int anno = atoi(token);

        // Assegna i valori all'attore e inizializza i campi
        attori[attoriAllocati]->codice = codice;
        attori[attoriAllocati]->nome = nome;
        attori[attoriAllocati]->anno = anno;
        attori[attoriAllocati]->numcop = 0;
        attori[attoriAllocati]-> cop = NULL;

        attoriAllocati++;
    }
    
    // Pulizia
    free(line); 
    fclose(fileNomi);
    
    // ridimensiona l'array alla dimensione esatta
    if (attoriAllocati < size) {
        attori = realloc(attori, attoriAllocati * sizeof(attore*));
    }
    
    buff -> numAttori = attoriAllocati;

    return attori;
}

buffer_t* buffer_init (buffer_t *buff, int numConsumatori) {
    buff = malloc (sizeof(buffer_t));
    if (buff == NULL) termina("errore malloc buffer");

    buff->lines = malloc(sizeof(char*) * INITIAL_SIZE);
    if (buff->lines == NULL) termina("errore malloc lines");
    
    buff->index = 0;
    buff -> read_pos = 0;
    buff -> write_pos = 0; 
    buff->capacity = INITIAL_SIZE;

    buff -> mutex = malloc(sizeof(pthread_mutex_t));
    if(buff->mutex == NULL) termina("errore malloc mutex");
    pthread_mutex_init(buff->mutex, NULL);

    buff -> empty = malloc(sizeof(pthread_cond_t));
    if(buff->empty == NULL) termina("errore malloc empty");
    pthread_cond_init(buff->empty, NULL);

    buff -> full = malloc(sizeof(pthread_cond_t));
    if(buff->full == NULL) termina("errore malloc full");
    pthread_cond_init(buff->full, NULL);

    buff->numConsumatori = numConsumatori;

    return buff;
}

void buffer_destroy(buffer_t *buff) {
    if (buff == NULL) return;

    free(buff->lines);
    
    pthread_mutex_destroy(buff->mutex);
    free(buff->mutex);
    
    pthread_cond_destroy(buff->empty);
    free(buff->empty);
    
    pthread_cond_destroy(buff->full);
    free(buff->full);

    free(buff);
}

void produttore (buffer_t *buffer, const char* grafofile) {
    FILE *fileGrafo = xfopen(grafofile, "r", QUI);
    char *line = NULL;
    size_t len = 0;
    ssize_t read;
    
    //effettuo la lettura del file grafo
    // e metto le righe nel buffer con buffer_put
    while ((read = getline(&line, &len, fileGrafo)) != -1) {
        char *line_copy = strdup(line);  // Crea una copia
        buffer_put(buffer, line_copy);   // Metti la copia nel buffer
    }

    
    // Segnala la fine del buffer ai consumatori
    // inserendo NULL per ogni consumatore
    for(int i = 0; i < buffer -> numConsumatori; i++){
        buffer_put(buffer, NULL); 
    }


    // Pulizia
    free(line);
    fclose(fileGrafo);

}

int confronta_per_codice(const void *a, const void *b) {
    // a e b sono puntatori a puntatori ad attore (attore**)
    attore *attore1 = *(attore**)a;
    attore *attore2 = *(attore**)b;
    
    return attore1->codice - attore2->codice;
}

//ritorna l'indice nella struttura dati attori se trova l'attore col codice cercato, -1 altrimenti
int cerca_per_codice(attore **attori, int num_attori, int codice_cercato) {
    // Crea un attore temporaneo con il codice da cercare
    attore temp_attore = {.codice = codice_cercato};
    attore *temp_ptr = &temp_attore;
    
    // Uso la bsearch
    attore **risultato = (attore**)bsearch(&temp_ptr, attori, num_attori, sizeof(attore*), confronta_per_codice);

    int index = risultato ? (risultato - attori) : -1;
                                    
    return index;
}

void *consumatore (void *arg){
    //ricevo il buffer come argomento
    buffer_t *buff = (buffer_t *)arg;
    if (buff == NULL) {
        xtermina("errore buffer consumatore", QUI);
    }

    while (1) {
        //effettuo la get del buffer fino a che non leggo NULL
        char * line = buffer_get(buff);
        
        if (line == NULL){
            return NULL;
        }

        char *save_ptr = NULL; //strtok_r

        //prendo il codice dell'attore e lo ricerco all'interno della struttura dati attori
        //costruita in precedenza dalla funzione parseNomi
        char *token = strtok_r(line, "\t", &save_ptr); //codice

        if(token == NULL) {
            xtermina("Riga malformata\n", QUI);
            free(line);
            continue;
        }
        
        
        int codice = atoi(token);

        
        int index = cerca_per_codice(buff->attori, buff -> numAttori , codice);


        if (index == -1) {
            xtermina("Attore non trovato.\n", QUI);
            free(line);
            continue;
        }
        
        token = strtok_r(NULL, "\t", &save_ptr);
        if(token == NULL) {
            xtermina("Riga malformata\n", QUI);
            free(line);
            continue;
        }

        int sizeCop = atoi(token);
        
        buff -> attori[index] -> cop = malloc(sizeof(int) * sizeCop);
        if (buff -> attori[index] -> cop == NULL) xtermina("errore malloc cop",QUI);

        //costruisco l'array dei coprotagonisti per l'attore corrente
        for (int i = 0; i < sizeCop; i++) {
            
            token = strtok_r(NULL, "\t",&save_ptr);
            
            if (token == NULL) {
                xtermina("ERRORE",QUI);    
                break;
            }

            int coprotagonista = atoi(token);
            int numcop = buff -> attori[index] -> numcop;
            
            buff ->attori[index] -> cop [numcop] = coprotagonista;
            buff -> attori[index] -> numcop++;
            
        }
        free(line);
    }


    return NULL;
}


//funzioni per rendere più efficiente la ricerca del cammino
int shuffle(int n) {
  return ((((n & 0x3F) << 26) | ((n >> 6) & 0x3FFFFFF)) ^ 0x55555555);
}
//inutilizzata 
int unshuffle(int n) {
  return ((((n >> 26) & 0x3F) | ((n & 0x3FFFFFF) << 6)) ^ 0x55555555);
}


void* bfs (void* args){
    //ricevo i dati necessari per la ricerca del cammino
    //i due codici degli attori a e b
    //e la struttura dati degli attori
    data_bfs* dati = (data_bfs*) args;
    if (dati == NULL) xtermina ("errori dati ricevuti da thread bfs []",QUI);

    int a = dati->a;
    int b = dati->b;
    attore** attori = dati->attori;
    int numAttori = dati->numAttori;

    //controllo che i due codici siano validi
    //non effettuo il controllo che siano <0 accettando così anche i codici negativi
    //per non dare per scontato che i codici siano positivi
    int indexA = cerca_per_codice(attori, numAttori, a); //restituisce l'indice dell'attore con codice a, -1 altrimenti
    int indexB = cerca_per_codice(attori, numAttori, b); //restituisce l'indice dell'attore con codice b, -1 altrimenti

    //controllo che i due codici esistano
    if (indexA == -1) {
        char * nomefile;
        int r_as = asprintf(&nomefile, "%d.%d",a,b);
        if (r_as == -1) xtermina("errore asprintf\n",QUI);

        FILE * foutput = xfopen(nomefile, "w", QUI);

        fprintf(foutput, "codice %d non valido\n",a);
        
        fclose(foutput);
        free(nomefile);
        free(dati);
        pthread_exit(0);
        
    } else if (indexB == -1){
        char * nomefile;
        int r_as = asprintf(&nomefile, "%d.%d",a,b);
        if (r_as == -1) xtermina("errore asprintf\n",QUI);

        FILE * foutput = xfopen(nomefile, "w", QUI);

        fprintf(foutput, "codice %d non valido\n",b);
        
        fclose(foutput);
        free(nomefile);
        free(dati);
        pthread_exit(0);
    }

    //coda FIFO: creazione [1]
    queue_t *root = queue_crea_nodo(a);
    fifo_t *queue = fifo_init(root);

    
    //abr: creazione [2]
    abr_t * abr = abr_init(shuffle(a));
    if (abr == NULL) xtermina("errore malloc abr\n",QUI);
    

    //prendo il tempo di inizio della ricerca BFS
    clock_t start = times(NULL); 

    //finchè la coda FIFO non è vuota
    while (queue_isEmpty(queue)==0){
        //estraggo dalla testa il primo elemento dalla coda FIFO
        int codice = queue_estrai(queue);

        //se il codice che ho trovato è uguale a b
        //allora ho trovato il nodo che cercavo
        if (codice == b) {
            //caso in cui trovo il nodo
            // quindi posso costruire il cammino
            // e interrompere la ricerca

            clock_t end = times(NULL); // fermo il tempo

            double time = (double)(end - start) / sysconf(_SC_CLK_TCK);
            
            //inizializzo un array di stringhe per il cammino
            //per stampare in ordine sorgente -> destinazione il cammino
            int path_length = 3; 
            int lunghezza_cammino = 0;
            char ** path = malloc(sizeof(char*)*path_length);
            if (path == NULL) xtermina("errore malloc",QUI);
            int r_as = asprintf(&path[lunghezza_cammino], "%d\t%s\t%d\n", attori[indexB] ->codice, attori[indexB]->nome, attori[indexB]->anno);
            if (r_as == -1) xtermina("errore asprintf\n",QUI);
            
            attore *padre = abr_cerca_nodo(abr, shuffle(codice));
            
            //ricostruisco il cammino partendo dal nodo trovato
            //e risalendo fino alla sorgente
            //utilizzando l'abr per trovare i nodi padre
            while (padre != NULL){

                lunghezza_cammino ++;

                if (lunghezza_cammino >= path_length){
                    path_length *=2;
                    path = realloc(path,sizeof(char*)*path_length);
                    if (path == NULL) xtermina("realloc fallita di path\n", QUI);
                }

                int r_as = asprintf(&path[lunghezza_cammino], "%d\t%s\t%d\n", padre ->codice, padre->nome, padre->anno);
                if (r_as == -1) xtermina("errore asprintf\n",QUI);

                padre = abr_cerca_nodo(abr, shuffle(padre -> codice));
            }

            char * str; 
            r_as = asprintf(&str, "%d.%d", a, b);
            if (r_as == -1) xtermina("errore asprintf\n",QUI);

            FILE * f = xfopen(str, "w", QUI);
            free(str);

            for (int i = lunghezza_cammino; i >= 0; i--){
                fprintf(f,"%s",path[i]);
                free(path[i]);
            }

            free(path);
            fclose(f);
            
            //stampo a video il risultato
            fprintf(stdout, "%d.%d: lunghezza minima %d. Tempo di elaborazione %.2f secondi\n",a,b,lunghezza_cammino, time);
            

            //distruzione delle strutture dati utilizzate
            //libero albero binario di ricerca
            abr_distruggi(abr);


            //libero spazio della coda FIFO
            while (queue->head != NULL) {
                queue_t *tmp = queue->head;
                queue->head = queue->head->next;
                free(tmp);
            }
            free(queue);

            //libero i dati presi in input
            free(dati);

            //termino il thread
            pthread_exit(0);
        }


        //se il codice che ho trovato non è uguale a b
        int index = cerca_per_codice(attori,numAttori, codice);
        if (index < 0)
        {
            fprintf(stderr, "attore non trovato [%d]\n", codice);
            continue;
        }
        
        //per tutti i coprotagonisti dell'attore trovato
        for (int i = 0 ; i < attori[index] -> numcop; i++){
            //se il nodo non è già stato visitato
            //se il nodo è già stato visitato, non lo inserisco nell'albero binario di ricerca nè nella coda FIFO
            if (abr_cerca_nodo(abr, shuffle(attori[index] -> cop[i])) == NULL){
                //inserisco il nodo nell'albero binario di ricerca
                int codAttore = attori[index] -> cop[i];
                abr_t * n = abr_crea_nodo (shuffle(attori[index]->cop[i]), attori[index]);


                abr_inserisci_nodo(abr, n);

                //inserisco il nodo nella coda FIFO in coda
                queue_inserisci(queue, codAttore);
            }
        }

    }

    //caso in cui il cammino non viene trovato
    clock_t end = times(NULL);
    double time = (double)(end - start) / sysconf(_SC_CLK_TCK);

    char * ab_file;
    int r_as = asprintf(&ab_file, "%d.%d",a,b);
    if (r_as == -1) xtermina("errore asprintf\n",QUI);

    FILE * output_file = xfopen(ab_file,"w",QUI);
    fprintf(output_file, "non esistono cammini da %d a %d\n",a,b);
    fprintf(stdout, "%d.%d: nessun cammino. Tempo di elaborazione %.2f secondi\n",a,b,time);
    fclose(output_file);

    //distruzione
    free(ab_file);
    abr_distruggi(abr);


    while (queue->head != NULL) {
        queue_t *tmp = queue->head;
        queue->head = queue->head->next;
        free(tmp);
    }
    free(queue);
    free(dati);

    fprintf(stderr, "thread per ricerca cammino [%d -> %d] terminato\n",a,b);

    //termino il thread anche in caso il cammino non sia stato trovato
    pthread_exit(0);
}


typedef struct data_signal_handler {
    bool fase_lettura_pipe;// false - > non ancora in lettura, true -> in lettura
    bool termina_lettura_pipe;// true -> se devo uscire dal while della lettura 
    pthread_mutex_t  mutex_termina_lettura_pipe; 
    pthread_mutex_t  mutex_fase_lettura_pipe;
} data_signal_handler_t;

data_signal_handler_t * dati_signal_handler_init() {
    data_signal_handler_t * dati = malloc(sizeof(data_signal_handler_t));
    if (dati == NULL) xtermina("errore malloc dati",QUI);

    dati -> fase_lettura_pipe = false; //setta a false la fase di lettura della pipe
    dati -> termina_lettura_pipe = false; //inizialmente non termina la lettura della pipe

    xpthread_mutex_init(&dati->mutex_fase_lettura_pipe, NULL,QUI);
    xpthread_mutex_init(&dati->mutex_termina_lettura_pipe, NULL,QUI);
    return dati;
}

void dati_signal_handler_destroy(data_signal_handler_t * dati) {
    if (dati == NULL) return;

    xpthread_mutex_destroy(&dati->mutex_fase_lettura_pipe,QUI);
    xpthread_mutex_destroy(&dati->mutex_termina_lettura_pipe,QUI);
    free(dati);
}

void* signal_handler (void * args){

    // Controllo che gli argomenti siano validi
    data_signal_handler_t * dati = (data_signal_handler_t*) args;
    if (dati == NULL) xtermina("errore dati signal handler",QUI);

    //stampa pid del processo
    printf("%d\n", getpid());

    // Configuro la maschera dei segnali per SIGINT e SIGUSR1
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGUSR1); 

    //attesa di ricezione SIGINT e SIGUSR1
    int sig; 
    while (1){

        //attendo di ricevere il segnale
        if (sigwait(&mask, &sig) != 0) {
            xtermina("errore sigwait", QUI);
        }

        //controllo di aver ricevuto solo SIGINT e SIGUSR1
        if (sig == SIGINT){
            fprintf(stderr, "Ricevuto SIGINT\n");
            //accedo alla variabile che mi dice in che fase della pipe siamo
            xpthread_mutex_lock(&dati->mutex_fase_lettura_pipe,QUI);
            if (dati->fase_lettura_pipe == false){
                //ancora il main non ha settato a true la lettura
                fprintf(stdout, "Costruzione del grafo in corso\n");
            } else {
                //il main ha settato a true la lettura della pipe
                //quindi posso terminare la lettura della pipe
                fprintf(stderr, "signal-handler: termino lettura pipe\n");

                xpthread_mutex_unlock(&dati->mutex_fase_lettura_pipe,QUI);

                if (dati != NULL){
                    //setto la variabile che mi dice se devo terminare la lettura della pipe
                    //a true, in modo che il main possa terminare la lettura della pipe
                    xpthread_mutex_lock(&dati->mutex_termina_lettura_pipe,QUI);
                    dati->termina_lettura_pipe = true; 
                    xpthread_mutex_unlock(&dati->mutex_termina_lettura_pipe,QUI);
                }
                //il main è stato avvisato che deve terminare la lettura della pipe
                // e quindi posso terminare
                pthread_exit(0);
            }
            xpthread_mutex_unlock(&dati->mutex_fase_lettura_pipe,QUI);
        } else if (sig == SIGUSR1){
            // Ricevuto SIGUSR1, che indica la terminazione volontaria del thread signal_handler
            //quindi termino il thread per evitare errori di memoria al termine del programma
            fprintf(stderr, "Ricevuto SIGUSR1: terminazione volontaria del thread signal_handler.\n");
            pthread_exit(0);
        }
    }

}


int main(int argc, char const *argv[])
{
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <nomit.txt> <grafo.txt> \n", argv[0]);
        return 1;
    }

    if (argv[1] == NULL || argv[2] == NULL || argv[3] == NULL) {
        xtermina("parametri di input non validi", QUI);
    }

    //prendo i parametri di input
    char * filenomi = strdup(argv[1]);
    char * filegrafo = strdup(argv[2]);
    int numConsumatori = atoi(argv[3]);
    if (numConsumatori <= 0) xtermina("errore numConsumatori <= 0",QUI);

    //creo una maschera per i segnali vuota
    // e aggiungo i segnali che voglio gestire
    // in questo caso SIGINT per terminare il programma
    // e SIGUSR1 per terminare il thread signal_handler
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGUSR1); // Aggiungo anche SIGUSR1 per la terminazione volontaria del thread signal_handler
    pthread_sigmask(SIG_BLOCK, &mask, NULL);

    // Crea il thread gestore dei segnali
    pthread_t sig_thread;
    data_signal_handler_t * dati_sig = dati_signal_handler_init();
    if (dati_sig == NULL) xtermina("errore malloc dati_sig", QUI);
    xpthread_create(&sig_thread, NULL, signal_handler, dati_sig,QUI);
    int sig_detach = pthread_detach(sig_thread);
    if (sig_detach != 0) xtermina("errore phtread detach",QUI);

    // Inizializzo il buffer per il produttore e i consumatori
    // e creo gli attori
    buffer_t * buff = NULL;

    buff = buffer_init(buff, numConsumatori);
    if (buff == NULL) xtermina("errore creazione buffer\n",QUI);

    attore **attori = parseNomi(filenomi, buff);
    if (attori == NULL) xtermina("errore creazione attori\n", QUI);

    buff -> attori = attori;

    // Creo i thread consumatori
    // e li metto in attesa di dati dal produttore
    pthread_t consumer_thread [numConsumatori];

    for(int i = 0; i < numConsumatori; i++){
        xpthread_create(&consumer_thread[i], NULL, consumatore, (void *)buff, QUI);
    }

    // avvio il produttore
    // che legge il file grafo e lo mette nel buffer
    // Assumo che i dati nel file grafo siano già ordinati per id quindi non effettuo ordinamento
    produttore(buff, filegrafo);
    

    //attendo che i consumatori terminino
    for (int i = 0; i < numConsumatori; i++) {
        xpthread_join(consumer_thread[i], NULL,QUI);
    }

    //creazione della pipe
    //creo la pipe con permessi 0660
    //0660 significa che il proprietario e il gruppo hanno permessi di lettura e scrittura
    //e gli altri non hanno permessi
    int e = mkfifo(PIPENAME, 0660);

    if(e == -1 && errno != EEXIST) {
        //se la pipe non esiste e non riesco a crearla
        xtermina("errore creazione della pipe...\n",QUI);
    }

    //apro la pipe in lettura
    int pipefd = open(PIPENAME,O_RDONLY); 

    if (pipefd < 0){
        xtermina("errore apertura pipe\n",QUI);
    }


    fprintf(stderr, "pipe aperta\n");


    //inizio fase di lettura della pipe avviso il signal handler
    xpthread_mutex_lock(&dati_sig->mutex_fase_lettura_pipe,QUI);
    dati_sig -> fase_lettura_pipe  = true;
    xpthread_mutex_unlock(&dati_sig->mutex_fase_lettura_pipe,QUI);

    int a,b;
    
    while(1) {
        
        //controllo se devo terminare la lettura della pipe
        //se il signal handler ha ricevuto SIGINT
        //e ha settato la variabile termina_lettura_pipe a true
        //allora termino la lettura della pipe
        //altrimenti continuo a leggere dalla pipe
        xpthread_mutex_lock(&dati_sig->mutex_termina_lettura_pipe,QUI);

        if (dati_sig->termina_lettura_pipe == true) {

            xpthread_mutex_unlock(&dati_sig->mutex_termina_lettura_pipe,QUI);
    
            break;
        }

        xpthread_mutex_unlock(&dati_sig->mutex_termina_lettura_pipe,QUI);

        
        //leggo i due interi dalla pipe
        //se non riesco a leggere, termino la lettura della pipe
        //se leggo 0, significa che il produttore ha terminato di scrivere nella pipe
        //quindi termino la lettura della pipe
        ssize_t bytes_letti = read(pipefd, &a, sizeof(a));

        if (bytes_letti == 0) {
            break;
        } else if (bytes_letti != sizeof(int)) {
            xtermina("errore lettura del primo intero nella pipe\n", QUI);
        }

        bytes_letti = read(pipefd, &b, sizeof(b));

        if (bytes_letti == 0) {
            break;
        } else if (bytes_letti != sizeof(int)) {
            xtermina("errore lettura del secondo intero nella pipe\n", QUI);
        }

        //il controllo che a e b siano validi viene effettuato all'interno del thread bfs
        //quindi non è necessario fare ulteriori controlli qui
        data_bfs *databfs = malloc(sizeof(data_bfs));
        if (databfs==NULL) xtermina("errore malloc databfs",QUI);

        databfs->a = a;
        databfs->b = b;
        databfs->attori = attori; 
        databfs->numAttori = buff->numAttori;

        //creo il thread per la ricerca del cammino
        //e lo avvio
        //passando i dati necessari per la ricerca del cammino
        //in questo caso i due codici degli attori a e b
        //e la struttura dati degli attori
        //la deallocazione della struttura dati databfs spetta al thread bfs
        //dato che non aspetto la terminazione del thread
        //quindi non posso deallocare la struttura dati qui
        fprintf(stderr, "thread per ricerca cammino [%d -> %d] avviato\n",a,b);

        pthread_t threadBfs; 
        
        xpthread_create (&threadBfs, NULL, &bfs ,databfs, QUI); // la deallocazione di databfs spetta al thread

        //la detach del thread è necessaria per evitare memory leak
        //dato che non aspetto la terminazione del thread
        //e non voglio che il thread rimanga in attesa di essere unito
        int x = pthread_detach(threadBfs);
        if (x!=0) xtermina("errore phtread detach",QUI);
    }

    //termino la fase di lettura della pipe
    close(pipefd);
    unlink(PIPENAME);
    
    //comunico al signal handler che la fase di lettura della pipe è terminata
    kill(getpid(), SIGUSR1);
    // attendo 20 secondi per permettere ai thread di terminare
    // e di scrivere i file di output
    // in questo modo evito che il main termini prima dei thread
    sleep(20);

    //libero le strutture dati
    for (int i = 0; i < buff -> numAttori; i++){
        if (attori[i]) {
            if (attori[i]->cop) free(attori[i]->cop);
            if (attori[i]->nome) free(attori[i]->nome);
            free(attori[i]);
        }
    }

    
    free(attori);
    
    buffer_destroy(buff);
    free(filegrafo);
    free(filenomi);
    if (dati_sig != NULL)dati_signal_handler_destroy(dati_sig);

    fprintf(stderr, "fase di chiusura: completata\n");
}
