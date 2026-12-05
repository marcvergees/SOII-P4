#include "measures.h"
#include "register.h"
#include "utils.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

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
  };

  pthread_t ntid[H];

  int created = 0;
  for (int i = 0; i < H; i++) {
    int rc = pthread_create(&ntid[i], NULL, read_measures_parallel, &args);
    if (rc != 0) {
      fprintf(stderr, "Error creant el fil %d\n", i);
      for (int j = 0; j < created; j++) {
        pthread_join(ntid[j], NULL);
      }
      fclose(dataset);
      free_registers(registres);
      exit(EXIT_FAILURE);
    }
    created++;
  }

  for (int i = 0; i < H; i++) {
    pthread_join(ntid[i], NULL);
  }

  fclose(dataset); // Tanca fitxer de mesures
  print_results(registres,
                total_registres); // Imprimeix el resum TSV per stdout (només
                                  // si no hi ha error)

  free_registers(registres); // Allibera la memòria dinàmica utilitzada
  return 0;
}
