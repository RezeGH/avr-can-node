#include "ring_buffer.h"

#include <stddef.h>

bool ring_init(ring_buffer_t *rb, uint8_t *storage, uint8_t capacity)
{
    if (rb == NULL || storage == NULL || capacity < 2u || capacity > 128u ||
        (capacity & (uint8_t)(capacity - 1u)) != 0u) {
        return false;
    }
    rb->data = storage;
    rb->mask = (uint8_t)(capacity - 1u);
    rb->head = 0u;
    rb->tail = 0u;
    rb->dropped = 0u;
    return true;
}

uint8_t ring_count(const ring_buffer_t *rb)
{
    /* Free-running 8-bit indices: the difference is exact as long as capacity <= 128. */
    return (uint8_t)(rb->head - rb->tail);
}

bool ring_is_empty(const ring_buffer_t *rb)
{
    return rb->head == rb->tail;
}

bool ring_put(ring_buffer_t *rb, uint8_t byte)
{
    if (ring_count(rb) > rb->mask) {          /* full: count == capacity */
        if (rb->dropped < 255u) {
            rb->dropped++;
        }
        return false;
    }
    rb->data[rb->head & rb->mask] = byte;
    rb->head = (uint8_t)(rb->head + 1u);      /* publish after the data is written */
    return true;
}

bool ring_get(ring_buffer_t *rb, uint8_t *byte)
{
    if (ring_is_empty(rb)) {
        return false;
    }
    *byte = rb->data[rb->tail & rb->mask];
    rb->tail = (uint8_t)(rb->tail + 1u);
    return true;
}
