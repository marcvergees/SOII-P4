#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>

#define MAX_LINE 512            // L: bytes per línia (511 + '\0')
#define LIMIT_LINE_DATASET 26   // Camps per fila de mesures: ID, FECHA, H01..H24
#define LIMIT_LINE_CATALOGO 6   // Camps per fila del catàleg: ID, CODI_EOI, ESTACION, MAGNITUD, CONTAMINANTE, UNIDAD

/**
 * Valida si una cadena de data té el format AAAA-MM-DD
 * i representa una data real de calendari.
 * Retorna 1 si és vàlida, 0 en cas contrari.
 */
int is_valid_date(const char *date);

/**
 * Indica si la línia que acaba de llegir fgets supera els 511 bytes (inclòs
 * el '\n'): el buffer s'ha omplert del tot i no acaba en '\n'.
 * Retorna 1 si la línia és massa llarga, 0 si no.
 */
int line_too_long(const char *line, size_t size);

/**
 * Indica si un camp té format numèric "net": comença per dígit o per '-'
 * seguit de dígit, i no és hexadecimal. Rebutja espais inicials, '+',
 * camps buits, "nan", "inf" i "0x...". Retorna 1 si és vàlid, 0 si no.
 */
int is_plain_number(const char *s);

/**
 * Converteix un camp horari (no buit) a double i el desa a *out. Retorna 0 si
 * el camp és un número finit complet, o -1 si no té format numèric net
 * (is_plain_number), la conversió no consumeix tot el camp, no és finit o
 * està fora del rang de double.
 */
int parse_value(const char *field, double *out);

/**
 * Converteix un argument (H, N o B) a enter positiu. L'argument ha de ser
 * un enter complet en base 10, format només per dígits, més gran que 0 i
 * representable en un int. Retorna 0 si és vàlid, o -1 en cas contrari.
 */
int parse_positive_int(const char *s, int *out);

#endif // UTILS_H
