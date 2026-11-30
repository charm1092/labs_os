#include "contracts.h"
#include "command.h"

#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

struct Library
{
    void *handle;
    PiFunc pi;
    SortFunc sort;
};

static int load_library(const char *path, struct Library *library)
{
    void *handle = dlopen(path, RTLD_NOW);
    if (handle == NULL)
    {
        fprintf(stderr, "%s\n", dlerror());
        return 0;
    }

    dlerror();
    PiFunc calculate_pi = (PiFunc)dlsym(handle, "pi");
    const char *error = dlerror();
    if (error != NULL)
    {
        fprintf(stderr, "%s\n", error);
        dlclose(handle);
        return 0;
    }

    SortFunc sort_array = (SortFunc)dlsym(handle, "sort");
    error = dlerror();
    if (error != NULL)
    {
        fprintf(stderr, "%s\n", error);
        dlclose(handle);
        return 0;
    }

    library->handle = handle;
    library->pi = calculate_pi;
    library->sort = sort_array;
    return 1;
}

int main(void)
{
    const char *paths[] = {"./libvariant1.so", "./libvariant2.so"};
    int current = 0;
    struct Library library;
    if (!load_library(paths[current], &library))
    {
        return 1;
    }

    int status = 0;
    while (1)
    {
        struct Command command;
        int code = read_command(&command);
        if (code == INPUT_END)
        {
            break;
        }
        if (code == INPUT_FAILURE)
        {
            status = 1;
            break;
        }
        if (code == INPUT_EMPTY)
        {
            continue;
        }

        if (code == 0)
        {
            int next = 1 - current;
            struct Library next_library;

            if (load_library(paths[next], &next_library))
            {
                dlclose(library.handle);
                library = next_library;
                current = next;
                printf("Реализация %d\n", current + 1);
            }
        }
        else if (code == 1)
        {
            float result = library.pi(command.k);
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
            int *result = library.sort(command.array, command.n);
            print_array(result, command.n);
            free(command.array);
        }
        else
        {
            fprintf(stderr, "Введите 0, 1 k или 2 n и затем n чисел.\n");
        }
    }

    dlclose(library.handle);
    return status;
}
