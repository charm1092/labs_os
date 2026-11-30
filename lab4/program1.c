#include "contracts.h"
#include "command.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    while (1)
    {
        struct Command command;
        int code = read_command(&command);
        if (code == INPUT_END)
        {
            return 0;
        }
        if (code == INPUT_FAILURE)
        {
            return 1;
        }
        if (code == INPUT_EMPTY)
        {
            continue;
        }

        // Линковщик уже связал вызовы pi и sort с первой библиотекой.
        // Поэтому здесь можно вызывать функции обычным способом.
        if (code == 1)
        {
            float result = pi(command.k);
            if (isnan(result))
            {
                fprintf(stderr, "k должно быть положительным.\n");
            }
            else
            {
                printf("%.6f\n", result);
            }
        }
        else if (code == 2)
        {
            // sort меняет элементы на месте, result указывает на тот же массив.
            int *result = sort(command.array, command.n);
            print_array(result, command.n);
            free(command.array);
        }
        else
        {
            fprintf(stderr, "Введите 1 k или 2 n и затем n чисел.\n");
        }
    }
}
