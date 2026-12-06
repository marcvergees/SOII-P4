#include "block.h"
#include "measures.h"
#include "monitor.h"
#include "register.h"
#include "utils.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
  Monitor *monitor;
  Register *registres;
  int total_registres;
  int N;
  pthread_mutex_t *process_mutex;
} ConsumerArgs;

/**
 * Allibera els recursos compartits del programa productor-consumidor.
 */
static void cleanup_resources(pthread_mutex_t *process_mutex, FILE *dataset,
                              Monitor *monitor, Register *registres) {
  pthread_mutex_destroy(process_mutex);
  fclose(dataset);
  destroy_monitor(monitor);
  free(monitor);
  free_registers(registres);
}

// B blocs
// N linies / bloc

void *consumidor(void *arg) {
  ConsumerArgs *args = (ConsumerArgs *)arg;
  Register *registres = args->registres;
  int total_registres = args->total_registres;
  int N = args->N;
  pthread_mutex_t *process_mutex = args->process_mutex;
  Monitor *monitor = args->monitor;

  block b;
  if (init_block(&b, N) != 0) {
    return NULL;
  }

  int error = 0;
  while (error == 0 && extract_monitor(monitor, &b) != 0) {
    for (int i = 0; i < b.nelems; i++) { // iterem les files del bloc
      Measure measure = read_measure(b.lines[i], total_registres, -1);
      if (measure.id == -1) {
        error = 1;
        break;
      }

      pthread_mutex_lock(process_mutex); // lock
      process_measure(measure, registres);
      pthread_mutex_unlock(process_mutex); // unlock
    }
  }

  free_block(&b, N);
  return NULL;
}

int main(int argc, char **argv) {
  if (argc != 6) { // Valida exactament 5 arguments (catàleg, mesures, H, N, B)
    fprintf(stderr, "Ús: %s <catalogo> <dataset> <H> <N> <B>\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  int H, N, B;
  if (parse_positive_int(argv[3], &H) != 0 ||
      parse_positive_int(argv[4], &N) != 0 ||
      parse_positive_int(argv[5], &B) != 0) {
    fprintf(stderr,
            "Error: H, N i B han de ser enters positius.\nÚs: %s <catalogo> "
            "<dataset> <H> <N> <B>\n",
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

  Monitor *monitor = malloc(sizeof(Monitor));
  initialize_monitor(monitor, B, N);

  pthread_mutex_t process_mutex;

  int rc = pthread_mutex_init(&process_mutex, NULL);
  if (rc != 0) {
    fclose(dataset);
    free_registers(registres);
    destroy_monitor(monitor);
    free(monitor);
    exit(EXIT_FAILURE);
  }

  ConsumerArgs cons_args = {
      .monitor = monitor,
      .registres = registres,
      .total_registres = total_registres,
      .N = N,
      .process_mutex = &process_mutex,
  };

  pthread_t cons[H];

  for (int i = 0; i < H; i++) {
    int cons_create = pthread_create(&cons[i], NULL, consumidor, &cons_args);
    if (cons_create != 0) {
      fprintf(stderr, "Error creant el consumidor %d\n", i);
      fclose(dataset);
      free_registers(registres);
      exit(EXIT_FAILURE);
    }
  }

  block prod_block;
  if (init_block(&prod_block, N) != 0) {
    close_monitor(monitor);
    for (int i = 0; i < H; i++) {
      pthread_join(cons[i], NULL);
    }
    cleanup_resources(&process_mutex, dataset, monitor, registres);
    exit(EXIT_FAILURE);
  }
  while (read_block(dataset, &prod_block, N) != 0) {
    insert_monitor(monitor, &prod_block);
  }
  close_monitor(monitor);
  free_block(&prod_block, N);

  for (int i = 0; i < H; i++) {
    pthread_join(cons[i], NULL);
  }

  print_results(registres,
                total_registres); // Imprimeix el resum TSV per stdout (només
                                  // si no hi ha error)
  cleanup_resources(&process_mutex, dataset, monitor, registres);
  return 0;
}
