#ifndef CONTRACTS_H
#define CONTRACTS_H

#include <stddef.h>

float pi(int k);

int *sort(int *array, size_t n);

typedef float (*PiFunc)(int);
typedef int *(*SortFunc)(int *, size_t);

#endif
