#define _POSIX_C_SOURCE 200809L
#include "allocator.h"

#include <stdio.h>
#include <time.h>

enum { BATCH = 1024, ROUNDS = 64 };

typedef struct {
    double alloc_ns, free_ns;
    size_t attempts, released, peak_live;
} Measurements;

static double elapsed_ns(struct timespec start, struct timespec end)
{
    return (double)(end.tv_sec - start.tv_sec) * 1e9
         + (double)(end.tv_nsec - start.tv_nsec);
}

static int measure_batch(Allocator *a, const size_t *requests, int reverse,
                         Measurements *m)
{
    void *blocks[BATCH], *release_order[BATCH];
    struct timespec start, end;

    if (clock_gettime(CLOCK_MONOTONIC, &start) != 0)
        return 0;
    for (size_t i = 0; i < BATCH; ++i)
        blocks[i] = a->alloc(a->state, requests[i]);
    int timed = clock_gettime(CLOCK_MONOTONIC, &end) == 0;
    if (timed)
        m->alloc_ns += elapsed_ns(start, end);

    size_t count = 0, live = 0;
    for (size_t i = 0; i < BATCH; ++i) {
        size_t index = reverse ? BATCH - 1 - i : i;
        if (blocks[index]) {
            live += requests[index];
            release_order[count++] = blocks[index];
        }
    }

    timed = timed && clock_gettime(CLOCK_MONOTONIC, &start) == 0;
    for (size_t i = 0; i < count; ++i)
        a->release(a->state, release_order[i]);
    if (!timed || clock_gettime(CLOCK_MONOTONIC, &end) != 0)
        return 0;
    m->free_ns += elapsed_ns(start, end);
    m->attempts += BATCH;
    m->released += count;
    if (live > m->peak_live)
        m->peak_live = live;
    return 1;
}

static void report(const char *phase, const Measurements *m, size_t arena_bytes,
                   size_t metadata_bytes)
{
    printf("  %s: attempts=%zu failures=%zu peak_live=%zu arena=%zu "
           "peak_live/arena=%.2f%% metadata=%zu bytes\n",
           phase, m->attempts, m->attempts - m->released, m->peak_live,
           arena_bytes, 100.0 * (double)m->peak_live / (double)arena_bytes,
           metadata_bytes);
    printf("    alloc=%.2f ns/attempt", m->alloc_ns / (double)m->attempts);
    if (m->released > 0)
        printf(" free=%.2f ns/block", m->free_ns / (double)m->released);
    putchar('\n');
}

int benchmark(Allocator *a, size_t arena_bytes, int scenario)
{
    static const size_t mixed[] = {17, 61, 100, 255, 511, 1000, 2047, 3000};
    static const char *const names[] = {
        "fixed forward", "fixed reverse", "mixed forward", "mixed reverse"
    };
    if (arena_bytes == 0 || scenario < 0 || scenario > 3)
        return 0;

    size_t requests[BATCH];
    for (size_t i = 0; i < BATCH; ++i)
        requests[i] = scenario < 2 ? 100 : mixed[i % (sizeof(mixed) / sizeof(mixed[0]))];

    Measurements first = {0}, reused = {0};
    for (int round = 0; round < ROUNDS; ++round) {
        Measurements *phase = round == 0 ? &first : &reused;
        if (!measure_batch(a, requests, scenario % 2, phase))
            return 0;
    }

    puts(names[scenario]);
    puts("  peak_live = maximum live requested bytes; metadata reported separately.");
    report("first (1 batch)", &first, arena_bytes, a->metadata_bytes);
    report("reused (63 batches)", &reused, arena_bytes, a->metadata_bytes);
    return first.attempts == first.released && reused.attempts == reused.released;
}
