#ifndef READER_H
#define READER_H

#include "block.h"
#include <pthread.h>
#include <stdio.h>

/**
 * Lector compartit de paralelo: el fitxer de mesures (ja sense capçalera) i
 * el mutex que en protegeix la lectura. Cap fil ha de tocar 'f' ni 'mutex'
 * directament: només a través de les funcions d'aquest mòdul.
 */
typedef struct {
  FILE *f;               // Fitxer de mesures compartit
  pthread_mutex_t mutex; // Mutex de lectura (diferent del de resultats, que protegeix l'escriptura)
} Reader;

/**
 * Inicialitza el lector amb el fitxer de mesures ja obert i crea el mutex de lectura.
 * Retorna 0 si tot va bé, o -1 si no s'ha pogut crear el mutex (ja informat per stderr).
 */
int reader_init(Reader *r, FILE *f);

/**
 * Llegeix fins a N línies consecutives (la capacitat del bloc) al bloc privat
 * del fil, en exclusió mútua: tot el bloc es llegeix amb una sola entrada a
 * la secció crítica.
 * Retorna les línies llegides (0 = no en queden) o -1 si hi ha error de lectura.
 */
int reader_get_block(Reader *r, Block *b);

/**
 * Destrueix el mutex de lectura. No tanca el fitxer: ho fa qui l'ha obert.
 * S'ha de cridar quan ja no queda cap fil que l'utilitzi (després dels pthread_join).
 */
void reader_destroy(Reader *r);

#endif // READER_H
