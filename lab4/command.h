#ifndef COMMAND_H
#define COMMAND_H

#include <stddef.h>

#define INPUT_END (-1)
#define INPUT_INVALID (-2)
#define INPUT_EMPTY (-3)
#define INPUT_FAILURE (-4)

struct Command
{
    int k;       // Аргумент для команды 1.
    size_t n;    // Количество чисел для команды 2.
    int *array;  // Массив для команды 2. Его потом освобождает программа.
};

// При успехе возвращает номер команды 0, 1 или 2.
int read_command(struct Command *command);
void print_array(const int *array, size_t n);

#endif
