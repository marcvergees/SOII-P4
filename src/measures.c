#include "measures.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * Escriu per stderr l'inici d'un missatge d'error: "Error a la línia N: "
 * si num_linea > 0, o només "Error: " si és 0 (versions concurrents, on
 * no es coneix la línia de cada fila d'un bloc).
 */
static void print_error_prefix(int num_linea) {
  if (num_linea > 0) {
    fprintf(stderr, "Error a la línia %d: ", num_linea);
  } else {
    fprintf(stderr, "Error: ");
  }
}

/**
 * Analitza una línia del fitxer de mesures i omple l'estructura Measure
 * (documentació completa a measures.h).
 * Retorna 0 si tot va bé, o -1 en cas d'error (ja informat per stderr).
 */
int parse_line(int num_linea, char *line, Measure *out, int total_registres) {
  if (line_too_long(line, MAX_LINE)) { // Comprova que la línia no superi 511 bytes
    print_error_prefix(num_linea);
    fprintf(stderr, "línia massa llarga (supera 511 bytes)\n");
    return -1;
  }

  line[strcspn(line, "\r\n")] = '\0'; // Trunca caràcters de salt de línia

  int count = 0;
  char *start = line;
  char *comma;

  out->id = -1;
  out->date = NULL;
  for (int i = 0; i < 24; i++) {
    out->present[i] = 0; // Inicialitza totes les hores com a absents
  }

  while ((comma = strchr(start, ',')) != NULL) { // Separa camps delimitats per coma
    *comma = '\0'; // Marca final del camp actual
    if (count < LIMIT_LINE_DATASET) {
      if (count == 0) { // Camp 0: ID
        char *endptr;
        long id_val = strtol(start, &endptr, 10); // Conversió estricta a enter
        if (!is_plain_number(start) || endptr == start || *endptr != '\0') {
          print_error_prefix(num_linea);
          fprintf(stderr, "ID no enter '%s'\n", start);
          return -1;
        }
        if (id_val < 0 || id_val >= total_registres) { // Valida rang de l'ID respecte al catàleg
          print_error_prefix(num_linea);
          fprintf(stderr, "ID %ld fora de rang del catàleg\n", id_val);
          return -1;
        }
        out->id = (int)id_val;
      } else if (count == 1) { // Camp 1: Data (AAAA-MM-DD)
        out->date = start;
      } else { // Camps 2 a 24: Hores H01 a H23
        int idx = count - 2;
        if (start[0] != '\0') {
          if (parse_value(start, &out->values[idx]) != 0) {
            print_error_prefix(num_linea);
            fprintf(stderr, "valor no vàlid '%s'\n", start);
            return -1;
          }
          out->present[idx] = 1; // Mesura present
        } // Camp buit: es queda a 0 (mesura absent)
      }
    }
    count++;
    start = comma + 1; // Avança al següent token
  }

  if (count < LIMIT_LINE_DATASET && count >= 2) { // Processa l'últim camp (H24)
    int idx = count - 2;
    if (start[0] != '\0') {
      if (parse_value(start, &out->values[idx]) != 0) {
        print_error_prefix(num_linea);
        fprintf(stderr, "valor no vàlid '%s'\n", start);
        return -1;
      }
      out->present[idx] = 1; // Mesura present
    } // Camp buit: es queda a 0 (mesura absent)
  }
  count++;

  if (count != LIMIT_LINE_DATASET) { // Valida que la fila tingui exactament 26 camps
    print_error_prefix(num_linea);
    fprintf(stderr, "s'esperaven %d camps, trobats %d\n", LIMIT_LINE_DATASET, count);
    return -1;
  }

  if (!is_valid_date(out->date)) { // Valida format AAAA-MM-DD i que la data existeixi
    print_error_prefix(num_linea);
    fprintf(stderr, "data no vàlida '%s' (format AAAA-MM-DD o dia inexistent)\n", out->date);
    return -1;
  }
  return 0;
}

int skip_header(FILE *dataset) {
  char line[MAX_LINE];

  if (fgets(line, sizeof(line), dataset) == NULL) { // Descarta capçalera o detecta fitxer buit
    fprintf(stderr, "Error a la línia 1: fitxer de mesures buit\n");
    return -1;
  }

  if (line_too_long(line, sizeof(line))) { // Valida límit de 511 bytes a la capçalera
    fprintf(stderr, "Error a la línia 1: línia massa llarga (supera 511 bytes)\n");
    return -1;
  }
  return 0;
}

void update_register(Register *reg, const Measure *m) {
  for (int i = 0; i < 24; i++) {
    if (m->present[i]) {
      double val = m->values[i];
      int hora = i + 1; // Hora de 1 a 24

      // La data ja s'ha validat (10 caràcters), així que cap a DATE_LEN amb el '\0'
      if (reg->presents == 0) { // Inicialitza amb la primera mesura vàlida
        reg->min = val;
        memcpy(reg->fecha_min, m->date, DATE_LEN);
        reg->hora_min = hora;

        reg->max = val;
        memcpy(reg->fecha_max, m->date, DATE_LEN);
        reg->hora_max = hora;
      } else {
        // Menor valor o, en cas d'empat, data més antiga o hora menor.
        // strcmp només es crida si hi ha empat de valor: || i && avaluen d'esquerra a dreta
        // i s'aturen quan ja saben el resultat (avaluació en curtcircuit)
        if (val < reg->min ||
            (val == reg->min &&
             (strcmp(m->date, reg->fecha_min) < 0 ||
              (strcmp(m->date, reg->fecha_min) == 0 && hora < reg->hora_min)))) {
          reg->min = val;
          memcpy(reg->fecha_min, m->date, DATE_LEN);
          reg->hora_min = hora;
        }

        // Major valor o, en cas d'empat, data més antiga o hora menor
        if (val > reg->max ||
            (val == reg->max &&
             (strcmp(m->date, reg->fecha_max) < 0 ||
              (strcmp(m->date, reg->fecha_max) == 0 && hora < reg->hora_max)))) {
          reg->max = val;
          memcpy(reg->fecha_max, m->date, DATE_LEN);
          reg->hora_max = hora;
        }
      }
      reg->presents++;
    } else {
      reg->ausents++;
    }
  }
}

int read_measures(FILE *dataset, Register *registres, int total_registres) {
  if (skip_header(dataset) != 0) {
    return -1;
  }

  char line[MAX_LINE];
  int num_linea = 1; // Comptador de línies (la capçalera és la línia 1)
  while (fgets(line, sizeof(line), dataset) != NULL) {
    num_linea++;

    Measure measure; // parse_line l'inicialitza
    if (parse_line(num_linea, line, &measure, total_registres) != 0) {
      return -1;
    }

    // Accés directe: el catàleg garanteix registres[id].id == id
    update_register(&registres[measure.id], &measure);
  }
  return 0;
}
