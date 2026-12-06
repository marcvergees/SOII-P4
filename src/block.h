#ifndef BLOCK_H
#define BLOCK_H
#include <stdio.h>
#include "utils.h"   // MAX_LINE

typedef struct {
    size_t n_elems;
    size_t capacity;
    char **lines;
} Block;

Block *block_alloc(int N);
void block_free(Block *block);
int read_block(FILE *f, Block *block);
#endif