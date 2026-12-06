#include "results.h"
#include <stdio.h>

int results_init(Results *r, Register *registres, int total) {
  r->registres = registres;
  r->total = total;
  if (pthread_mutex_init(&r->mutex, NULL) != 0) { // Crea el mutex dels resultats
    fprintf(stderr, "Error inicialitzant el mutex dels resultats\n");
    return -1;
  }
  return 0;
}

void results_update(Results *r, const Measure *m) {
  pthread_mutex_lock(&r->mutex);              // Entra a la secció crítica
  update_register(&r->registres[m->id], m);   // Aplica les 24 hores de la fila
  pthread_mutex_unlock(&r->mutex);            // Surt de la secció crítica
}

void results_destroy(Results *r) {
  pthread_mutex_destroy(&r->mutex);
}

int process_block(Block *block, Results *r) {
  for (size_t i = 0; i < block->n_elems; i++) {
    Measure m; // Fila analitzada: privada del fil (a la seva pila)

    // Anàlisi fora del mutex: parse_line no fa servir estat compartit.
    // Es passa 0 com a número de línia: dins un bloc no se sap a quina línia
    // del fitxer correspon, i el missatge d'error l'omet.
    if (parse_line(0, block->lines[i], &m, r->total) != 0) {
      return -1;
    }

    // m.date apunta dins block->lines[i]: s'actualitza abans de reutilitzar el bloc
    results_update(r, &m);
  }
  return 0;
}
