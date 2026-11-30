#ifndef CONTRACTS_H
#define CONTRACTS_H

#include <stddef.h>

// Оба файла .so предоставляют эти две функции.
// k — количество членов ряда или множителей произведения, k >= 1.
float pi(int k);

// Сортируем исходный массив по возрастанию и возвращаем тот же указатель.
// Память под массив выделяет и освобождает вызывающая программа.
int *sort(int *array, size_t n);

// Такие типы указателей нужны программе №2 для адресов из dlsym.
typedef float (*PiFunc)(int);
typedef int *(*SortFunc)(int *, size_t);

#endif
