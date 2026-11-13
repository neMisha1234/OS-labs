#ifndef SHARED_H
#define SHARED_H

#include <stddef.h>

#define BUFFER_SIZE 256
#define NAME_SIZE 80

struct shared_data {
    size_t length;
    int finished;
    char buffer[BUFFER_SIZE + 1]; /* Место для перевода строки. */
};

#endif
