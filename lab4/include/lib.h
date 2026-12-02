#ifndef LAB4_LIB_H
#define LAB4_LIB_H

typedef int PrimeCount(int a, int b);
typedef float Pi(int k);

/* On error, prime_count returns -1 and pi returns NAN. */
PrimeCount prime_count;
Pi pi;

struct contracts {
    PrimeCount *prime_count;
    Pi *pi;
};

#endif
