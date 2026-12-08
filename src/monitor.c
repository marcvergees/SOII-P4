#include "monitor.h"
#include <stdio.h>
#include <stdlib.h>

int monitor_init(Monitor *m, int B, int N) {
  m->capacity = B;
  m->in = 0;
  m->out = 0;
  m->count = 0;  // El búfer comença sense blocs plens
  m->closed = 0;

  // Vector de B punters; calloc els deixa a NULL per poder alliberar-los si falla una reserva
  m->buf = calloc(B, sizeof(Block *));
  if (m->buf == NULL) {
    perror("Error assignant memòria per al búfer del monitor");
    return -1;
  }

  // Cada posició del búfer comença amb un bloc buit de N línies
  for (int i = 0; i < B; i++) {
    m->buf[i] = block_alloc(N);
    if (m->buf[i] == NULL) { // block_alloc ja ha informat de l'error
      for (int j = 0; j < i; j++) {
        block_free(m->buf[j]);
      }
      free(m->buf);
      return -1;
    }
  }

  if (pthread_mutex_init(&m->mutex, NULL) != 0) {
    fprintf(stderr, "Error inicialitzant el mutex del monitor\n");
    for (int i = 0; i < B; i++) {
      block_free(m->buf[i]);
    }
    free(m->buf);
    return -1;
  }

  if (pthread_cond_init(&m->not_empty, NULL) != 0) {
    fprintf(stderr, "Error inicialitzant la variable de condició not_empty\n");
    pthread_mutex_destroy(&m->mutex);
    for (int i = 0; i < B; i++) {
      block_free(m->buf[i]);
    }
    free(m->buf);
    return -1;
  }

  if (pthread_cond_init(&m->not_full, NULL) != 0) {
    fprintf(stderr, "Error inicialitzant la variable de condició not_full\n");
    pthread_cond_destroy(&m->not_empty);
    pthread_mutex_destroy(&m->mutex);
    for (int i = 0; i < B; i++) {
      block_free(m->buf[i]);
    }
    free(m->buf);
    return -1;
  }

  return 0;
}

void monitor_put(Monitor *m, Block **block) {
  pthread_mutex_lock(&m->mutex);

  // while i no if: en despertar, la condició s'ha de tornar a comprovar
  while (m->count == m->capacity) {
    pthread_cond_wait(&m->not_full, &m->mutex); // Allibera el mutex mentre espera
  }

  // Intercanvi de punters: el productor deixa el bloc ple i s'endu el buit
  Block *empty = m->buf[m->in];
  m->buf[m->in] = *block;
  *block = empty;

  m->in = (m->in + 1) % m->capacity; // Avança circularment
  m->count++;

  // Hi ha un bloc ple nou: n'hi ha prou de despertar un consumidor
  pthread_cond_signal(&m->not_empty);
  pthread_mutex_unlock(&m->mutex);
}

int monitor_get(Monitor *m, Block **block) {
  pthread_mutex_lock(&m->mutex);

  // Espera mentre no hi hagi blocs plens i el productor encara pugui inserir-ne
  while (m->count == 0 && !m->closed) {
    pthread_cond_wait(&m->not_empty, &m->mutex); // Allibera el mutex mentre espera
  }

  if (m->count == 0) { // Tancat i buit: no queda feina per a aquest consumidor
    pthread_mutex_unlock(&m->mutex);
    return 0;
  }

  // Intercanvi de punters: el consumidor deixa el bloc processat i s'endu el ple
  Block *full = m->buf[m->out];
  m->buf[m->out] = *block;
  *block = full;

  m->out = (m->out + 1) % m->capacity; // Avança circularment
  m->count--;

  // Hi ha una posició lliure nova: només hi pot esperar el productor
  pthread_cond_signal(&m->not_full);
  pthread_mutex_unlock(&m->mutex);
  return 1;
}

void monitor_close(Monitor *m) {
  pthread_mutex_lock(&m->mutex);
  m->closed = 1;
  // broadcast: s'han de despertar TOTS els consumidors que esperen, perquè
  // cadascun torni a comprovar la condició i acabi si el búfer és buit
  pthread_cond_broadcast(&m->not_empty);
  pthread_mutex_unlock(&m->mutex);
}

void monitor_destroy(Monitor *m) {
  // En acabar, el búfer conté exactament B blocs (plens o buits): els allibera tots
  for (int i = 0; i < m->capacity; i++) {
    block_free(m->buf[i]);
  }
  free(m->buf);
  pthread_cond_destroy(&m->not_full);
  pthread_cond_destroy(&m->not_empty);
  pthread_mutex_destroy(&m->mutex);
}
