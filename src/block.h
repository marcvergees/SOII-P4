#ifndef BLOCK_H
#define BLOCK_H

#include <stdio.h>

typedef struct {
  int nelems;
  char **lines;
} block;

/**
 * Inicialitza un bloc reservant memòria per a N línies de mida MAX_LINE.
 * Retorna 0 si tot va bé, o -1 en cas d'error de memòria.
 */
int init_block(block *b, int N);

/**
 * Allibera les línies i el vector de punters d'un bloc de mida màxima N.
 */
void free_block(block *b, int N);

/**
 * Llegeix fins a N línies del fitxer dataset cap al bloc b.
 * Retorna el nombre de línies llegides (0 si és final de fitxer o error).
 */
int read_block(FILE *dataset, block *b, int N);

#endif // BLOCK_H
