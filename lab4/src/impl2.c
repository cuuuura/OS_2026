#include "contract.h"

/* Реализация 2: наивный перебор делителей */
int gcd(int a, int b) {
    int m = a < b ? a : b;
    for (int i = m; i > 1; i--)
        if (a % i == 0 && b % i == 0) return i;
    return 1;
}

/* Реализация 2: Хоар */
static void quick(int *a, int lo, int hi) {
    if (lo >= hi) return;
    int pivot = a[lo + (hi - lo) / 2];
    int i = lo - 1, j = hi + 1;
    while (1) {
        do { i++; } while (a[i] < pivot);
        do { j--; } while (a[j] > pivot);
        if (i >= j) break;
        int t = a[i]; a[i] = a[j]; a[j] = t;
    }
    quick(a, lo, j);
    quick(a, j + 1, hi);
}

int *sort(int *array, size_t n) {
    if (n > 1) quick(array, 0, (int)n - 1);
    return array;
}