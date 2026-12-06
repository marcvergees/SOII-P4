#include "measures.h"
#include "register.h"
#include "utils.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
  FILE *dataset;
  Register *registres;
  int total_registres;
  int N;
  int num_linea;
  pthread_mutex_t read_mutex;
  pthread_mutex_t process_mutex;
} ThreadArgs;

static void free_line_block(char **lines, int count, int *line_nums) {
  if (lines) {
    for (int i = 0; i < count; i++) {
      free(lines[i]);
    }
    free(lines);
  }
  free(line_nums);
}

static void *read_measures_parallel(void *arg) {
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

    pthread_mutex_lock(&args->read_mutex); // lock
    while (read_lines < N &&
           fgets(lines[read_lines], MAX_LINE, dataset) != NULL) {
      args->num_linea++;
      if (line_too_long(dataset, lines[read_lines], MAX_LINE)) {
        fprintf(stderr,
                "Error a la línia %d: línia massa llarga (supera 511 bytes)\n",
                args->num_linea);
        read_error = 1;
        break;
      }
      line_nums[read_lines] = args->num_linea;
      read_lines++;
    }
    pthread_mutex_unlock(&args->read_mutex); // unlock

    if (read_error || read_lines == 0)
      break;

    for (int i = 0; i < read_lines; i++) {
      Measure measure = read_measure(lines[i], total_registres, line_nums[i]);
      if (measure.id == -1) {
        free_line_block(lines, N, line_nums);
        return NULL;
      }

      pthread_mutex_lock(&args->process_mutex); // lock
      process_measure(measure, registres);
      pthread_mutex_unlock(&args->process_mutex); // unlock
    }
  }

  free_line_block(lines, N, line_nums);
  return NULL;
}

int main(int argc, char **argv) {
  if (argc != 5) { // Valida exactament 4 arguments (catàleg, mesures, H, N)
    fprintf(stderr, "Ús: %s <catalogo> <dataset> <H> <N>\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  int H, N;
  if (parse_positive_int(argv[3], &H) != 0 ||
      parse_positive_int(argv[4], &N) != 0) {
    fprintf(stderr,
            "Error: H i N han de ser enters positius.\nÚs: %s <catalogo> "
            "<dataset> <H> <N>\n",
            argv[0]);
    exit(EXIT_FAILURE);
  }

  FILE *catalogo = fopen(argv[1], "r"); // Obre fitxer de catàleg
  if (!catalogo) {
    fprintf(stderr, "Error obrint el catàleg '%s': ", argv[1]);
    perror(NULL);
    exit(EXIT_FAILURE);
  }

  int total_registres = 0;
  Register *registres = read_catalogo(
      catalogo, &total_registres); // Llegeix el catàleg d'estacions
  fclose(catalogo); // El catàleg ja no es necessita: es tanca tant si hi ha
                    // error com si no
  if (!registres) {
    exit(EXIT_FAILURE);
  }

  FILE *dataset = fopen(argv[2], "r"); // Obre fitxer de mesures
  if (!dataset) {
    fprintf(stderr, "Error obrint el fitxer de mesures '%s': ", argv[2]);
    perror(NULL);
    free_registers(registres);
    exit(EXIT_FAILURE);
  }

  if (read_header(dataset) != 0) {
    fclose(dataset);
    free_registers(registres);
    exit(EXIT_FAILURE);
  }

  ThreadArgs args = {
      .dataset = dataset,
      .registres = registres,
      .total_registres = total_registres,
      .N = N,
      .num_linea = 1,
  };
  pthread_mutex_init(&args.read_mutex, NULL);
  pthread_mutex_init(&args.process_mutex, NULL);

  pthread_t ntid[H];

  int created = 0;
  for (int i = 0; i < H; i++) {
    int rc = pthread_create(&ntid[i], NULL, read_measures_parallel, &args);
    if (rc != 0) {
      fprintf(stderr, "Error creant el fil %d\n", i);
      for (int j = 0; j < created; j++) {
        pthread_join(ntid[j], NULL);
      }
      pthread_mutex_destroy(&args.read_mutex);
      pthread_mutex_destroy(&args.process_mutex);
      fclose(dataset);
      free_registers(registres);
      exit(EXIT_FAILURE);
    }
    created++;
  }

  for (int i = 0; i < H; i++) {
    pthread_join(ntid[i], NULL);
  }

  pthread_mutex_destroy(&args.read_mutex);
  pthread_mutex_destroy(&args.process_mutex);
  fclose(dataset); // Tanca fitxer de mesures
  print_results(registres,
                total_registres); // Imprimeix el resum TSV per stdout (només
                                  // si no hi ha error)

  free_registers(registres); // Allibera la memòria dinàmica utilitzada
  return 0;
}
