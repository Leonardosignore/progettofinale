# Definizione del compilatore e dei flag di compilazione
CC=gcc
CFLAGS=-std=c11 -Wall -g -O3 -pthread
LDLIBS=-lm -pthread -lrt

# Sorgenti C e oggetti C
C_SOURCES = cammini.c xerrori.c fifo_queue.c
C_OBJECTS = $(C_SOURCES:.c=.o)

# Regole Java 
SOURCES = CreaGrafo.java Attore.java
MAIN_CLASS = CreaGrafo
JAVAC = javac
JAVA = java
CLASSES = $(SOURCES:.java=.class)
NAMEBASICS = name.basics.tsv
TITLEPRINCIPALS = title.principals.tsv

# Output finale
EXEC = cammini.out

# File input
FILENOMI = nomi.txt
FILEGRAFO = grafo.txt

# Target principali
.PHONY: all clean run

all: $(CLASSES) $(EXEC)

# Regola per cammini.out: linka i .o
$(EXEC): $(C_OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

# Regola implicita per .o da .c
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.class: %.java
	$(JAVAC) $<

run-java: all
	$(JAVA) -Xmx8g $(MAIN_CLASS) $(NAMEBASICS) $(TITLEPRINCIPALS)

run-cammini: $(EXEC) $(FILENOMI) $(FILEGRAFO)
	./$(EXEC) $(FILENOMI) $(FILEGRAFO) 10

clean:
	rm -f *.class *.txt *.out *.o valgrind.log