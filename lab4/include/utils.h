#ifndef UTILS_H
#define UTILS_H
#include "contract.h"
void print_str(const char *s);
void print_err(const char *s);
void print_int(int x);
int  read_line(char **line);
int  parse_int(const char *s, int *out);
void do_gcd(gcd_func f);
void do_sort(sort_func f);
#endif