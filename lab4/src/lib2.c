#include "lib.h"

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>

int prime_count(int a, int b)
{
    if (a < 1 || b < a) {
        return -1;
    }

    size_t end = (size_t)b;
    bool *composite = calloc(end + 1, sizeof(*composite));
    if (composite == NULL) {
        return -1;
    }

    for (size_t p = 2; p <= end / p; ++p) {
        if (composite[p]) {
            continue;
        }
        for (size_t multiple = p * p; multiple <= end; multiple += p) {
            composite[multiple] = true;
        }
    }

    int count = 0;
    for (size_t number = a < 2 ? 2 : (size_t)a; number <= end; ++number) {
        if (!composite[number]) {
            ++count;
        }
    }

    free(composite);
    return count;
}

float pi(int k)
{
    if (k < 1) {
        return NAN;
    }

    double product = 2.0;
    for (int term = 0; term < k; ++term) {
        double even = 2.0 * (term + 1);
        double square = even * even;
        product *= square / (square - 1.0);
    }

    return (float)product;
}
