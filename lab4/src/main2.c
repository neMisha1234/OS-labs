#include "common.h"

#include <dlfcn.h>
#include <stdbool.h>
#include <unistd.h>
#include <stdlib.h>

static const char *const paths[] = {"./libimpl1.so", "./libimpl2.so"};

struct library {
    void *handle;
    struct contracts functions;
    size_t index;
};

static void *load_symbol(void *handle, const char *path, const char *name)
{
    dlerror();
    void *symbol = dlsym(handle, name);
    const char *error = dlerror();
    if (error != NULL || symbol == NULL) {
        write_text(STDERR_FILENO, path);
        write_text(STDERR_FILENO, ": ");
        write_text(STDERR_FILENO, name);
        write_text(STDERR_FILENO, " — функция недоступна\n");
        return NULL;
    }

    return symbol;
}

static bool load_library(struct library *library, size_t index)
{
    const char *path = paths[index];
    void *handle = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (handle == NULL) {
        write_text(STDERR_FILENO, dlerror());
        write_text(STDERR_FILENO, "\n");
        return false;
    }

    PrimeCount *count = (PrimeCount *)load_symbol(handle, path, "prime_count");
    Pi *approximate_pi = (Pi *)load_symbol(handle, path, "pi");
    if (count == NULL || approximate_pi == NULL) {
        dlclose(handle);
        return false;
    }

    *library = (struct library){
        .handle = handle,
        .functions = {count, approximate_pi},
        .index = index,
    };
    return true;
}

static void switch_library(void *context)
{
    struct library *current = context;
    struct library replacement;
    if (load_library(&replacement, 1 - current->index)) {
        void *previous = current->handle;
        *current = replacement;
        dlclose(previous);
        write_text(STDERR_FILENO, current->index == 0 ? "Реализация 1\n" : "Реализация 2\n");
    }
}

int main(void)
{
    struct library current;
    if (!load_library(&current, 0)) {
        return EXIT_FAILURE;
    }

    int status = run_cli(&current.functions, switch_library, &current);
    dlclose(current.handle);
    return status;
}
