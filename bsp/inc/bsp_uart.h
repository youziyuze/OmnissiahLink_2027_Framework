#ifndef BSP_UART_H
#define BSP_UART_H

#include <stdint.h>
#include "bsp_err.h"
#include "ring_buffer.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct bsp_uart bsp_uart_t;
typedef void (*bsp_uart_rx_cb_t)(bsp_uart_t *uart, uint8_t byte, void *user);
typedef void (*bsp_uart_tx_cb_t)(bsp_uart_t *uart, bsp_err_t result, void *user);

/*
 * UART 实例。支持：
 *   1) 阻塞发送/接收：bsp_uart_send_blocking / bsp_uart_recv_blocking
 *   2) 中断接收：bsp_uart_start_it + 内部环形缓冲
 * 句柄以 void * 保存，头文件不暴露 HAL 类型。
 */
struct bsp_uart {
    void *handle;
    ring_buffer_t rx_ring;
    uint8_t *rx_storage;
    uint16_t rx_capacity;
    uint8_t rx_byte;
    uint8_t inited;
    uint8_t it_running;
    bsp_uart_rx_cb_t rx_cb;
    bsp_uart_tx_cb_t tx_cb;
    void *user;
    void *tx_user;
    volatile uint8_t tx_busy;
    volatile bsp_err_t last_error;
};

bsp_err_t bsp_uart_init(bsp_uart_t *uart, void *handle,
                        uint8_t *rx_storage, uint16_t rx_capacity);
bsp_err_t bsp_uart_send_blocking(bsp_uart_t *uart, const uint8_t *data,
                                 uint32_t len, uint32_t timeout_ms);
bsp_err_t bsp_uart_send_it(bsp_uart_t *uart, const uint8_t *data,
                           uint32_t len);
bsp_err_t bsp_uart_abort_tx(bsp_uart_t *uart);
uint8_t bsp_uart_tx_busy(const bsp_uart_t *uart);
bsp_err_t bsp_uart_recv_blocking(bsp_uart_t *uart, uint8_t *data,
                                 uint32_t len, uint32_t timeout_ms);
bsp_err_t bsp_uart_start_it(bsp_uart_t *uart);
bsp_err_t bsp_uart_stop_it(bsp_uart_t *uart);
uint16_t bsp_uart_available(const bsp_uart_t *uart);
bsp_err_t bsp_uart_read(bsp_uart_t *uart, uint8_t *data);
void bsp_uart_flush(bsp_uart_t *uart);
void bsp_uart_set_rx_callback(bsp_uart_t *uart, bsp_uart_rx_cb_t cb, void *user);
void bsp_uart_set_tx_callback(bsp_uart_t *uart, bsp_uart_tx_cb_t cb, void *user);
bsp_err_t bsp_uart_get_last_error(const bsp_uart_t *uart);
void bsp_uart_clear_error(bsp_uart_t *uart);

#ifdef __cplusplus
}
#endif

#endif
