#ifndef LAB4_COMMON_H
#define LAB4_COMMON_H

#include "lib.h"

void write_text(int fd, const char *text);

int run_cli(const struct contracts *functions,
            void (*switch_implementation)(void *), void *context);

#endif
