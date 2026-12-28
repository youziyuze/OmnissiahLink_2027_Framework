#include "ring_buffer.h"

bsp_err_t ring_buffer_init(ring_buffer_t *rb, uint8_t *storage, uint16_t capacity)
{
    if (rb == 0 || storage == 0 || capacity < 2u) {
        return BSP_ERR_PARAM;
    }
    rb->buf = storage;
    rb->capacity = capacity;
    rb->head = 0;
    rb->tail = 0;
    return BSP_OK;
}

void ring_buffer_reset(ring_buffer_t *rb)
{
    if (rb == 0) return;
    rb->head = 0;
    rb->tail = 0;
}

uint16_t ring_buffer_available(const ring_buffer_t *rb)
{
    if (rb == 0 || rb->capacity == 0) return 0;
    return (uint16_t)((rb->head + rb->capacity - rb->tail) % rb->capacity);
}

uint16_t ring_buffer_free(const ring_buffer_t *rb)
{
    if (rb == 0 || rb->capacity <= 1u) return 0;
    return (uint16_t)(rb->capacity - 1u - ring_buffer_available(rb));
}

int ring_buffer_put(ring_buffer_t *rb, uint8_t data)
{
    uint16_t next;

    if (rb == 0 || rb->buf == 0 || rb->capacity < 2u) return 0;
    next = (uint16_t)((rb->head + 1u) % rb->capacity);
    if (next == rb->tail) return 0;       /* full */

    rb->buf[rb->head] = data;
    rb->head = next;
    return 1;
}

int ring_buffer_get(ring_buffer_t *rb, uint8_t *data)
{
    if (rb == 0 || rb->buf == 0 || data == 0 || rb->capacity < 2u) return 0;
    if (rb->head == rb->tail) return 0;   /* empty */

    *data = rb->buf[rb->tail];
    rb->tail = (uint16_t)((rb->tail + 1u) % rb->capacity);
    return 1;
}
