#ifndef MEASURES_H
#define MEASURES_H

#include "register.h"
#include <stdio.h>

typedef struct Measure {
  int id;
  char *date;
  double *measures[24]; // H01, H02, ..., H24 (NULL = mesura absent)
} Measure;

typedef struct ThreadArgs {
  FILE *dataset;
  Register *registres;
  int total_registres;
  int N;
} ThreadArgs;

/**
 * Analitza una línia del fitxer de mesures i retorna una estructura Measure.
 * En cas d'error de format o de rang, informa per stderr i retorna id = -1.
 */
Measure read_measure(char *line, int total_registres, FILE *dataset,
                     int num_linea);

/**
 * Actualitza les estadístiques del registre corresponent amb les 24 mesures
 * horàries d'una fila.
 */
void process_measure(Measure measure, Register *registres);

/**
 * Llegeix i valida la capçalera del fitxer de mesures.
 * Retorna 0 si és vàlida, o -1 en cas d'error.
 */
int read_header(FILE *dataset);

/**
 * Processa el fitxer de mesures i actualitza els registres.
 * Retorna 0 si tot va bé, o -1 en cas d'error (ja informat per stderr).
 * No tanca el fitxer ni allibera els registres: ho fa qui els ha creat.
 */
int read_measures(FILE *dataset, Register *registres, int total_registres);

/**
 * Processa fins a N línies del fitxer de mesures de forma concurrent
 * protegint la lectura i l'actualització de registres amb mutex.
 * Rep un punter a ThreadArgs i retorna NULL.
 */
void *read_measures_parallel(void *arg);

#endif // MEASURES_H
