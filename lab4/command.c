#define _POSIX_C_SOURCE 200809L  // Включает объявление getline в stdio.h.

#include "command.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 1 — прочитали целое число, 0 — строка кончилась, -1 — ошибка ввода.
static int read_int(char **position, int *number)
{
    char *start = *position;
    while (isspace((unsigned char)*start))
    {
        start++;
    }
    if (*start == '\0')
    {
        return 0;
    }

    // strtol возвращает число и записывает в end место, где остановилось чтение.
    // Проверяем границы int до приведения типа.
    char *end;
    errno = 0;
    long value = strtol(start, &end, 10);
    if (end == start || errno == ERANGE || value < INT_MIN || value > INT_MAX)
    {
        return -1;
    }
    if (*end != '\0' && !isspace((unsigned char)*end))
    {
        return -1;  // Например, "5x" нельзя принять как число 5.
    }

    *number = (int)value;
    *position = end;
    return 1;
}

static int read_array(char *position, struct Command *command)
{
    int n;
    if (read_int(&position, &n) != 1 || n < 0)
    {
        return INPUT_INVALID;
    }

    // Каждое число занимает хотя бы один символ. По этой проверке видно,
    // что длина "1000000" при двух введённых числах ошибочна, ещё до malloc.
    // Вторая проверка защищает умножение на размер элемента.
    size_t length = (size_t)n;
    if (length > strlen(position) || length > SIZE_MAX / sizeof(int))
    {
        return INPUT_INVALID;
    }

    int *array = NULL;
    if (n > 0)
    {
        array = malloc(length * sizeof(*array));
        if (array == NULL)
        {
            fprintf(stderr, "Не удалось выделить память под массив.\n");
            return INPUT_FAILURE;
        }
    }

    int count = 0;
    while (count < n && read_int(&position, &array[count]) == 1)
    {
        count++;
    }

    // После n чисел строка должна закончиться. При ошибке массив нужен
    // только внутри этой функции, поэтому освобождаем его здесь.
    int extra;
    if (count != n || read_int(&position, &extra) != 0)
    {
        free(array);
        return INPUT_INVALID;
    }

    command->n = length;
    command->array = array;
    return 2;
}

static int parse_command(char *line, struct Command *command)
{
    int code;
    int result = read_int(&line, &code);
    if (result == 0)
    {
        return INPUT_EMPTY;
    }
    if (result < 0)
    {
        return INPUT_INVALID;
    }

    if (code == 2)
    {
        return read_array(line, command);
    }

    // Команда 1 принимает одно число, команда 0 вводится сама по себе.
    if (code == 1 && read_int(&line, &command->k) != 1)
    {
        return INPUT_INVALID;
    }

    int extra;
    if ((code == 0 || code == 1) && read_int(&line, &extra) == 0)
    {
        return code;
    }
    return INPUT_INVALID;
}

int read_command(struct Command *command)
{
    // getline самостоятельно выделяет память и читает всю строку.
    // Буфер растёт вместе со строкой, поэтому можно ввести и длинный массив.
    char *line = NULL;
    size_t capacity = 0;
    if (getline(&line, &capacity, stdin) < 0)
    {
        free(line);
        if (feof(stdin))
        {
            return INPUT_END;
        }
        perror("getline");
        return INPUT_FAILURE;
    }

    int result = parse_command(line, command);
    free(line);
    return result;
}

void print_array(const int *array, size_t n)
{
    for (size_t i = 0; i < n; i++)
    {
        if (i > 0)
        {
            putchar(' ');
        }
        printf("%d", array[i]);
    }
    putchar('\n');
}
