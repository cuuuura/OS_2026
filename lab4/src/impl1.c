#include "contract.h"

/* Реализация 1: Евклид */
int gcd(int a, int b) {
    while (b != 0) { int t = a % b; a = b; b = t; }
    return a;
}

/* Реализация 1: пузырёк */
int *sort(int *array, size_t n) {
    for (size_t i = 0; i + 1 < n; i++)
        for (size_t j = 0; j + 1 < n - i; j++)
            if (array[j] > array[j+1]) {
                int t = array[j]; array[j] = array[j+1]; array[j+1] = t;
            }
    return array;
}