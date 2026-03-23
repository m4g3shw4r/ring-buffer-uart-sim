#include "ring_buffer.h"
#include <stdlib.h>

/* Check power-of-2 */
static inline bool is_pow2(uint32_t n) {
    return n && !(n & (n - 1));
}

int rb_init(RingBuffer *rb, uint8_t *buf, uint32_t capacity) {
    if (!buf || !is_pow2(capacity) || capacity > RB_MAX_CAPACITY)
        return -1;
    rb->buf      = buf;
    rb->capacity = capacity;
    rb->mask     = capacity - 1;
    rb->head     = 0;
    rb->tail     = 0;
    return 0;
}

bool rb_is_empty(const RingBuffer *rb) { return rb->head == rb->tail; }
bool rb_is_full (const RingBuffer *rb) { return rb_used(rb) == rb->capacity; }

uint32_t rb_used(const RingBuffer *rb) { return rb->head - rb->tail; }
uint32_t rb_free(const RingBuffer *rb) { return rb->capacity - rb_used(rb); }

int rb_put(RingBuffer *rb, uint8_t byte) {
    if (rb_is_full(rb)) return -1;
    rb->buf[rb->head++ & rb->mask] = byte;
    return 0;
}

int rb_get(RingBuffer *rb, uint8_t *byte) {
    if (rb_is_empty(rb)) return -1;
    *byte = rb->buf[rb->tail++ & rb->mask];
    return 0;
}

uint32_t rb_write(RingBuffer *rb, const uint8_t *src, uint32_t len) {
    uint32_t space = rb_free(rb);
    if (len > space) len = space;
    for (uint32_t i = 0; i < len; i++)
        rb->buf[rb->head++ & rb->mask] = src[i];
    return len;
}

uint32_t rb_read(RingBuffer *rb, uint8_t *dst, uint32_t len) {
    uint32_t avail = rb_used(rb);
    if (len > avail) len = avail;
    for (uint32_t i = 0; i < len; i++)
        dst[i] = rb->buf[rb->tail++ & rb->mask];
    return len;
}

void rb_flush(RingBuffer *rb) { rb->head = rb->tail = 0; }
