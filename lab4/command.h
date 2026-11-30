#ifndef COMMAND_H
#define COMMAND_H

#include <stddef.h>

#define INPUT_END (-1)
#define INPUT_INVALID (-2)
#define INPUT_EMPTY (-3)
#define INPUT_FAILURE (-4)

struct Command
{
    int k;
    size_t n;
    int *array;
};

int read_command(struct Command *command);
void print_array(const int *array, size_t n);

#endif
