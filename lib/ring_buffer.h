/**
 * @file ring_buffer.h
 * @brief Single-producer / single-consumer byte FIFO, safe between one ISR and the main loop.
 *
 * Capacity must be a power of two. Indices are 8-bit, so the producer and the consumer
 * each update their own index with a single (atomic on AVR) byte write.
 */
#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t *data;
    uint8_t mask;              /* capacity - 1 */
    volatile uint8_t head;     /* written by the producer */
    volatile uint8_t tail;     /* written by the consumer */
    volatile uint8_t dropped;  /* bytes lost because the buffer was full (saturates at 255) */
} ring_buffer_t;

/** @return false if capacity is not a power of two between 2 and 128. */
bool ring_init(ring_buffer_t *rb, uint8_t *storage, uint8_t capacity);
bool ring_put(ring_buffer_t *rb, uint8_t byte);
bool ring_get(ring_buffer_t *rb, uint8_t *byte);
uint8_t ring_count(const ring_buffer_t *rb);
bool ring_is_empty(const ring_buffer_t *rb);

#endif /* RING_BUFFER_H */
