**Progetto Cammini Minimi tra Attori**

Data: 12-05-2025

**Descrizione Generale**
Il progetto implementa un sistema per la ricerca di cammini minimi tra attori cinematografici utilizzando l'algoritmo BFS (Breadth-First Search). 
Il sistema si compone di due parti principali: 
Modulo Java: parsing e preprocessing dei dataset IMDb per la creazione del grafo degli attori. Modulo C: sistema multithread per la ricerca efficiente di cammini minimi tra coppie di attori.

Il progetto utilizza uno schema produttore-consumatore multithread per l'elaborazione parallela del grafo e un sistema BFS multithread per gestire simultaneamente molteplici ricerche di cammini.

Architettura del Sistema

1. **Preprocessing dei Dati (Java - CreaGrafo.java)**
Come avviene il parsing delle righe del file di testo name.basics.tsv nel programma Java

La funzione parseNameBasic() in CreaGrafo.java si occupa di leggere e processare il dataset IMDb contenente le informazioni sugli attori. Il processo si svolge così:
- Lettura riga per riga: il file `name.basics.tsv` viene letto sequenzialmente, saltando la prima riga di header.
- Separazione campi: ogni riga viene suddivisa nei campi tramite il carattere di tabulazione (`\t`).
- Filtro professione: solo le righe in cui il campo `primaryProfession` contiene "actor" o "actress" vengono considerate, grazie alla funzione `jobCheck()`.
- Validazione dati: i record con anno di nascita mancante (`\N`) vengono scartati.
- Normalizzazione ID: il prefisso "nm" degli identificativi IMDb viene rimosso e l'ID viene convertito in un intero.
- Creazione oggetti Attore: per ogni riga valida viene creato un oggetto `Attore` (definito in `Attore.java`) con codice numerico, nome e anno di nascita, inserito in una `HashMap<Integer, Attore>` dove la chiave è il codice numerico.

2. **Ricerca del Cammino Minimo (C - cammini.c)**
L'implementazione della coda FIFO nell'algoritmo BFS e le informazioni memorizzate in ogni elemento della coda

L'algoritmo BFS implementato in C (cammini.c) si avvale di una coda FIFO (First-In, First-Out) per gestire l'ordine in cui i nodi del grafo vengono esplorati. La coda è gestita nel file fifo_queue.c e le sue strutture chiave sono:
C

typedef struct queue {
    int codice;         // Codice dell'attore
    struct queue *next; // Puntatore al prossimo elemento nella coda
} queue_t;

typedef struct {
    queue_t *head; // Puntatore alla testa della coda
    queue_t *tail; // Puntatore alla coda della coda
} fifo_t;

Spiegazione dell'implementazione e dei dati in coda:
Certo! Ecco il testo senza formattazione Markdown:

fifo_t: Questa struttura rappresenta la coda, tenendo traccia dell'elemento in testa (head, il prossimo da estrarre) e in coda (tail, l'ultimo inserito).  
queue_t: Questa struttura definisce un singolo elemento (nodo) all'interno della coda.  
Contenuto di ogni elemento: Ogni elemento della coda (queue_t) contiene unicamente il codice identificativo intero dell'attore (int codice). Questo codice è sufficiente per identificare un nodo nel grafo e recuperare tutte le informazioni sull'attore (nome, anno di nascita, coprotagonisti) dall'array globale attori usando l'indice corrispondente al codice.

3. **Come vengono ricostruiti i nodi intermedi del cammino minimo**

La ricostruzione del percorso minimo tra attori nell'algoritmo BFS in cammini.c è resa possibile grazie all'uso di un Albero Binario di Ricerca (ABR), la cui struttura è definita come abr_t:
C

typedef struct abr {
    int codAttore;         // codice dell'attore
    attore * padre;        // puntatore alla struttura dati del padre nel percorso BFS
    struct abr* attoreSx;
    struct abr* attoreDx;
} abr_t;

Processo di ricostruzione:
Durante l'esecuzione dell'algoritmo BFS, ogni volta che un nodo (un attore) viene visitato per la prima volta, un riferimento al suo predecessore (il nodo da cui è stato raggiunto) viene salvato. Questo "puntatore al padre" è memorizzato all'interno del nodo dell'ABR (abr_t).

 Una volta che l'algoritmo BFS trova il nodo di destinazione, il percorso viene ripercorso all'indietro.
Partendo dal nodo di destinazione, il sistema risale l'ABR seguendo il puntatore padre di ciascun nodo fino a raggiungere il nodo sorgente.
I codici degli attori incontrati durante questa risalita vengono raccolti in una lista temporanea.
Infine, questa lista viene invertita per presentare il cammino completo dal nodo sorgente al nodo di destinazione nel corretto ordine.

4. **comunicazione tra main e signal handler**

La comunicazione tra il thread che gestisce i segnali e il programma principale per segnalare un'interruzione dell'elaborazione avviene tramite un meccanismo basato sui segnali (SIGINT, SIGUSR1) del sistema e l'uso di una struct apposita per la comunicazione della fase di lettura e per la comunicazione della terminazione anticipata dalla lettura della pipe

struct data_signal_handler {
        bool fase_lettura_pipe;// false - > non ancora in lettura, true -> in lettura
        bool termina_lettura_pipe;// true -> se devo uscire dal while della lettura 
        pthread_mutex_t  mutex_termina_lettura_pipe; 
        pthread_mutex_t  mutex_fase_lettura_pipe;
    } data_signal_handler_t;

Spiegazione della comunicazione:
Il programma principale ad ogni iterazione del while per la lettura della pipe controlla una variabile booleana 'termina_lettura_pipe' e se true esegue la break che dopo aver eseguito la chiusura delle pipe e la deallocazione delle risorse in memoria termina il programma. La variabile 'termina_lettura_pipe' viene inizialmente settata a false e viene poi settata a true dal signal_handler quando riceve il segnale SIGINT e il programma si trova nella fase di lettura. Funzionamento speculare per permettere al thread signal_handler di controllare se il programma si trova in modalità lettura. Entrambi i valori booleani sono protenti da mutua esclusione per evitare la race condition. Per assicurarmi che il thread termini correttamente anche quando non viene ricevuto nessun segnale SIGINT ho usato un altro segnale SIGUSR1 che viene inviato dal main una volta terminata la lettura in questo modo il segnale viene ricevuto dal signal handler che termina correttamente la sua esecuzione.
    

**autore** Leonardo Signore