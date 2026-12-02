#include "common.h"

#include <stddef.h>

int main(void)
{
    const struct contracts functions = {prime_count, pi};
    return run_cli(&functions, NULL, NULL);
}
