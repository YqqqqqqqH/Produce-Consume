/* buffer.c - Ring buffer stub implementations. */

#include "buffer.h"
#include <stdlib.h>

int ring_buffer_init(ring_buffer_t *buf, int capacity)
{
    buf->items = malloc((size_t)capacity * sizeof(void *));
    if (buf->items == NULL)
    {
        return -1;
    }

    buf->capacity = capacity;
    buf->head = 0;
    buf->tail = 0;
    atomic_init(&buf->count, 0);
    return 0;
}

int ring_buffer_put(ring_buffer_t *buf, void *item)
{
    if (atomic_load(&buf->count) == buf->capacity)
    {
        return -1;
    }

    buf->items[buf->head] = item;
    buf->head = (buf->head + 1) % buf->capacity;
    atomic_fetch_add(&buf->count, 1);
    return 0;
}

int ring_buffer_get(ring_buffer_t *buf, void **out)
{
    if (atomic_load(&buf->count) == 0)
    {
        return -1;
    }

    *out = buf->items[buf->tail];
    buf->tail = (buf->tail + 1) % buf->capacity;
    atomic_fetch_add(&buf->count, -1);
    return 0;
}

void ring_buffer_destroy(ring_buffer_t *buf)
{
    free(buf->items);
    buf->items = NULL;
}
