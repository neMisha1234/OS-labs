#include "allocator.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

static int demo(Allocator *a, size_t bytes, int expect_merge)
{
    size_t count = bytes / 128;
    void **blocks = calloc(count, sizeof(*blocks));
    if (!blocks)
        return 0;
    size_t used = 0;
    while (used < count) {
        blocks[used] = a->alloc(a->state, 128);
        if (!blocks[used])
            break;
        ++used;
    }
    printf("Выделено блоков по 128 байт: %zu из %zu\n", used, count);
    for (size_t i = 0; i < used; ++i)
        a->release(a->state, blocks[i]);
    free(blocks);
    void *large = a->alloc(a->state, bytes / 2);
    printf("После освобождения всех блоков запрос %zu байт: %s\n",
           bytes / 2, large ? "успех" : "отказ");
    int ok = used == count && (large != NULL) == expect_merge;
    a->release(a->state, large);
    return ok;
}

static int run(AllocatorInit init, const char *name, size_t bytes,
               size_t page, enum Scenario scenario, int expect_merge)
{
    void *base = mmap(NULL, bytes, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (base == MAP_FAILED) {
        perror("mmap");
        return 0;
    }
    Allocator a;
    int ok = init(&a, base, bytes, page);
    if (ok) {
        printf("\n%s | арена %zu байт\n", name, bytes);
        if (scenario == DEMO)
            ok = demo(&a, bytes, expect_merge);
        else if (scenario == CAPACITY)
            ok = capacity(&a, bytes);
        else
            ok = benchmark(&a, bytes, scenario);
        a.destroy(a.state);
    } else {
        fprintf(stderr, "Ошибка инициализации аллокатора %s\n", name);
    }
    if (munmap(base, bytes) != 0) {
        perror("munmap");
        return 0;
    }
    return ok;
}

int main(int argc, char **argv)
{
    if (argc != 2 || (strcmp(argv[1], "demo") && strcmp(argv[1], "bench"))) {
        fprintf(stderr, "Запуск: %s demo | bench\n", argv[0]);
        return EXIT_FAILURE;
    }
    long system_page = sysconf(_SC_PAGESIZE);
    if (system_page <= 0 || system_page > 4 * 1024 * 1024)
        return EXIT_FAILURE;
    size_t page = (size_t)system_page;
    int demo_mode = strcmp(argv[1], "demo") == 0;
    size_t bytes = demo_mode ? 4 * page : 4 * 1024 * 1024;
    int ok = 1;
    for (int scenario = demo_mode ? DEMO : FIXED_FORWARD;
         scenario <= (demo_mode ? DEMO : CAPACITY); ++scenario) {
        if (!run(classes_init, "Классы размеров", bytes, page, scenario, 0))
            ok = 0;
        if (!run(buddy_init, "Двойники", bytes, page, scenario, 1))
            ok = 0;
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
