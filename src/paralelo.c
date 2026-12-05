#include "measures.h"
#include "register.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
  if (argc != 5) { // Valida exactament 2 arguments (catàleg i mesures)
    fprintf(stderr, "Ús: %s <catalogo> <dataset> <H> <N>\n", argv[0]);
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

  if (read_header(dataset) != 0)
    return -1;

  int H = atoi(argv[3]);
  int N = atoi(argv[4]);

  pthread_t ntid[H];

  for (int i = 0; i < H; i++) {
    pthread_create(&ntid[i], NULL, read_measures_parallel,
                   &(ThreadArgs){dataset, registres, total_registres, N});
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
