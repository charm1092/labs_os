#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <string.h>

double elapsed_ms(struct timespec start, struct timespec end)
{
    return (end.tv_sec - start.tv_sec) * 1000.0
         + (end.tv_nsec - start.tv_nsec) / 1000000.0;
}

typedef struct
{
    int begin;
    int end;
    int *result;
    int k;
    int **arrays;
} Task;

void *worker(void *arg)
{
    Task *task = arg;
    for (int i = task->begin; i < task->end; i++)
    {
        int sum = 0;
        for (int j = 0; j < task->k; j++)
        {
            sum += task->arrays[j][i];
        }
        task->result[i] = sum;
    }
    return NULL;
}

void split_array(int item, int parts, Task tasks[])
{
    int base = item / parts;
    int remainder = item % parts; // если нацело поделить не получилось то распределяем остаток по одному на первые потоки
    int begin = 0;

    for (int i = 0; i < parts; i++)
    {
        int len = base;
        if (i < remainder)
        {
            len++;
        }

        tasks[i].begin = begin;
        tasks[i].end = begin + len;

        begin = tasks[i].end;
    }
}

int main(int argc, char *argv[])
{
    int k = 0, n = 0, t = 0;
    int option;

    while ((option = getopt(argc, argv, "k:n:t:")) != -1)
    {
        if (option == '?')
        {
            return 1;
        }

        char *end;
        errno = 0;
        long value = strtol(optarg, &end, 10);

        if (errno != 0 || end == optarg || *end != '\0' ||
            value <= 0 || value > INT_MAX)
        {
            fprintf(stderr, "Ключ -%c должен быть положительным целым числом\n",
                    option);
            return 1;
        }

        switch (option)
        {
        case 'k':
            k = (int)value;
            break;
        case 'n':
            n = (int)value;
            break;
        case 't':
            t = (int)value;
            break;
        }
    }

    if (k == 0 || n == 0 || t == 0 || optind != argc)
    {
        fprintf(stderr, "Использование: %s -k K -n N -t THREADS\n", argv[0]);
        return 1;
    }

    int **arrays = malloc((size_t)k * sizeof *arrays);
    int *result = malloc((size_t)n * sizeof *result);

    for (int row = 0; row < k; row++)
    {
        arrays[row] = malloc(n * sizeof *arrays[row]);
        for (int col = 0; col < n; col++)
        {
            arrays[row][col] = 1;
        }
    }
    

    Task tasks_parall[t];
    pthread_t threads[t];

    int items = n;
    
    if (t > n && k > n)
    {
        items = k;
    }
    
    int p = t;

    if (p > items) 
    {
        p = items;
    }
    
    split_array(items, p, tasks_parall);

    int *result_seq = malloc((size_t)n * sizeof *result_seq);
    Task task_main = {.arrays = arrays, .begin = 0, .end = n, .k = k, .result = result_seq};

    struct timespec seq_start, seq_end;
    clock_gettime(CLOCK_MONOTONIC, &seq_start);
    worker(&task_main);
    clock_gettime(CLOCK_MONOTONIC, &seq_end);

    int by_arrays = items != n;
    int *partial = NULL;

    if (by_arrays) {
        partial = calloc((size_t)p, (size_t)n * sizeof *partial);
        if (partial == NULL) {
            fprintf(stderr, "Не хватило памяти для частичных сумм\n");
            return 1;
        }
    }

    for (int i = 0; i < p; i++) {
        Task *task = &tasks_parall[i];

        if (by_arrays) {
            int first = task->begin;
            task->k = task->end - first;
            task->arrays = &arrays[first];
            task->begin = 0;
            task->end = n;
            task->result = &partial[(size_t)i * n];
        } else {
            task->arrays = arrays;
            task->k = k;
            task->result = result;
        }
    }

    struct timespec par_start, par_end; 
    clock_gettime(CLOCK_MONOTONIC, &par_start);
    for (int i = 0; i < p - 1; i++)
    {
        int err = pthread_create(&threads[i], NULL, worker, &tasks_parall[i]);
        if (err != 0)
        {
            fprintf(stderr, "Не удалось создать поток %d: %s\n", i, strerror(err));

            // ждем все потоки до того на котором ошибка выскочила
            for (int j = 0; j < i; j++)
            {
                pthread_join(threads[j], NULL);
            }

            return 1;
        }
        
    }

    worker(&tasks_parall[p - 1]); // Главный поток считает последний участок

    for (int i = 0; i < p - 1; i++)
    {
        pthread_join(threads[i], NULL);
    }

    if (by_arrays) {
        for (int col = 0; col < n; col++) {
            result[col] = 0;
            for (int i = 0; i < p; i++) {
                result[col] += tasks_parall[i].result[col];
            }
        }
    }

    clock_gettime(CLOCK_MONOTONIC, &par_end);

    double seq_ms = elapsed_ms(seq_start, seq_end);
    double par_ms = elapsed_ms(par_start, par_end);
    double speedup = seq_ms / par_ms;
    double efficiency = 100.0 * speedup / p;

    printf("%d потоков | посл. %.3f мс | паралл. %.3f мс | %.3fx | %.2f%%\n",
        p, seq_ms, par_ms, speedup, efficiency);

    for (int i = 0; i < n; i++)
    {
        if (result[i] != result_seq[i])
        {
            printf("Различие в этом индексе: %d\n", i);
        }
    }

    for (int row = 0; row < k; row++)
    {
        free(arrays[row]);
    }
    free(arrays);
    free(result);
    free(result_seq);
    free(partial);
}