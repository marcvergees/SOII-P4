#ifndef BLOCK_H
#define BLOCK_H
#include <stdio.h>
#include "utils.h"   // MAX_LINE

/**
 * Bloc de fins a 'capacity' (N) línies consecutives del fitxer de mesures.
 * Cada línia té MAX_LINE (L = 512) bytes reservats. Les línies es reserven
 * una sola vegada (block_alloc) i es reutilitzen a cada lectura.
 */
typedef struct {
    size_t n_elems;   // Nombre de files guardades ara al bloc (<= capacity)
    size_t capacity;  // N: màxim de files que hi caben
    char **lines;     // Vector de 'capacity' línies de MAX_LINE bytes
} Block;

/**
 * Reserva un bloc buit amb capacitat per a N línies de MAX_LINE bytes.
 * Retorna el bloc, o NULL si falla alguna reserva (ja informat per stderr);
 * en aquest cas no queda cap memòria reservada.
 */
Block *block_alloc(int N);

/**
 * Allibera el bloc, totes les seves línies i el vector de línies.
 * Accepta NULL i blocs reservats parcialment (no fa res amb les línies a NULL).
 */
void block_free(Block *block);

/**
 * Llegeix fins a 'capacity' línies consecutives del fitxer 'f' i les guarda
 * al bloc (sobreescriu el contingut anterior). Si una línia supera els 511
 * bytes, en guarda només el principi (sense '\n') i descarta la resta, perquè
 * parse_line hi detecti l'error una sola vegada. No és thread-safe: si el
 * fitxer és compartit, s'ha de cridar amb el mutex de lectura adquirit.
 * Retorna el nombre de línies llegides (0 si ja no en queden), o -1 si hi
 * ha hagut un error de lectura (ja informat per stderr).
 */
int read_block(FILE *f, Block *block);

#endif // BLOCK_H
