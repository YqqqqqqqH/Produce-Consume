#ifndef SRC_CORE_BUFFER_H
#define SRC_CORE_BUFFER_H

#include <stdatomic.h>

typedef struct
{
    void **items;
    int capacity;
    int head;
    int tail;
    _Atomic int count;
} ring_buffer_t;

int ring_buffer_init(ring_buffer_t *buf, int capacity);
int ring_buffer_put(ring_buffer_t *buf, void *item);
int ring_buffer_get(ring_buffer_t *buf, void **out);
void ring_buffer_destroy(ring_buffer_t *buf);

#endif
