#include "allocator.h"

#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum { CLASS_COUNT = sizeof(size_t) * CHAR_BIT };

typedef struct {
    unsigned char *base;
    size_t bytes;
    size_t page;
    size_t minimum;
    size_t minimum_order;
    size_t used_pages;
    void *free_lists[CLASS_COUNT];
    /* Each dedicated page or large run starts with its order plus one. */
    unsigned char page_marks[];
} SizeClasses;

_Static_assert(CLASS_COUNT <= UCHAR_MAX, "class order must fit in a page mark");

static int is_power_of_two(size_t value)
{
    return value != 0 && (value & (value - 1)) == 0;
}

static void push_free(SizeClasses *classes, size_t order, void *block)
{
    memcpy(block, &classes->free_lists[order], sizeof(void *));
    classes->free_lists[order] = block;
}

static void *classes_alloc(void *state, size_t size)
{
    SizeClasses *classes = state;
    if (size == 0 || size > classes->bytes)
        return NULL;

    size_t block_size = classes->minimum;
    size_t order = classes->minimum_order;
    while (block_size < size) {
        block_size *= 2;
        ++order;
    }

    void *block = classes->free_lists[order];
    if (block != NULL) {
        memcpy(&classes->free_lists[order], block, sizeof(void *));
        return block;
    }

    size_t pages_needed = block_size <= classes->page ? 1 : block_size / classes->page;
    if (pages_needed > classes->bytes / classes->page - classes->used_pages)
        return NULL;

    unsigned char *page = classes->base + classes->used_pages * classes->page;
    classes->page_marks[classes->used_pages] = (unsigned char)(order + 1);
    classes->used_pages += pages_needed;

    for (size_t offset = classes->page; offset > block_size;) {
        offset -= block_size;
        push_free(classes, order, page + offset);
    }
    return page;
}

static void classes_release(void *state, void *block)
{
    if (block == NULL)
        return;

    SizeClasses *classes = state;
    uintptr_t address = (uintptr_t)block;
    uintptr_t base = (uintptr_t)classes->base;
    if (address < base || address - base >= classes->bytes)
        return;

    size_t offset = (size_t)(address - base);
    unsigned char mark = classes->page_marks[offset / classes->page];
    if (mark == 0)
        return;

    size_t order = mark - 1;
    size_t block_size = (size_t)1 << order;
    size_t offset_in_page = offset % classes->page;
    if (offset_in_page % block_size != 0)
        return;

    push_free(classes, order, block);
}

int classes_init(Allocator *out, void *base, size_t bytes, size_t page)
{
    if (out == NULL || base == NULL || !is_power_of_two(bytes) ||
        !is_power_of_two(page) || bytes < page || page < sizeof(void *) ||
        page < _Alignof(max_align_t) || (uintptr_t)base % _Alignof(max_align_t) != 0)
        return 0;

    size_t page_count = bytes / page;
    if (page_count > SIZE_MAX - sizeof(SizeClasses))
        return 0;

    size_t metadata_bytes = sizeof(SizeClasses) + page_count;
    SizeClasses *classes = malloc(metadata_bytes);
    if (classes == NULL)
        return 0;

    size_t minimum = 1;
    size_t minimum_order = 0;
    while (minimum < sizeof(void *) || minimum < _Alignof(max_align_t)) {
        minimum *= 2;
        ++minimum_order;
    }

    *classes = (SizeClasses){
        .base = base,
        .bytes = bytes,
        .page = page,
        .minimum = minimum,
        .minimum_order = minimum_order,
    };
    memset(classes->page_marks, 0, page_count);

    *out = (Allocator){
        .state = classes,
        .alloc = classes_alloc,
        .release = classes_release,
        .destroy = free,
        .metadata_bytes = metadata_bytes,
    };
    return 1;
}
