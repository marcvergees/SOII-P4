#include "measures.h"
#include "register.h"
#include "block.h"
#include "results.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

/**
 * Lector compartit: el fitxer de mesures (ja sense capçalera) i el mutex
 * que en protegeix la lectura. Els fils només hi accedeixen a través de
 * reader_get_block.
 */
typedef struct {
  FILE *f;               // Fitxer de mesures compartit
  pthread_mutex_t mutex; // Mutex de lectura (diferent del de resultats, que protegeix l'escriptura)
} Reader;

/**
 * Arguments de cada fil treballador. 'reader' i 'results' són compartits
 * (cada un amb el seu mutex); 'N' i 'error' són propis de cada fil.
 */
typedef struct {
  Reader *reader;   // Compartit: fitxer de mesures i mutex de lectura
  Results *results; // Compartit: registres i mutex de resultats
  int N;            // Màxim de files que el fil agafa en cada accés al fitxer
  int error;        // Sortida (1 si hi ha error, 0 si tot va bé)
} ThreadArgs;

/**
 * Llegeix fins a N línies consecutives al bloc privat del fil, en exclusió
 * mútua: tot el bloc es llegeix amb una sola entrada a la secció crítica.
 * Retorna les línies llegides (0 = no en queden) o -1 si hi ha error de lectura.
 */
static int reader_get_block(Reader *r, Block *b) {
  pthread_mutex_lock(&r->mutex);
  int n = read_block(r->f, b);
  pthread_mutex_unlock(&r->mutex);
  return n;
}

/**
 * Funció d'entrada de cada fil treballador. Reserva el seu bloc privat i
 * repeteix fins que no queden files:
 *   1. Llegeix fins a N línies consecutives (lectura protegida pel mutex de lectura).
 *   2. Allibera el mutex de lectura i analitza el bloc privat.
 *   3. Actualitza els resultats compartits (protegits pel mutex de resultats).
 *   4. Reutilitza el mateix bloc per demanar més feina.
 * Si hi ha un error (memòria, lectura o dades), el desa a args->error i surt.
 */
static void *thread_exec(void *arg) {
  ThreadArgs *a = (ThreadArgs *) arg;
  Block *b = block_alloc(a->N);             // Bloc privat del fil
  if (b == NULL) { a->error = 1; return NULL; }

  int n;
  while ((n = reader_get_block(a->reader, b)) > 0) {    // 1. Lectura protegida
    if (process_block(b, a->results) != 0) {            // 2-3. Anàlisi + actualització
      a->error = 1;
      break;
    }
  }                                                     // 4. Es reutilitza el bloc
  if (n < 0) a->error = 1;
  block_free(b);
  return NULL;
}

/**
 * Versió paral·lela. Ús: ./paralelo <catalogo> <dataset> <H> <N>
 * H: nombre de fils treballadors. N: màxim de files que agafa cada fil
 * en un accés al fitxer. Els errors s'informen per stderr i el programa
 * acaba amb EXIT_FAILURE, alliberant abans els recursos.
 */
int main(int argc, char **argv) {
  if (argc != 5) { // Valida exactament 4 arguments (catàleg, mesures, H i N)
    fprintf(stderr, "Ús: %s <catalogo> <dataset> <H> <N>\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  int H, N; // Fils treballadors i files màximes per bloc
  if (parse_positive_int(argv[3], &H) != 0 || parse_positive_int(argv[4], &N) != 0) {
    fprintf(stderr, "Error: H i N han de ser enters positius\n");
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

  // Lector compartit: el fitxer de mesures i el seu mutex de lectura
  Reader reader;
  reader.f = dataset;
  if (pthread_mutex_init(&reader.mutex, NULL) != 0) {
    fprintf(stderr, "Error inicialitzant el mutex de lectura\n");
    fclose(dataset);
    free_registers(registres);
    exit(EXIT_FAILURE);
  }

  // Resultats compartits: els registres i el seu mutex (diferent del de lectura)
  Results results;
  if (results_init(&results, registres, total_registres) != 0) {
    pthread_mutex_destroy(&reader.mutex);
    fclose(dataset);
    free_registers(registres);
    exit(EXIT_FAILURE);
  }

  // Identificadors i arguments de cada fil (H es coneix en temps d'execució)
  pthread_t *threads = malloc(H * sizeof(pthread_t));
  ThreadArgs *args = malloc(H * sizeof(ThreadArgs));
  if (threads == NULL || args == NULL) {
    perror("Error assignant memòria per als fils");
    free(threads); // free(NULL) no fa res
    free(args);
    results_destroy(&results);
    pthread_mutex_destroy(&reader.mutex);
    fclose(dataset);
    free_registers(registres);
    exit(EXIT_FAILURE);
  }

  int status = 0;  // 0 = tot correcte, -1 = hi ha hagut algun error
  int created = 0; // Fils creats correctament (només d'aquests es fa el join)
  for (int i = 0; i < H; i++) {
    args[i].reader = &reader;
    args[i].results = &results;
    args[i].N = N;
    args[i].error = 0;
    if (pthread_create(&threads[i], NULL, thread_exec, (void *) &args[i]) != 0) {
      fprintf(stderr, "Error creant el fil %d\n", i);
      status = -1; // Els fils ja creats acabaran la feina; després es fa el join
      break;
    }
    created++;
  }

  // Espera que acabin tots els fils creats i recull si algun ha tingut error
  for (int i = 0; i < created; i++) {
    if (pthread_join(threads[i], NULL) != 0) {
      fprintf(stderr, "Error esperant el fil %d\n", i);
      status = -1;
    }
    if (args[i].error) {
      status = -1;
    }
  }

  if (status == 0) {
    print_results(registres, total_registres); // Imprimeix el resum TSV per stdout (només si no hi ha error)
  }

  // Alliberament de recursos (ja no queda cap fil en execució)
  free(threads);
  free(args);
  results_destroy(&results);
  pthread_mutex_destroy(&reader.mutex);
  fclose(dataset);
  free_registers(registres);
  return status == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
