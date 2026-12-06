#ifndef RESULTS_H
#define RESULTS_H

#include "block.h"
#include "measures.h"
#include "register.h"
#include <pthread.h>

/**
 * Resultats compartits entre fils: el vector de registres del catàleg i el
 * mutex que el protegeix. Cap fil ha de tocar 'registres' directament:
 * només a través de les funcions d'aquest mòdul.
 */
typedef struct {
  Register *registres;   // Vector de registres (un per ID del catàleg)
  int total;             // Nombre de registres (K)
  pthread_mutex_t mutex; // Protegeix l'actualització dels registres
} Results;

/**
 * Inicialitza els resultats compartits amb el vector de registres i el seu mutex.
 * Retorna 0 si tot va bé, o -1 si no s'ha pogut crear el mutex (ja informat per stderr).
 */
int results_init(Results *r, Register *registres, int total);

/**
 * Actualitza, dins la secció crítica, el registre de l'ID de la fila amb les
 * seves 24 hores. Una fila completa s'aplica amb una sola entrada al mutex.
 */
void results_update(Results *r, const Measure *m);

/**
 * Destrueix el mutex dels resultats. No allibera els registres:
 * ho fa qui els ha creat (free_registers).
 */
void results_destroy(Results *r);

/**
 * Processa totes les línies d'un bloc privat: analitza cada línia fora de
 * qualsevol mutex (parse_line) i després actualitza els resultats
 * compartits (results_update).
 * Retorna 0 si tot va bé, o -1 si alguna línia té un error de format
 * (ja informat per stderr, sense número de línia).
 */
int process_block(Block *block, Results *r);

#endif // RESULTS_H
