#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* Power-of-2 capacity enforced at init for efficient masking */
#define RB_MAX_CAPACITY 4096

typedef struct {
    uint8_t  *buf;
    uint32_t  head;   /* write index */
    uint32_t  tail;   /* read  index */
    uint32_t  mask;   /* capacity - 1  (capacity must be power of 2) */
    uint32_t  capacity;
} RingBuffer;

/* Returns 0 on success, -1 if capacity is not power-of-2 or buf is NULL */
int  rb_init(RingBuffer *rb, uint8_t *buf, uint32_t capacity);

bool rb_is_empty(const RingBuffer *rb);
bool rb_is_full(const RingBuffer *rb);
uint32_t rb_used(const RingBuffer *rb);
uint32_t rb_free(const RingBuffer *rb);

/* Single-byte ops */
int  rb_put(RingBuffer *rb, uint8_t byte);     /* -1 if full  */
int  rb_get(RingBuffer *rb, uint8_t *byte);    /* -1 if empty */

/* Bulk ops — return bytes actually written/read */
uint32_t rb_write(RingBuffer *rb, const uint8_t *src, uint32_t len);
uint32_t rb_read (RingBuffer *rb, uint8_t *dst, uint32_t len);

void rb_flush(RingBuffer *rb);

#endif /* RING_BUFFER_H */
