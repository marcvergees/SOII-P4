CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=gnu11

# Mòduls auxiliars
OBJS = prodcons.o register.o measures.o utils.o block.o results.o monitor.o

.PHONY: all debug clean run

# Objectiu principal (all): compila amb -Wall -Wextra -O2 -std=gnu11 (+ -pthread)
all: prodcons

prodcons: $(OBJS)
	$(CC) $(CFLAGS) -pthread -o $@ $^ -lm

%.o: %.c
	$(CC) $(CFLAGS) -pthread -c $< -o $@

# Dependències de capçaleres
prodcons.o: prodcons.c register.h measures.h utils.h block.h results.h monitor.h
register.o: register.c register.h utils.h
measures.o: measures.c measures.h register.h utils.h
utils.o: utils.c utils.h
block.o: block.c block.h utils.h
results.o: results.c results.h block.h measures.h register.h utils.h
monitor.o: monitor.c monitor.h block.h utils.h

# Objectiu debug: neteja i recompila amb les mateixes opcions + -g (Valgrind/GDB).
# Es fa en dos passos seqüencials perquè "make -j" no executi clean i all alhora.
debug:
	$(MAKE) clean
	$(MAKE) all CFLAGS="$(CFLAGS) -g"

# Execució ràpida de prova amb el joc de dades reduït (H = 2, N = 10, B = 2)
run: prodcons
	./prodcons ../catalogo.csv ../XVPCA_small.csv 2 10 2

# Neteja de binaris i fitxers objecte
clean:
	rm -f *.o prodcons
