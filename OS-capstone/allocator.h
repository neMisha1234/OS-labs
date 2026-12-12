#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>

typedef struct {
    void *state;
    void *(*alloc)(void *, size_t);
    void (*release)(void *, void *);
    void (*destroy)(void *);
    size_t metadata_bytes;
} Allocator;

/* The caller owns the arena. Destroy releases only external metadata. */
typedef int (*AllocatorInit)(Allocator *, void *, size_t, size_t);
int classes_init(Allocator *out, void *base, size_t bytes, size_t page);
int buddy_init(Allocator *out, void *base, size_t bytes, size_t page);
enum Scenario { DEMO = -1, FIXED_FORWARD, FIXED_REVERSE, MIXED_FORWARD, MIXED_REVERSE, CAPACITY };
int benchmark(Allocator *allocator, size_t arena_bytes, int scenario);
int capacity(Allocator *allocator, size_t arena_bytes);

#endif
