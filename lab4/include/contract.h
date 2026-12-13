#ifndef CONTRACT_H
#define CONTRACT_H
#include <stddef.h>

int gcd(int a, int b);           /* контракт 4: НОД */
int *sort(int *array, size_t n); /* контракт 9: сортировка, возвращает массив */

typedef int (*gcd_func)(int, int);
typedef int *(*sort_func)(int *, size_t);
#endif