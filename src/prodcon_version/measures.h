#ifndef MEASURES_H
#define MEASURES_H

#include "register.h"
#include <stdio.h>

typedef struct Measure {
  int id;
  char *date;
  double values[24]; // Valor de les hores H01..H24 (només vàlid si present[i] == 1)
  int present[24];   // 1 = mesura present, 0 = absent (camp buit)
} Measure;

/**
 * Analitza una línia del fitxer de mesures i omple 'out'. No fa servir estat
 * compartit: diversos fils la poden cridar alhora sobre línies diferents.
 * Si num_linea > 0, els errors indiquen la línia; si és 0, l'ometen.
 * Retorna 0 si tot va bé, o -1 en cas d'error (ja informat per stderr).
 */
int parse_line(int num_linea, char *line, Measure *out, int total_registres);

/**
 * Llegeix i descarta la capçalera del fitxer de mesures.
 * Retorna 0 si tot va bé, o -1 si el fitxer és buit o la capçalera supera
 * els 511 bytes (ja informat per stderr).
 */
int skip_header(FILE *dataset);

/**
 * Actualitza el registre amb les 24 hores d'una fila ja analitzada: mínim,
 * màxim (amb desempat per data més antiga i hora menor) i comptadors de
 * mesures presents i absents. No és thread-safe: a les versions concurrents
 * s'ha de cridar amb el mutex de resultats adquirit.
 */
void update_register(Register *reg, const Measure *m);

/**
 * Processa el fitxer de mesures i actualitza els registres.
 * Retorna 0 si tot va bé, o -1 en cas d'error (ja informat per stderr).
 * No tanca el fitxer ni allibera els registres: ho fa qui els ha creat.
 */
int read_measures(FILE *dataset, Register *registres, int total_registres);

#endif // MEASURES_H
