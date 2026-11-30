#include "contracts.h"

#include <math.h>

float pi(int k)
{
    if (k < 1)
    {
        return NAN;
    }

    double product = 1.0;

    for (int i = 0; i < k; i++)
    {
        double twice = 2.0 * (i + 1);
        product *= (twice / (twice - 1.0)) * (twice / (twice + 1.0));
    }

    return (float)(2.0 * product);
}

static size_t partition(int *array, size_t left, size_t right)
{
    int pivot = array[left + (right - left) / 2];
    size_t i = left;
    size_t j = right;

    while (1)
    {
        while (array[i] < pivot)
        {
            i++;
        }
        while (array[j] > pivot)
        {
            j--;
        }

        if (i >= j)
        {
            return j;
        }

        int temp = array[i];
        array[i] = array[j];
        array[j] = temp;

        i++;
        j--;
    }
}

static void quick_sort(int *array, size_t left, size_t right)
{
    if (left >= right)
    {
        return;
    }

    size_t middle = partition(array, left, right);
    quick_sort(array, left, middle);
    quick_sort(array, middle + 1, right);
}

int *sort(int *array, size_t n)
{
    if (n > 1)
    {
        quick_sort(array, 0, n - 1);
    }

    return array;
}
