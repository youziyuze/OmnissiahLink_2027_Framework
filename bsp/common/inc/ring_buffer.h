#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdint.h>
#include "bsp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 单生产者/单消费者字节环形缓冲区。
 * 约定：容量 capacity 中保留一个空位区分满/空，实际最多存 capacity-1 字节。
 */
typedef struct {
    uint8_t *buf;
    uint16_t capacity;
    volatile uint16_t head;   /* 写指针：生产者修改 */
    volatile uint16_t tail;   /* 读指针：消费者修改 */
} ring_buffer_t;

bsp_err_t ring_buffer_init(ring_buffer_t *rb, uint8_t *storage, uint16_t capacity);
void ring_buffer_reset(ring_buffer_t *rb);
uint16_t ring_buffer_available(const ring_buffer_t *rb);
uint16_t ring_buffer_free(const ring_buffer_t *rb);
int ring_buffer_put(ring_buffer_t *rb, uint8_t data);       /* 1=成功，0=满 */
int ring_buffer_get(ring_buffer_t *rb, uint8_t *data);      /* 1=成功，0=空 */

#ifdef __cplusplus
}
#endif

#endif
