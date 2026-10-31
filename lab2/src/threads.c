#include "threads.h"
#include "array.h"
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

// Функция потока
static void* thread_worker(void *_args) {
    ThreadArgs *task = (ThreadArgs *)_args;

    if (task == NULL || task->arr == NULL || task->arr->data == NULL) {
        return NULL;
    }

    if (task->start < task->end) {
        int l_min = task->arr->data[task->start];
        int l_max = task->arr->data[task->start];

        for (size_t i = task->start + 1; i < task->end; i++) {
            int val = task->arr->data[i];
            if (val < l_min) l_min = val;
            if (val > l_max) l_max = val;
        }

        task->local_min = l_min;
        task->local_max = l_max;
    }

    return NULL;
}

void array_find_min_max_parallel(const Array *arr, size_t num_threads, size_t max_active, int *out_min, int *out_max) {
    if (arr == NULL || arr->size == 0 || num_threads == 0) return;

    if (num_threads > arr->size) {
        num_threads = arr->size;
    }

    if (max_active == 0 || max_active > num_threads) {
        max_active = num_threads;
    }

    ThreadArgs *tasks = malloc(num_threads * sizeof(ThreadArgs));

    size_t chunk_size = arr->size / num_threads;
    size_t remainder = arr->size % num_threads;
    size_t current_start = 0;

    for (size_t i = 0; i < num_threads; i++) {
        size_t current_chunk = chunk_size + (i < remainder ? 1 : 0);
        
        tasks[i] = (ThreadArgs){
            .arr = arr,
            .start = current_start,
            .end = current_start + current_chunk,
            .local_min = 0,
            .local_max = 0
        };
        
        current_start = tasks[i].end;
    }

    for (size_t i = 0; i < num_threads; i += max_active) {
        size_t current_batch_size = max_active;
        if (i + current_batch_size > num_threads) {
            current_batch_size = num_threads - i;
        }

        pthread_t *batch_threads = malloc(current_batch_size * sizeof(pthread_t));

        for (size_t j = 0; j < current_batch_size; j++) {
            size_t task_idx = i + j;
            pthread_create(&batch_threads[j], NULL, thread_worker, &tasks[task_idx]);
        }

        for (size_t j = 0; j < current_batch_size; j++) {
            pthread_join(batch_threads[j], NULL);
        }

        free(batch_threads);
    }

    int global_min = tasks[0].local_min;
    int global_max = tasks[0].local_max;

    for (size_t i = 1; i < num_threads; i++) {
        if (tasks[i].local_min < global_min) global_min = tasks[i].local_min;
        if (tasks[i].local_max > global_max) global_max = tasks[i].local_max;
    }

    if (out_min) *out_min = global_min;
    if (out_max) *out_max = global_max;

    free(tasks);
}