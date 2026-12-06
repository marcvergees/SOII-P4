#ifndef MONITOR_H
#define MONITOR_H

#include "block.h"
#include <pthread.h>

typedef struct {
  block *buffer;
  int w, r, n_elements;
  int closed;
  pthread_mutex_t mutex;
  pthread_cond_t dades_disponibles;
  pthread_cond_t espai_disponible;
  int B, N;
} Monitor;

/**
 * Inicialitza el monitor amb un búfer circular de B blocs de N línies.
 */
void initialize_monitor(Monitor *m, int B, int N);

/**
 * Allibera tots els recursos del monitor (búfer, mutex i variables de condició).
 */
void destroy_monitor(Monitor *m);

/**
 * Insereix un bloc al monitor intercanviant punters amb el bloc lliure del búfer.
 */
void insert_monitor(Monitor *m, block *b);

/**
 * Extreu un bloc del monitor intercanviant punters amb el bloc del consumidor.
 * Retorna 1 si s'ha extret un bloc, o 0 si el monitor està tancat i buit.
 */
int extract_monitor(Monitor *m, block *b);

/**
 * Tanca el monitor i desperta tots els consumidors que puguin estar esperant.
 */
void close_monitor(Monitor *m);

#endif // MONITOR_H
