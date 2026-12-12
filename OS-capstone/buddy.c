#include "allocator.h"

#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define NO_BLOCK SIZE_MAX
#define ORDER_COUNT (sizeof(size_t) * CHAR_BIT)
#define MIN_BLOCK _Alignof(max_align_t)

typedef struct {
    size_t previous;
    size_t next;
} FreeLinks;

_Static_assert(sizeof(FreeLinks) <= MIN_BLOCK, "free links must fit in a minimum block");
_Static_assert(ORDER_COUNT <= SCHAR_MAX, "block order must fit in signed char");

typedef struct {
    unsigned char *base;
    size_t bytes;
    size_t max_order;
    size_t heads[ORDER_COUNT];
    /* Each block starts at one index. Zero marks an interior or unused index.
       A positive order code marks a free block, and a negative one an allocation. */
    signed char orders[];
} Buddy;

static int is_power_of_two(size_t value)
{
    return value != 0 && (value & (value - 1)) == 0;
}

static unsigned char *block_address(const Buddy *buddy, size_t index)
{
    return buddy->base + index * MIN_BLOCK;
}

static void insert_free(Buddy *buddy, size_t index, size_t order)
{
    size_t head = buddy->heads[order];
    FreeLinks links = {NO_BLOCK, head};
    memcpy(block_address(buddy, index), &links, sizeof links);
    if (head != NO_BLOCK)
        memcpy(block_address(buddy, head) + offsetof(FreeLinks, previous),
               &index, sizeof index);
    buddy->orders[index] = (signed char)(order + 1);
    buddy->heads[order] = index;
}

static void remove_free(Buddy *buddy, size_t index, size_t order)
{
    FreeLinks links;
    memcpy(&links, block_address(buddy, index), sizeof links);
    if (links.previous == NO_BLOCK)
        buddy->heads[order] = links.next;
    else
        memcpy(block_address(buddy, links.previous) + offsetof(FreeLinks, next),
               &links.next, sizeof links.next);

    if (links.next != NO_BLOCK)
        memcpy(block_address(buddy, links.next) + offsetof(FreeLinks, previous),
               &links.previous, sizeof links.previous);
    buddy->orders[index] = 0;
}

static void *buddy_alloc(void *state, size_t bytes)
{
    Buddy *buddy = state;
    if (bytes == 0 || bytes > buddy->bytes)
        return NULL;

    size_t order = 0;
    for (size_t block_size = MIN_BLOCK; block_size < bytes; block_size *= 2)
        ++order;

    size_t available = order;
    while (available <= buddy->max_order && buddy->heads[available] == NO_BLOCK)
        ++available;
    if (available > buddy->max_order)
        return NULL;

    size_t index = buddy->heads[available];
    remove_free(buddy, index, available);
    while (available > order) {
        --available;
        size_t right = index + ((size_t)1 << available);
        insert_free(buddy, right, available);
    }
    buddy->orders[index] = (signed char)(-(int)(order + 1));
    return block_address(buddy, index);
}

static void buddy_release(void *state, void *ptr)
{
    Buddy *buddy = state;
    uintptr_t address = (uintptr_t)ptr;
    uintptr_t base = (uintptr_t)buddy->base;
    if (ptr == NULL || address < base || address - base >= buddy->bytes)
        return;

    size_t offset = (size_t)(address - base);
    if (offset % MIN_BLOCK != 0)
        return;

    size_t index = offset / MIN_BLOCK;
    int order_code = buddy->orders[index];
    if (order_code >= 0)
        return;

    size_t order = (size_t)(-order_code - 1);
    buddy->orders[index] = 0;
    while (order < buddy->max_order) {
        size_t partner = index ^ ((size_t)1 << order);
        if (buddy->orders[partner] != (signed char)(order + 1))
            break;

        remove_free(buddy, partner, order);
        if (partner < index)
            index = partner;
        ++order;
    }
    insert_free(buddy, index, order);
}

int buddy_init(Allocator *out, void *base, size_t bytes, size_t page)
{
    if (out == NULL || base == NULL || !is_power_of_two(bytes) ||
        !is_power_of_two(page) || bytes < page || bytes < MIN_BLOCK ||
        (uintptr_t)base % MIN_BLOCK != 0)
        return 0;

    size_t blocks = bytes / MIN_BLOCK;
    if (blocks > SIZE_MAX - sizeof(Buddy))
        return 0;

    size_t metadata_bytes = sizeof(Buddy) + blocks;
    Buddy *buddy = calloc(1, metadata_bytes);
    if (buddy == NULL)
        return 0;

    buddy->base = base;
    buddy->bytes = bytes;
    for (size_t count = blocks; count > 1; count /= 2)
        ++buddy->max_order;
    for (size_t order = 0; order <= buddy->max_order; ++order)
        buddy->heads[order] = NO_BLOCK;
    insert_free(buddy, 0, buddy->max_order);

    *out = (Allocator){buddy, buddy_alloc, buddy_release, free, metadata_bytes};
    return 1;
}
