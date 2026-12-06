#include "monitor.h"
#include "utils.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void destroy_monitor(Monitor *m) {
  if (m->buffer) {
    for (int i = 0; i < m->B; i++) {
      free_block(&m->buffer[i], m->N);
    }
    free(m->buffer);
  }

  int destroy_mutex = pthread_mutex_destroy(&m->mutex);
  int destroy_cond_disponibles = pthread_cond_destroy(&m->dades_disponibles);
  int destroy_cond_espai = pthread_cond_destroy(&m->espai_disponible);

  if (destroy_mutex != 0 || destroy_cond_disponibles != 0 ||
      destroy_cond_espai != 0) {
    perror("Error destruint el monitor");
    exit(EXIT_FAILURE);
  }
}

void initialize_monitor(Monitor *m, int B, int N) {
  m->B = B;
  m->N = N;
  m->w = 0;
  m->r = 0;
  m->n_elements = 0;
  m->closed = 0;

  m->buffer = calloc((size_t)m->B, sizeof(block));
  if (!m->buffer) {
    perror("Error reservant memòria per al búfer");
    exit(EXIT_FAILURE);
  }

  int mutex_init = pthread_mutex_init(&m->mutex, NULL);
  int cond_disponibles_init = pthread_cond_init(&m->dades_disponibles, NULL);
  int cond_espai_init = pthread_cond_init(&m->espai_disponible, NULL);

  if (mutex_init != 0 || cond_disponibles_init != 0 || cond_espai_init != 0) {
    perror("Error inicialitzant el monitor");
    free(m->buffer);
    exit(EXIT_FAILURE);
  }
  for (int i = 0; i < m->B; i++) {
    if (init_block(&m->buffer[i], m->N) != 0) {
      destroy_monitor(m);
      exit(EXIT_FAILURE);
    }
  }
}

void insert_monitor(Monitor *m, block *b) {
  pthread_mutex_lock(&m->mutex);
  while (m->n_elements == m->B) {
    pthread_cond_wait(&m->espai_disponible, &m->mutex);
  }
  block tmp = m->buffer[m->w];
  m->buffer[m->w] = *b;
  *b = tmp;
  m->w = (m->w + 1) % m->B;
  m->n_elements++;
  pthread_cond_signal(&m->dades_disponibles);
  pthread_mutex_unlock(&m->mutex);
}

int extract_monitor(Monitor *m, block *b) {
  pthread_mutex_lock(&m->mutex);
  while (m->n_elements == 0 && !m->closed) {
    pthread_cond_wait(&m->dades_disponibles, &m->mutex);
  }
  if (m->n_elements == 0 && m->closed) {
    pthread_mutex_unlock(&m->mutex);
    return 0;
  }
  block tmp = m->buffer[m->r];
  m->buffer[m->r] = *b;
  *b = tmp;
  m->r = (m->r + 1) % m->B;
  m->n_elements--;
  pthread_cond_signal(&m->espai_disponible);
  pthread_mutex_unlock(&m->mutex);
  return 1;
}

void close_monitor(Monitor *m) {
  pthread_mutex_lock(&m->mutex);
  m->closed = 1;
  pthread_cond_broadcast(&m->dades_disponibles);
  pthread_mutex_unlock(&m->mutex);
}
