CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=gnu11

# Mòduls comuns a les tres versions i mòduls de les versions concurrents
COMMON = register.o measures.o utils.o
CONC = block.o results.o

.PHONY: all debug clean

# Objectiu principal (all): compila les tres versions amb -Wall -Wextra -O2 -std=gnu11,
# afegint -pthread a les versions amb fils (paralelo i prodcons)
all: secuencial paralelo prodcons

secuencial: secuencial.o $(COMMON)
	$(CC) $(CFLAGS) -o $@ $^ -lm

paralelo: paralelo.o reader.o $(COMMON) $(CONC)
	$(CC) $(CFLAGS) -pthread -o $@ $^ -lm

prodcons: prodcons.o monitor.o $(COMMON) $(CONC)
	$(CC) $(CFLAGS) -pthread -o $@ $^ -lm

# Fitxers objecte de les versions no concurrents
secuencial.o: secuencial.c register.h measures.h utils.h
	$(CC) $(CFLAGS) -c $< -o $@

register.o: register.c register.h utils.h
	$(CC) $(CFLAGS) -c $< -o $@

measures.o: measures.c measures.h register.h utils.h
	$(CC) $(CFLAGS) -c $< -o $@

utils.o: utils.c utils.h
	$(CC) $(CFLAGS) -c $< -o $@

# Fitxers objecte de les versions concurrents (-pthread)
paralelo.o: paralelo.c register.h measures.h utils.h block.h results.h reader.h
	$(CC) $(CFLAGS) -pthread -c $< -o $@

reader.o: reader.c reader.h block.h utils.h
	$(CC) $(CFLAGS) -pthread -c $< -o $@

prodcons.o: prodcons.c register.h measures.h utils.h block.h results.h monitor.h
	$(CC) $(CFLAGS) -pthread -c $< -o $@

block.o: block.c block.h utils.h
	$(CC) $(CFLAGS) -pthread -c $< -o $@

results.o: results.c results.h block.h measures.h register.h utils.h
	$(CC) $(CFLAGS) -pthread -c $< -o $@

monitor.o: monitor.c monitor.h block.h utils.h
	$(CC) $(CFLAGS) -pthread -c $< -o $@

# Objectiu debug: neteja i recompila les tres versions amb les mateixes opcions + -g
# (Valgrind, Callgrind o GDB). Es fa en dos passos seqüencials perquè "make -j"
# no executi clean i all alhora.
debug:
	$(MAKE) clean
	$(MAKE) all CFLAGS="$(CFLAGS) -g"

# Objectiu clean: elimina els binaris i els fitxers objecte
clean:
	rm -f *.o secuencial paralelo prodcons
