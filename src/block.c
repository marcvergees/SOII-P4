#include "block.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>

int init_block(block *b, int N) {
  b->nelems = 0;
  b->lines = malloc((size_t)N * sizeof(char *));
  if (!b->lines) {
    perror("Error reservant memòria per al bloc");
    return -1;
  }
  for (int i = 0; i < N; i++) {
    b->lines[i] = malloc(MAX_LINE * sizeof(char));
    if (!b->lines[i]) {
      perror("Error reservant memòria per a una línia");
      free_block(b, i);
      return -1;
    }
  }
  return 0;
}

void free_block(block *b, int N) {
  if (!b)
    return;
  if (b->lines) {
    for (int j = 0; j < N; j++) {
      free(b->lines[j]);
    }
    free(b->lines);
    b->lines = NULL;
  }
}

int read_block(FILE *dataset, block *b, int N) {
  b->nelems = 0;
  while (b->nelems < N &&
         fgets(b->lines[b->nelems], MAX_LINE, dataset) != NULL) {
    if (line_too_long(dataset, b->lines[b->nelems], MAX_LINE)) {
      fprintf(stderr, "Error: línia massa llarga (supera 511 bytes)\n");
      b->nelems = 0;
      return 0;
    }
    b->nelems++;
  }
  return b->nelems;
}
