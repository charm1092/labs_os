#include "contracts.h"

#include <math.h>

float pi(int k)
{
    if (k < 1)
    {
        return NAN;
    }

    // Ряд Лейбница: π / 4 = 1 - 1/3 + 1/5 - 1/7 + ...
    // Суммируем первые k членов. Индекс i начинается с нуля,
    // поэтому знаменатель 2*i + 1 сначала равен 1.
    double sum = 0.0;
    int sign = 1;

    for (int i = 0; i < k; i++)
    {
        double denominator = 2.0 * i + 1.0;
        sum += sign / denominator;
        sign = -sign;  // У следующего члена будет противоположный знак.
    }

    // Внутри считаем в double, наружу возвращаем float по контракту.
    return (float)(4.0 * sum);
}

int *sort(int *array, size_t n)
{
    // end — правая граница ещё не отсортированной части, сама в неё не входит.
    // Если в этой части осталось 0 или 1 число, переставлять уже нечего.
    for (size_t end = n; end > 1; end--)
    {
        int swapped = 0;

        // Сравниваем соседние числа и ставим большее справа.
        for (size_t i = 1; i < end; i++)
        {
            if (array[i - 1] > array[i])
            {
                int temp = array[i - 1];
                array[i - 1] = array[i];
                array[i] = temp;
                swapped = 1;
            }
        }

        // После прохода самое большое число оказалось на месте end - 1.
        // Если обменов вообще не было, весь массив уже отсортирован.
        if (swapped == 0)
        {
            break;
        }
    }

    return array;
}
