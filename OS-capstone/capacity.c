#include "allocator.h"

#include <stdio.h>
#include <stdlib.h>

enum {
    SMALL_REQUEST = 100,
    SMALL_BLOCK = 128,
    LARGE_REQUEST = 7000,
    LARGE_BLOCK = 8192
};

static void release_blocks(Allocator *a, void **blocks, size_t count)
{
    for (size_t i = 0; i < count; ++i)
        a->release(a->state, blocks[i]);
}

int capacity(Allocator *a, size_t arena_bytes)
{
    size_t small_target = arena_bytes / 2 / SMALL_BLOCK;
    size_t large_limit = arena_bytes / LARGE_BLOCK;
    if (small_target < 2 || large_limit == 0)
        return 0;

    void **blocks = calloc(small_target + large_limit, sizeof(*blocks));
    if (blocks == NULL) {
        fputs("capacity: could not allocate the pointer table\n", stderr);
        return 0;
    }

    size_t small_count = 0;
    for (; small_count < small_target; ++small_count) {
        void *block = a->alloc(a->state, SMALL_REQUEST);
        if (block == NULL)
            break;
        blocks[small_count] = block;
    }
    printf("capacity fill: request=%d successes=%zu target=%zu\n",
           SMALL_REQUEST, small_count, small_target);
    if (small_count != small_target) {
        release_blocks(a, blocks, small_count);
        free(blocks);
        return 0;
    }

    size_t retained = small_count / 2;
    release_blocks(a, blocks + retained, small_count - retained);
    printf("capacity release: released=%zu retained=%zu\n",
           small_count - retained, retained);

    void **large_blocks = blocks + small_target;
    size_t large_count = 0;
    void *block = a->alloc(a->state, LARGE_REQUEST);
    while (block != NULL && large_count < large_limit) {
        large_blocks[large_count++] = block;
        block = a->alloc(a->state, LARGE_REQUEST);
    }

    int exhausted = block == NULL;
    if (exhausted) {
        size_t requested = retained * SMALL_REQUEST + large_count * LARGE_REQUEST;
        size_t rounded = retained * SMALL_BLOCK + large_count * LARGE_BLOCK;
        printf("capacity exhaustion: request=%d successes=%zu\n",
               LARGE_REQUEST, large_count);
        printf("  live_requested=%zu live_rounded=%zu arena=%zu metadata=%zu "
               "requested/arena=%.2f%% rounded/arena=%.2f%%\n",
               requested, rounded, arena_bytes, a->metadata_bytes,
               100.0 * (double)requested / (double)arena_bytes,
               100.0 * (double)rounded / (double)arena_bytes);
    } else {
        a->release(a->state, block);
        fputs("capacity: allocations exceeded the arena size\n", stderr);
    }

    release_blocks(a, large_blocks, large_count);
    release_blocks(a, blocks, retained);
    free(blocks);
    return exhausted;
}
