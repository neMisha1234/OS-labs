#ifndef THREADS_H
#define THREADS_H

#include <stddef.h>
#include "array.h"

typedef struct ThreadArgs {
    const Array *arr;
    size_t start;
    size_t end;
    int local_min;
    int local_max;
} ThreadArgs;

void array_find_min_max_parallel(const Array *arr, size_t num_threads, size_t max_active, int *out_min, int *out_max);
    

#endif