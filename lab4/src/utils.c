#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <limits.h>
#include "utils.h"

void print_str(const char *s) { write(1, s, strlen(s)); }
void print_err(const char *s) { write(2, s, strlen(s)); }

void print_int(int x) {
    char tmp[16], res[16];
    int len = 0, t = 0;
    long v = x;
    if (v < 0) { res[len++] = '-'; v = -v; }
    if (v == 0) tmp[t++] = '0';
    while (v > 0) { tmp[t++] = '0' + v % 10; v /= 10; }
    while (t > 0) res[len++] = tmp[--t];
    write(1, res, len);
}

/* динамическая строка, без фиксированного буфера */
int read_line(char **line) {
    size_t cap = 64, len = 0;
    char *buf = malloc(cap);
    if (!buf) return -1;
    for (;;) {
        char c;
        ssize_t r = read(0, &c, 1);
        if (r < 0) { free(buf); return -1; }
        if (r == 0) { if (len == 0) { free(buf); return -1; } break; }
        if (len + 1 >= cap) {
            cap *= 2;
            char *nb = realloc(buf, cap);
            if (!nb) { free(buf); return -1; }
            buf = nb;
        }
        buf[len++] = c;
        if (c == '\n') break;
    }
    buf[len] = '\0';
    *line = buf;
    return (int)len;
}

int parse_int(const char *s, int *out) {
    char *end;
    long v = strtol(s, &end, 10);
    if (end == s || *end != '\0' || v > INT_MAX || v < INT_MIN) return -1;
    *out = (int)v;
    return 0;
}

void do_gcd(gcd_func f) {
    char *t1 = strtok(NULL, " \t\n");
    char *t2 = strtok(NULL, " \t\n");
    int a, b;
    if (!t1 || !t2 || strtok(NULL, " \t\n")) { print_err("error: gcd needs 2 numbers\n"); return; }
    if (parse_int(t1, &a) < 0 || parse_int(t2, &b) < 0 || a <= 0 || b <= 0) {
        print_err("error: natural numbers required\n"); return;
    }
    print_int(f(a, b)); print_str("\n");
}

void do_sort(sort_func f) {
    int *arr = NULL; size_t n = 0, cap = 0;
    char *t;
    while ((t = strtok(NULL, " \t\n")) != NULL) {
        int v;
        if (parse_int(t, &v) < 0) { print_err("error: bad number\n"); free(arr); return; }
        if (n == cap) {
            cap = cap ? cap * 2 : 8;
            int *na = realloc(arr, cap * sizeof(int));
            if (!na) { print_err("error: malloc\n"); free(arr); return; }
            arr = na;
        }
        arr[n++] = v;
    }
    if (n == 0) { print_err("error: sort needs numbers\n"); free(arr); return; }
    int *res = f(arr, n);
    if (!res) { print_err("error: sort failed\n"); free(arr); return; }
    for (size_t i = 0; i < n; i++) { print_int(res[i]); print_str(i + 1 < n ? " " : "\n"); }
    free(arr);
}