#include "contracts.h"

#include <math.h>

float pi(int k)
{
    if (k < 1)
    {
        return NAN;
    }

    double sum = 0.0;
    int sign = 1;

    for (int i = 0; i < k; i++)
    {
        double denominator = 2.0 * i + 1.0;
        sum += sign / denominator;
        sign = -sign;
    }

    return (float)(4.0 * sum);
}

int *sort(int *array, size_t n)
{
    for (size_t end = n; end > 1; end--)
    {
        int swapped = 0;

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

        if (swapped == 0)
        {
            break;
        }
    }

    return array;
}
