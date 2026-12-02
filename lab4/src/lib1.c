#include "lib.h"

#include <math.h>
#include <stdint.h>

int prime_count(int a, int b)
{
    if (a < 1 || b < a) {
        return -1;
    }

    int count = 0;
    for (int64_t number = a < 2 ? 2 : a; number <= b; ++number) {
        int divisor = 2;
        while (divisor < number && number % divisor != 0) {
            ++divisor;
        }
        if (divisor == number) {
            ++count;
        }
    }

    return count;
}

float pi(int k)
{
    if (k < 1) {
        return NAN;
    }

    double sum = 0.0;
    double sign = 1.0;
    for (int term = 0; term < k; ++term) {
        sum += sign / (2.0 * term + 1.0);
        sign = -sign;
    }

    return (float)(4.0 * sum);
}
