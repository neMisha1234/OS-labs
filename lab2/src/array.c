#include "array.h"
#include <stdlib.h>
#include <stdio.h>

int array_init(Array *arr, size_t size) {
    if (arr == NULL || size == 0) return 0;
    
    arr->size = size;
    arr->data = (int*)malloc(size * sizeof(int));
    
    return arr->data != NULL;
}

void array_fill_random(Array *arr, int min_val, int max_val) {
    if (arr == NULL || arr->data == NULL) return;
    
    for (size_t i = 0; i < arr->size; i++) {
        arr->data[i] = min_val + rand() % (max_val - min_val + 1);
    }
}

void array_free(Array *arr) {
    if (arr != NULL) {
        free(arr->data);
        arr->data = NULL;
        arr->size = 0;
    }
}

void array_find_min_max(const Array *arr, int *out_min, int *out_max) {
    if (arr == NULL || arr->size == 0 || arr->data == NULL) return;

    int current_min = arr->data[0];
    int current_max = arr->data[0];

    for (size_t i = 1; i < arr->size; i++) {
        if (arr->data[i] < current_min) {
            current_min = arr->data[i];
        }
        if (arr->data[i] > current_max) {
            current_max = arr->data[i];
        }
    }

    if (out_min) {*out_min = current_min;}
    if (out_max) {*out_max = current_max;}
}