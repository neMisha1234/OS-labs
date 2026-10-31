#include <stdio.h>

#ifndef ARRAY_H
#define ARRAY_H

typedef struct Array {
    int *data;
    size_t size;
} Array;

int array_init(Array *arr, size_t size);

void array_fill_random(Array *arr, int min_val, int max_val);

void array_free(Array *arr);

void array_find_min_max(const Array *arr, int *out_min, int *out_max);

#endif 