#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <time.h>
#include <unistd.h>

#include "array.h"
#include "threads.h"

static double get_time_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1000000.0;
}

static int read_number(const char *text) {
    char *end;
    long value = strtol(text, &end, 10);
    if (*end != '\0' || value <= 0 || value > INT_MAX) {
        return 0;
    }
    return (int)value;
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Запуск: %s размер --threads число\n", argv[0]);
        printf("Серия:  %s размер --experiments\n", argv[0]);
        return 1;
    }

    int size = read_number(argv[1]);
    int threads = 0;
    int experiments = 0;

    if (argc == 3 && strcmp(argv[2], "--experiments") == 0) {
        experiments = 1;
    } else if (argc == 4 && strcmp(argv[2], "--threads") == 0) {
        threads = read_number(argv[3]);
    } else {
        printf("Ошибка в аргументах запуска.\n");
        return 1;
    }

    long cores = sysconf(_SC_NPROCESSORS_ONLN);

    int variants[8] = {threads};
    int count = 1;
    if (experiments) {
        if (cores < 5) {
            printf("Кол-во ядер > 4.\n");
            return 1;
        }
        variants[0] = 1;
        variants[1] = 2;
        variants[2] = cores / 2;
        if (variants[2] < 3) {
            variants[2] = 3;
        }
        variants[3] = cores - 1;
        variants[4] = cores;
        variants[5] = cores * 2;
        variants[6] = cores * 16;
        variants[7] = cores * 128;
        count = 8;
    }

    Array arr;
    if (!array_init(&arr, size)) {
        printf("Ошибка создания массива.\n");
        return 1;
    }

    srand(42);
    array_fill_random(&arr, -1000000, 1000000);

    printf("PID: %ld, элементов: %d, логических ядер: %ld\n", (long)getpid(), size, cores);
    fflush(stdout);

    const int repeats = 5;
    int seq_min = 0, seq_max = 0;
    double seq_time = 0;
    for (int r = 0; r < repeats; r++) {
        double start = get_time_ms();
        array_find_min_max(&arr, &seq_min, &seq_max);
        seq_time += get_time_ms() - start;
    }
    seq_time /= repeats;
    printf("Последовательно: %.6f мс, min = %d, max = %d\n", seq_time, seq_min, seq_max);
    printf("Потоки | Время, мс | Ускорение | Эффективность\n");

    for (int i = 0; i < count; i++) {
        int p = variants[i];
        if (p > size) {
            p = size;
        }
        double par_time = 0;
        for (int r = 0; r < repeats; r++) {
            int par_min = 0, par_max = 0;
            double start = get_time_ms();
            array_find_min_max_parallel(&arr, p, p, &par_min, &par_max);
            par_time += get_time_ms() - start;

            if (par_min != seq_min || par_max != seq_max) {
                printf("Ошибка: результаты последовательной и параллельной версий различаются.\n");
                array_free(&arr);
                return 1;
            }
        }
        par_time /= repeats;
        if (par_time == 0) {
            printf("%6d | Время слишком мало\n", p);
            continue;
        }
        double speedup = seq_time / par_time;
        double efficiency = speedup / p;
        printf("%6d | %9.6f | %9.6f | %.6f\n", p, par_time, speedup, efficiency);
    }

    array_free(&arr);
    return 0;
}
