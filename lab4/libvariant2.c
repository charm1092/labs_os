#include "contracts.h"

#include <math.h>

float pi(int k)
{
    if (k < 1)
    {
        return NAN;
    }

    // Произведение Валлиса приближает π / 2.
    // Для номера i от 1 до k множитель равен (2i)/(2i-1) * (2i)/(2i+1).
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
    // Берём значение среднего элемента и сохраняем его отдельно.
    // Сам элемент массива потом может переехать при обмене.
    int pivot = array[left + (right - left) / 2];
    size_t i = left;
    size_t j = right;

    while (1)
    {
        // Слева ищем число >= опорного, справа ищем число <= опорного.
        while (array[i] < pivot)
        {
            i++;
        }
        while (array[j] > pivot)
        {
            j--;
        }

        // Индексы встретились или пересеклись. j — конец левой части.
        if (i >= j)
        {
            return j;
        }

        int temp = array[i];
        array[i] = array[j];
        array[j] = temp;

        // Двигаем обе границы даже при равных числах, чтобы цикл шёл дальше.
        i++;
        j--;
    }
}

static void quick_sort(int *array, size_t left, size_t right)
{
    // Границы включительные. Участок из одного числа уже отсортирован.
    if (left >= right)
    {
        return;
    }

    // После разбиения числа в левой части <= pivot, а в правой >= pivot.
    // Теперь таким же способом сортируем каждую часть.
    size_t middle = partition(array, left, right);
    quick_sort(array, left, middle);
    quick_sort(array, middle + 1, right);
}

int *sort(int *array, size_t n)
{
    // Проверяем длину до вычисления n - 1. При n == 0 это важно,
    // потому что беззнаковый size_t вместо -1 дал бы большое число.
    if (n > 1)
    {
        quick_sort(array, 0, n - 1);
    }

    return array;
}
