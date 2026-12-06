CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=gnu11

# Mòduls auxiliars
COMMON_OBJS = register.o measures.o utils.o
SECUENCIAL_OBJS = secuencial.o $(COMMON_OBJS)
PARALELO_OBJS = paralelo.o $(COMMON_OBJS)
PRODCONS_OBJS = prodcons.o monitor.o block.o $(COMMON_OBJS)

.PHONY: all debug clean run

# Objectiu principal (all): compila amb -Wall -Wextra -O2 -std=gnu11
all: secuencial paralelo prodcons

secuencial: $(SECUENCIAL_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ -lm

paralelo: $(PARALELO_OBJS)
	$(CC) $(CFLAGS) -pthread -o $@ $^ -lm

prodcons: $(PRODCONS_OBJS)
	$(CC) $(CFLAGS) -pthread -o $@ $^ -lm

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Dependències de capçaleres
secuencial.o: secuencial.c register.h measures.h utils.h
paralelo.o: paralelo.c register.h measures.h utils.h
prodcons.o: prodcons.c monitor.h block.h register.h measures.h utils.h
monitor.o: monitor.c monitor.h block.h utils.h
block.o: block.c block.h utils.h
register.o: register.c register.h utils.h
measures.o: measures.c measures.h register.h utils.h
utils.o: utils.c utils.h

# Objectiu debug: neteja i recompila amb les mateixes opcions + -g (Valgrind/GDB).
# Es fa en dos passos seqüencials perquè "make -j" no executi clean i all alhora.
debug:
	$(MAKE) clean
	$(MAKE) all CFLAGS="$(CFLAGS) -g"

# Execució ràpida de prova del seqüencial amb el joc de dades reduït
run: secuencial
	./secuencial catalogo.csv XVPCA_small.csv

# Neteja de binaris i fitxers objecte
clean:
	rm -f *.o secuencial paralelo prodcons
