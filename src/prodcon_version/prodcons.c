#include "measures.h"
#include "register.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>

/**
 * Versió productor-consumidor. Ús: ./prodcons <catalogo> <dataset> <H> <N> <B>
 * H: nombre de fils consumidors (a més del fil principal, que és el productor).
 * N: màxim de files per bloc. B: capacitat del búfer circular, en blocs.
 * Els errors s'informen per stderr i el programa acaba amb EXIT_FAILURE,
 * alliberant abans els recursos.
 */
int main(int argc, char **argv) {
  if (argc != 6) { // Valida exactament 5 arguments (catàleg, mesures, H, N i B)
    fprintf(stderr, "Ús: %s <catalogo> <dataset> <H> <N> <B>\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  int H, N, B; // Fils consumidors, files màximes per bloc i capacitat del búfer (blocs)
  if (parse_positive_int(argv[3], &H) != 0 || parse_positive_int(argv[4], &N) != 0 ||
      parse_positive_int(argv[5], &B) != 0) {
    fprintf(stderr, "Error: H, N i B han de ser enters positius\n");
    fprintf(stderr, "Ús: %s <catalogo> <dataset> <H> <N> <B>\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  FILE *catalogo = fopen(argv[1], "r"); // Obre fitxer de catàleg
  if (!catalogo) {
    fprintf(stderr, "Error obrint el catàleg '%s': ", argv[1]);
    perror(NULL);
    exit(EXIT_FAILURE);
  }

  int total_registres = 0;
  Register *registres = read_catalogo(catalogo, &total_registres); // Llegeix el catàleg d'estacions
  fclose(catalogo); // El catàleg ja no es necessita: es tanca tant si hi ha error com si no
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

  // Processa les mesures i extreu extrems
  int status = read_measures(dataset, registres, total_registres);
  fclose(dataset); // Tanca fitxer de mesures

  if (status == 0) {
    print_results(registres, total_registres); // Imprimeix el resum TSV per stdout (només si no hi ha error)
  }

  free_registers(registres); // Allibera la memòria dinàmica utilitzada
  return status == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
