#include "allocator.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

enum { PAGE = 4096, BYTES = 4 * PAGE, COUNT = BYTES / 128 };

static void check(AllocatorInit init, int merges)
{
    unsigned char *arena = mmap(NULL, BYTES, PROT_READ | PROT_WRITE,
                                MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(arena != MAP_FAILED);
    Allocator a;
    assert(init(&a, arena, BYTES, PAGE));
    assert(!a.alloc(a.state, 0));
    assert(!a.alloc(a.state, SIZE_MAX));
    a.release(a.state, NULL);

    /* A large block must survive a release and be reusable. */
    void *large = a.alloc(a.state, 8191);
    assert(large);
    a.release(a.state, large);
    large = a.alloc(a.state, 8192);
    assert(large);
    a.release(a.state, large);
    a.destroy(a.state);
    assert(init(&a, arena, BYTES, PAGE));

    unsigned char *blocks[COUNT];
    for (size_t i = 0; i < COUNT; ++i) {
        blocks[i] = a.alloc(a.state, 127);
        assert(blocks[i] && (uintptr_t)blocks[i] % _Alignof(max_align_t) == 0);
        assert((uintptr_t)blocks[i] >= (uintptr_t)arena);
        assert((uintptr_t)blocks[i] <= (uintptr_t)arena + BYTES - 127);
        memset(blocks[i], (int)i, 127);
    }
    assert(!a.alloc(a.state, 1));
    for (size_t i = 0; i < COUNT; ++i)
        for (size_t j = 0; j < 127; ++j)
            assert(blocks[i][j] == i);
    for (size_t i = 0; i < COUNT; i += 2)
        a.release(a.state, blocks[i]);
    /* Half the arena is free, but every other block is still live. */
    assert(!a.alloc(a.state, 256));
    unsigned char *reused = a.alloc(a.state, 128);
    assert(reused);
    memset(reused, 0xff, 128);
    a.release(a.state, reused);
    for (size_t i = 1; i < COUNT; i += 2)
        assert(blocks[i][0] == i && blocks[i][126] == i);
    for (size_t i = 1; i < COUNT; i += 2)
        a.release(a.state, blocks[i]);
    large = a.alloc(a.state, BYTES);
    assert((large != NULL) == merges);
    a.release(a.state, large);
    a.destroy(a.state);
    assert(munmap(arena, BYTES) == 0);
}

int main(void)
{
    check(classes_init, 0);
    check(buddy_init, 1);
    puts("allocator checks passed");
    return 0;
}
