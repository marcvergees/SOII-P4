#include "measures.h"
#include "utils.h"
#include <errno.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int num_linea = 1;
pthread_mutex_t read_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t process_mutex = PTHREAD_MUTEX_INITIALIZER;

/**
 * Converteix un camp horari a double. Retorna 0 si el camp és un número
 * finit complet, o -1 si la conversió no consumeix tot el camp o no és finit.
 */
static int parse_value(const char *field, double *out) {
  if (!is_plain_number(field))
    return -1; // Format numèric estricte (sense espais, '+' ni hexadecimal)
  char *endptr;
  errno = 0;
  double val = strtod(field, &endptr); // Conversió estricta a double finit
  if (endptr == field || *endptr != '\0' || !isfinite(val) || errno == ERANGE)
    return -1;
  *out = val;
  return 0;
}

Measure read_measure(char *line, int total_registres, int num_linea) {
  struct Measure measure;
  measure.id = -1;
  measure.date = NULL;
  for (int i = 0; i < 24; i++) {
    measure.present[i] = 0; // Inicialitza hores com a absents
  }

  line[strcspn(line, "\r\n")] = '\0'; // Trunca caràcters de salt de línia

  int count = 0;
  char *start = line;
  char *comma;

  while ((comma = strchr(start, ',')) !=
         NULL) {   // Separa camps delimitats per coma
    *comma = '\0'; // Marca final del camp actual
    if (count < LIMIT_LINE_DATASET) {
      if (count == 0) { // Camp 0: ID
        char *endptr;
        long id_val = strtol(start, &endptr, 10); // Conversió estricta a enter
        if (!is_plain_number(start) || endptr == start || *endptr != '\0') {
          fprintf(stderr, "Error a la línia %d: ID no enter '%s'\n", num_linea,
                  start);
          measure.id = -1;
          return measure;
        }
        if (id_val < 0 ||
            id_val >=
                total_registres) { // Valida rang de l'ID respecte al catàleg
          fprintf(stderr,
                  "Error a la línia %d: ID %ld fora de rang del catàleg\n",
                  num_linea, id_val);
          measure.id = -1;
          return measure;
        }
        measure.id = (int)id_val;
      } else if (count == 1) { // Camp 1: Data (AAAA-MM-DD)
        measure.date = start;
      } else { // Camps 2 a 24: Hores H01 a H23
        int idx = count - 2;
        if (start[0] != '\0') {
          if (parse_value(start, &measure.values[idx]) != 0) {
            fprintf(stderr, "Error a la línia %d: valor no vàlid '%s'\n",
                    num_linea, start);
            measure.id = -1;
            return measure;
          }
          measure.present[idx] = 1; // Marca la mesura horària com a present
        } // Camp buit: es queda a 0 (mesura absent)
      }
    }
    count++;
    start = comma + 1; // Avança al següent token
  }

  if (count < LIMIT_LINE_DATASET && count >= 2) { // Processa l'últim camp (H24)
    int idx = count - 2;
    if (start[0] != '\0') {
      if (parse_value(start, &measure.values[idx]) != 0) {
        fprintf(stderr, "Error a la línia %d: valor no vàlid '%s'\n", num_linea,
                start);
        measure.id = -1;
        return measure;
      }
      measure.present[idx] = 1;
    }
  }
  count++;

  if (count !=
      LIMIT_LINE_DATASET) { // Valida que la fila tingui exactament 26 camps
    fprintf(stderr, "Error a la línia %d: s'esperaven %d camps, trobats %d\n",
            num_linea, LIMIT_LINE_DATASET, count);
    measure.id = -1;
    return measure;
  }

  if (!is_valid_date(measure.date)) { // Valida calendari i format AAAA-MM-DD
    fprintf(stderr,
            "Error a la línia %d: format de data incorrecte '%s' (s'esperava "
            "AAAA-MM-DD)\n",
            num_linea, measure.date);
    measure.id = -1;
    return measure;
  }

  return measure;
}

void process_measure(Measure measure, Register *registres) {
  Register *reg = &registres[measure.id]; // Accés directe: el catàleg
                                          // garanteix registres[id].id == id

  for (int i = 0; i < 24; i++) {
    if (measure.present[i]) {
      double val = measure.values[i];
      int hora = i + 1; // Hora de 1 a 24

      // La data ja s'ha validat (10 caràcters), així que cap a DATE_LEN amb
      // el '\0'
      if (reg->presents == 0) { // Inicialitza amb la primera mesura vàlida
        reg->min = val;
        memcpy(reg->fecha_min, measure.date, DATE_LEN);
        reg->hora_min = hora;

        reg->max = val;
        memcpy(reg->fecha_max, measure.date, DATE_LEN);
        reg->hora_max = hora;
      } else {
        int cmp_min = strcmp(measure.date,
                             reg->fecha_min); // Desempat temporal de dates
        if (val < reg->min ||
            (val == reg->min &&
             (cmp_min < 0 ||
              (cmp_min == 0 && hora < reg->hora_min)))) { // Menor valor, data
                                                          // antiga o hora menor
          reg->min = val;
          memcpy(reg->fecha_min, measure.date, DATE_LEN);
          reg->hora_min = hora;
        }

        int cmp_max = strcmp(measure.date,
                             reg->fecha_max); // Desempat temporal de dates
        if (val > reg->max ||
            (val == reg->max &&
             (cmp_max < 0 ||
              (cmp_max == 0 && hora < reg->hora_max)))) { // Major valor, data
                                                          // antiga o hora menor
          reg->max = val;
          memcpy(reg->fecha_max, measure.date, DATE_LEN);
          reg->hora_max = hora;
        }
      }
      reg->presents++;
    } else {
      reg->ausents++;
    }
  }
}

int read_header(FILE *dataset) {
  char line[MAX_LINE];

  if (fgets(line, sizeof(line), dataset) ==
      NULL) { // Descarta capçalera o detecta fitxer buit
    fprintf(stderr, "Error a la línia 1: fitxer de mesures buit\n");
    return -1;
  }
  if (line_too_long(dataset, line,
                    sizeof(line))) { // Valida límit de 511 bytes a la capçalera
    fprintf(stderr,
            "Error a la línia 1: línia massa llarga (supera 511 bytes)\n");
    return -1;
  }
  return 0;
}

int read_measures(FILE *dataset, Register *registres, int total_registres) {
  char line[MAX_LINE];

  if (read_header(dataset) != 0)
    return -1;

  while (fgets(line, sizeof(line), dataset) != NULL) {
    num_linea++;

    if (line_too_long(dataset, line, sizeof(line))) {
      fprintf(stderr,
              "Error a la línia %d: línia massa llarga (supera 511 bytes)\n",
              num_linea);
      return -1;
    }

    Measure measure = read_measure(line, total_registres, num_linea);
    if (measure.id == -1)
      return -1;

    process_measure(measure, registres);
  }
  return 0;
}

static void free_line_block(char **lines, int count, int *line_nums) {
  if (lines) {
    for (int i = 0; i < count; i++) {
      free(lines[i]);
    }
    free(lines);
  }
  free(line_nums);
}

void *read_measures_parallel(void *arg) {
  ThreadArgs *args = (ThreadArgs *)arg;
  FILE *dataset = args->dataset;
  Register *registres = args->registres;
  int total_registres = args->total_registres;
  int N = args->N;

  char **lines = malloc((size_t)N * sizeof(char *));
  int *line_nums = malloc((size_t)N * sizeof(int));
  if (!lines || !line_nums) {
    perror("Error reservant memòria per al bloc de línies");
    free_line_block(lines, 0, line_nums);
    return NULL;
  }
  for (int i = 0; i < N; i++) {
    lines[i] = malloc(MAX_LINE * sizeof(char));
    if (!lines[i]) {
      perror("Error reservant memòria per a una línia");
      free_line_block(lines, i, line_nums);
      return NULL;
    }
  }

  while (1) {
    int read_lines = 0;
    int read_error = 0;

    pthread_mutex_lock(&read_mutex); // lock
    while (read_lines < N &&
           fgets(lines[read_lines], MAX_LINE, dataset) != NULL) {
      num_linea++;
      if (line_too_long(dataset, lines[read_lines], MAX_LINE)) {
        fprintf(stderr,
                "Error a la línia %d: línia massa llarga (supera 511 bytes)\n",
                num_linea);
        read_error = 1;
        break;
      }
      line_nums[read_lines] = num_linea;
      read_lines++;
    }
    pthread_mutex_unlock(&read_mutex); // unlock

    if (read_error || read_lines == 0)
      break;

    for (int i = 0; i < read_lines; i++) {
      Measure measure =
          read_measure(lines[i], total_registres, line_nums[i]);
      if (measure.id == -1) {
        free_line_block(lines, N, line_nums);
        return NULL;
      }

      pthread_mutex_lock(&process_mutex); // lock
      process_measure(measure, registres);
      pthread_mutex_unlock(&process_mutex); // unlock
    }
  }

  free_line_block(lines, N, line_nums);
  return NULL;
}
