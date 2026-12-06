#include "block.h"
#include <stdio.h>
#include <stdlib.h>

Block* block_alloc(int N) {
    Block *block = malloc(sizeof(Block));
    if (block == NULL) {
        fprintf(stderr, "Error: No s'ha pogut assignar memòria per al bloc\n");
        return NULL;
    }
    
    block->n_elems = 0;
    block->capacity = (size_t)N;
    block->lines = calloc(N, sizeof(char*)); // Inicialitzem a NULL per evitar accés a memòria no inicialitzada
    
    if (block->lines == NULL) {
        fprintf(stderr, "Error: No s'ha pogut assignar memòria per a les línies del bloc\n");
        block_free(block);
        return NULL;
    }
    
    for (size_t i = 0; i < block->capacity; i++) {
        block->lines[i] = malloc(MAX_LINE * sizeof(char));
        if (block->lines[i] == NULL) {
            fprintf(stderr, "Error: No s'ha pogut assignar memòria per a la línia %zu del bloc\n", i);
            block_free(block);
            return NULL;
        }
    }
    
    return block;
}

void block_free(Block *block) {
    if (block == NULL) return; // No hi ha res a alliberar

    if (block->lines == NULL) {
        free(block);
        return;
    }
    
    // Alliberem cada línia dins del bloc
    for (size_t i = 0; i < block->capacity; i++) {
        free(block->lines[i]);
    }
    
    // Alliberem el vector de línies i l'estructura del bloc
    free(block->lines);
    free(block);
    
    return;
}

int read_block(FILE *f, Block *block) {

    block->n_elems = 0; // Inicialitza el comptador de línies llegides

    while (block->n_elems < block->capacity) {
        if (fgets(block->lines[block->n_elems], MAX_LINE, f) == NULL) {
            if (feof(f)) {
                break; // Hem arribat al final del fitxer
            } else {
                fprintf(stderr, "Error: No s'ha pogut llegir una línia del fitxer de mesures\n");
                return -1;
            }
        }
        // Si la línia no hi cap (supera 511 bytes), es descarta la resta fins al '\n'
        // perquè no es llegeixi com una línia nova. El tros guardat no acaba en '\n'
        // i parse_line hi detectarà l'error "línia massa llarga".
        if (line_too_long(block->lines[block->n_elems], MAX_LINE)) {
            int c = fgetc(f);
            while (c != EOF && c != '\n') {
                c = fgetc(f);
            }
        }
        block->n_elems++; // Incrementem el comptador de línies llegides
    }

    return (int)block->n_elems; // Retornem el nombre de línies llegides
}
