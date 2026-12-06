#ifndef MONITOR_H
#define MONITOR_H

#include "block.h"
#include <pthread.h>

/**
 * Monitor del búfer circular de blocs entre el productor i els consumidors.
 * Tot l'estat (búfer, índexs, ocupació i tancament) està protegit pel mutex,
 * i la resta del programa només hi accedeix a través de les funcions d'aquest mòdul.
 *
 * El búfer guarda punters a blocs (Block *): en inserir i extreure només
 * s'intercanvien punters, mai les cadenes. En cada instant cada bloc pertany
 * a un únic fil o al búfer.
 *
 * Invariants (amb el mutex adquirit):
 *   - 0 <= count <= capacity
 *   - Les posicions out, out+1, ..., out+count-1 (mòdul capacity) tenen blocs plens;
 *     la resta tenen blocs lliures (buits o ja processats) que es lliuren al productor.
 *   - Cada posició té sempre un bloc: el búfer conté exactament 'capacity' blocs.
 *   - Un cop closed == 1, el productor ja no insereix cap bloc més.
 */
typedef struct {
  Block **buf;              // Vector circular de 'capacity' punters a bloc
  int capacity;             // B: capacitat del búfer, en blocs
  int in;                   // Posició on el productor deixarà el pròxim bloc ple
  int out;                  // Posició d'on un consumidor agafarà el pròxim bloc ple
  int count;                // Nombre de blocs plens al búfer
  int closed;               // 1 quan el productor ja no inserirà més blocs
  pthread_mutex_t mutex;    // Protegeix tots els camps anteriors
  pthread_cond_t not_empty; // Hi esperen els consumidors quan no hi ha blocs plens
  pthread_cond_t not_full;  // Hi espera el productor quan el búfer està ple
} Monitor;

/**
 * Inicialitza el monitor amb un búfer de B posicions, cadascuna amb un bloc
 * buit de N línies (reservat aquí i alliberat a monitor_destroy).
 * Retorna 0 si tot va bé, o -1 si hi ha hagut algun error (ja informat per
 * stderr); en aquest cas no queda cap recurs reservat.
 */
int monitor_init(Monitor *m, int B, int N);

/**
 * Inserció (productor). Espera mentre el búfer estigui ple. Després
 * intercanvia el bloc ple del productor (*block) per un bloc buit del búfer:
 * en retornar, *block apunta a un bloc buit que el productor pot reutilitzar.
 */
void monitor_put(Monitor *m, Block **block);

/**
 * Extracció (consumidor). Espera mentre el búfer estigui buit i no s'hagi
 * tancat. Si hi ha un bloc ple, l'intercanvia pel bloc ja processat del
 * consumidor (*block) i retorna 1: en retornar, *block apunta al bloc ple.
 * Si el búfer està tancat i buit, no toca *block i retorna 0 (no queda feina).
 */
int monitor_get(Monitor *m, Block **block);

/**
 * Tancament (productor, en acabar la lectura). Marca el búfer com a tancat i
 * desperta tots els consumidors que esperen, perquè processin els blocs
 * pendents i acabin quan el búfer quedi buit.
 */
void monitor_close(Monitor *m);

/**
 * Destrueix el monitor: allibera els B blocs que queden al búfer i el vector,
 * i destrueix el mutex i les variables de condició. S'ha de cridar quan ja
 * no queda cap fil que l'utilitzi (després dels pthread_join).
 */
void monitor_destroy(Monitor *m);

#endif // MONITOR_H
