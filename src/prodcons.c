#include "measures.h"
#include "register.h"
#include "block.h"
#include "results.h"
#include "monitor.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

/**
 * Arguments de cada fil consumidor. 'monitor' i 'results' són compartits
 * (cada un amb el seu mutex); 'block' i 'error' són propis del consumidor.
 * En acabar, 'block' apunta al bloc que posseeix el consumidor, que allibera main.
 */
typedef struct {
  Monitor *monitor;  // Compartit: búfer de blocs entre productor i consumidors
  Results *results;  // Compartit: registres protegits pel seu mutex
  Block *block;      // Bloc propi del consumidor (es va intercanviant amb el búfer)
  int error;         // Sortida (1 si hi ha error en les dades, 0 si tot va bé)
} ConsumerArgs;

/**
 * Funció d'entrada de cada fil consumidor. Repeteix fins que el búfer
 * estigui tancat i buit:
 *   1. Extreu un bloc ple del monitor, entregant-hi a canvi el bloc ja processat.
 *   2. Analitza el bloc fora del mutex del monitor i actualitza els resultats
 *      compartits (protegits pel seu propi mutex).
 * Si hi ha un error en les dades, el desa a args->error i deixa de processar,
 * però continua extraient blocs: si deixés de consumir, el productor podria
 * quedar bloquejat per sempre amb el búfer ple.
 */
static void *consumer_exec(void *arg) {
  ConsumerArgs *a = (ConsumerArgs *) arg;

  while (monitor_get(a->monitor, &a->block)) { // 0 = búfer tancat i buit
    if (!a->error && process_block(a->block, a->results) != 0) {
      a->error = 1;
    }
  }
  return NULL;
}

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

  if (skip_header(dataset) != 0) { // El fil principal descarta la capçalera abans de crear els fils
    fclose(dataset);
    free_registers(registres);
    exit(EXIT_FAILURE);
  }

  // Resultats compartits: els registres i el seu mutex (diferent del del monitor)
  Results results;
  if (results_init(&results, registres, total_registres) != 0) {
    fclose(dataset);
    free_registers(registres);
    exit(EXIT_FAILURE);
  }

  // Monitor amb el búfer circular de B blocs buits de N línies
  Monitor monitor;
  if (monitor_init(&monitor, B, N) != 0) {
    results_destroy(&results);
    fclose(dataset);
    free_registers(registres);
    exit(EXIT_FAILURE);
  }

  // Identificadors i arguments de cada consumidor (H es coneix en temps d'execució)
  pthread_t *threads = malloc(H * sizeof(pthread_t));
  ConsumerArgs *args = malloc(H * sizeof(ConsumerArgs));
  if (threads == NULL || args == NULL) {
    perror("Error assignant memòria per als fils");
    free(threads); // free(NULL) no fa res
    free(args);
    monitor_destroy(&monitor);
    results_destroy(&results);
    fclose(dataset);
    free_registers(registres);
    exit(EXIT_FAILURE);
  }

  // Bloc privat de cada consumidor i del productor (B + H + 1 blocs en total amb els del búfer)
  int allocated = 0; // Blocs de consumidor reservats correctament
  for (int i = 0; i < H; i++) {
    args[i].block = block_alloc(N);
    if (args[i].block == NULL) { // block_alloc ja ha informat de l'error
      break;
    }
    allocated++;
  }
  Block *prod_block = NULL;
  if (allocated == H) {
    prod_block = block_alloc(N);
  }
  if (prod_block == NULL) { // Ha fallat la reserva d'algun bloc
    for (int i = 0; i < allocated; i++) {
      block_free(args[i].block);
    }
    free(threads);
    free(args);
    monitor_destroy(&monitor);
    results_destroy(&results);
    fclose(dataset);
    free_registers(registres);
    exit(EXIT_FAILURE);
  }

  int status = 0;  // 0 = tot correcte, -1 = hi ha hagut algun error
  int created = 0; // Consumidors creats correctament (només d'aquests es fa el join)
  for (int i = 0; i < H; i++) {
    args[i].monitor = &monitor;
    args[i].results = &results;
    args[i].error = 0;
    if (pthread_create(&threads[i], NULL, consumer_exec, (void *) &args[i]) != 0) {
      fprintf(stderr, "Error creant el fil consumidor %d\n", i);
      status = -1; // No es produeix res: es tanca el monitor perquè els creats acabin
      break;
    }
    created++;
  }

  // Productor (fil principal): llegeix blocs de fins a N files fora del mutex
  // del monitor i els insereix al búfer, rebent a canvi un bloc buit
  if (status == 0) {
    int n;
    while ((n = read_block(dataset, prod_block)) > 0) {
      monitor_put(&monitor, &prod_block);
    }
    if (n < 0) { // Error de lectura (ja informat per read_block)
      status = -1;
    }
  }

  // Fi de la lectura: tanca el monitor i desperta els consumidors que esperen
  monitor_close(&monitor);

  // Espera que acabin tots els consumidors creats i recull si algun ha tingut error
  for (int i = 0; i < created; i++) {
    if (pthread_join(threads[i], NULL) != 0) {
      fprintf(stderr, "Error esperant el fil consumidor %d\n", i);
      status = -1;
    }
    if (args[i].error) {
      status = -1;
    }
  }

  if (status == 0) {
    print_results(registres, total_registres); // Imprimeix el resum TSV per stdout (només si no hi ha error)
  }

  // Alliberament de recursos (ja no queda cap fil en execució). Cada bloc és
  // ara del productor, d'un consumidor o del búfer: s'alliberen tots una vegada.
  block_free(prod_block);
  for (int i = 0; i < H; i++) {
    block_free(args[i].block);
  }
  monitor_destroy(&monitor); // Allibera els B blocs que queden al búfer
  free(threads);
  free(args);
  results_destroy(&results);
  fclose(dataset);
  free_registers(registres);
  return status == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
