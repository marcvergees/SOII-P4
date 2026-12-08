#include "reader.h"
#include <stdio.h>

int reader_init(Reader *r, FILE *f) {
  r->f = f;
  if (pthread_mutex_init(&r->mutex, NULL) != 0) { // Crea el mutex de lectura
    fprintf(stderr, "Error inicialitzant el mutex de lectura\n");
    return -1;
  }
  return 0;
}

int reader_get_block(Reader *r, Block *b) {
  pthread_mutex_lock(&r->mutex);   // Entra a la secció crítica de lectura
  int n = read_block(r->f, b);     // Llegeix fins a N línies consecutives
  pthread_mutex_unlock(&r->mutex); // Surt de la secció crítica
  return n;
}

void reader_destroy(Reader *r) {
  pthread_mutex_destroy(&r->mutex);
}
