#ifndef MEASURES_H
#define MEASURES_H

#include "register.h"
#include <stdio.h>

/**
 * Fila del fitxer de mesures ja analitzada per parse_line: ID, data i les
 * 24 mesures horàries. És privada de qui la crida (variable local).
 */
typedef struct Measure {
  int id;
  char *date;        // Apunta dins la línia analitzada: només és vàlid mentre la línia no es reutilitzi
  double values[24]; // Valor de les hores H01..H24 (només vàlid si present[i] == 1)
  int present[24];   // 1 = mesura present, 0 = absent (camp buit)
} Measure;

/**
 * Analitza una línia del fitxer de mesures i omple 'out'. Comprova que tingui
 * exactament 26 camps, que l'ID sigui un enter del catàleg (0..total_registres-1),
 * que la data sigui vàlida i que cada camp horari sigui buit o un número finit.
 * Modifica 'line' (substitueix les comes per '\0') i out->date hi apunta.
 * No fa servir estat compartit: diversos fils la poden cridar alhora sobre
 * línies diferents. Si num_linea > 0, els errors indiquen la línia; si és 0, l'ometen.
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
 * Versió seqüencial: descarta la capçalera i recorre el fitxer de mesures
 * una sola vegada, analitzant cada línia i actualitzant el registre del seu ID.
 * Retorna 0 si tot va bé, o -1 en cas d'error (ja informat per stderr amb el
 * número de línia, comptant la capçalera com a línia 1).
 * No tanca el fitxer ni allibera els registres: ho fa qui els ha creat.
 */
int read_measures(FILE *dataset, Register *registres, int total_registres);

#endif // MEASURES_H
