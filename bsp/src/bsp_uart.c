#include "bsp_uart.h"
#include "board.h"

#include <stddef.h>

#define BSP_UART_MAX_INSTANCES 8u

static bsp_uart_t *s_uart_map[BSP_UART_MAX_INSTANCES];

static bsp_err_t hal_to_bsp(HAL_StatusTypeDef status)
{
    switch (status) {
    case HAL_OK:      return BSP_OK;
    case HAL_TIMEOUT: return BSP_ERR_TIMEOUT;
    case HAL_BUSY:    return BSP_ERR_BUSY;
    case HAL_ERROR:
    default:          return BSP_ERR_HAL;
    }
}

static bsp_uart_t *find_by_handle(UART_HandleTypeDef *huart)
{
    uint8_t i;
    for (i = 0; i < BSP_UART_MAX_INSTANCES; i++) {
        if (s_uart_map[i] != NULL &&
            (UART_HandleTypeDef *)s_uart_map[i]->handle == huart) {
            return s_uart_map[i];
        }
    }
    return NULL;
}

bsp_err_t bsp_uart_init(bsp_uart_t *uart, void *handle,
                        uint8_t *rx_storage, uint16_t rx_capacity)
{
    uint8_t i;

    if (uart == NULL || handle == NULL) return BSP_ERR_PARAM;
    if (rx_storage != NULL && rx_capacity < 2u) return BSP_ERR_PARAM;

    uart->handle = handle;
    uart->rx_storage = rx_storage;
    uart->rx_capacity = rx_capacity;
    uart->rx_byte = 0;
    uart->it_running = 0;
    uart->rx_cb = NULL;
    uart->tx_cb = NULL;
    uart->user = NULL;
    uart->tx_user = NULL;
    uart->tx_busy = 0;
    uart->last_error = BSP_OK;

    if (rx_storage != NULL) {
        bsp_err_t ret = ring_buffer_init(&uart->rx_ring, rx_storage, rx_capacity);
        if (ret != BSP_OK) return ret;
    }

    for (i = 0; i < BSP_UART_MAX_INSTANCES; i++) {
        if (s_uart_map[i] == NULL) {
            s_uart_map[i] = uart;
            uart->inited = 1;
            return BSP_OK;
        }
        if (s_uart_map[i] == uart) {
            uart->inited = 1;
            return BSP_OK;
        }
    }

    return BSP_ERR_NO_MEM;
}

bsp_err_t bsp_uart_send_blocking(bsp_uart_t *uart, const uint8_t *data,
                                 uint32_t len, uint32_t timeout_ms)
{
    bsp_err_t ret;

    if (uart == NULL || uart->handle == NULL || data == NULL || len == 0u) {
        return BSP_ERR_PARAM;
    }
    if (len > 0xFFFFu) return BSP_ERR_PARAM;

    ret = hal_to_bsp(HAL_UART_Transmit((UART_HandleTypeDef *)uart->handle,
                                       (uint8_t *)data,
                                       (uint16_t)len,
                                       timeout_ms));
    if (ret != BSP_OK) uart->last_error = ret;
    return ret;
}

bsp_err_t bsp_uart_send_it(bsp_uart_t *uart, const uint8_t *data,
                           uint32_t len)
{
    HAL_StatusTypeDef status;

    if (uart == NULL || uart->handle == NULL ||
        data == NULL || len == 0u) {
        return BSP_ERR_PARAM;
    }
    if (len > 0xFFFFu) return BSP_ERR_PARAM;
    if (!uart->inited) return BSP_ERR_NOT_INIT;
    if (uart->tx_busy) return BSP_ERR_BUSY;

    uart->tx_busy = 1;
    status = HAL_UART_Transmit_IT((UART_HandleTypeDef *)uart->handle,
                                  (uint8_t *)data, (uint16_t)len);
    if (status != HAL_OK) {
        uart->tx_busy = 0;
        uart->last_error = hal_to_bsp(status);
        return uart->last_error;
    }
    return BSP_OK;
}

bsp_err_t bsp_uart_abort_tx(bsp_uart_t *uart)
{
    HAL_StatusTypeDef status;

    if (uart == NULL || uart->handle == NULL) return BSP_ERR_PARAM;
    if (!uart->inited) return BSP_ERR_NOT_INIT;

    status = HAL_UART_AbortTransmit((UART_HandleTypeDef *)uart->handle);
    uart->tx_busy = 0;
    return hal_to_bsp(status);
}

uint8_t bsp_uart_tx_busy(const bsp_uart_t *uart)
{
    if (uart == NULL) return 0;
    return uart->tx_busy;
}

bsp_err_t bsp_uart_recv_blocking(bsp_uart_t *uart, uint8_t *data,
                                 uint32_t len, uint32_t timeout_ms)
{
    bsp_err_t ret;

    if (uart == NULL || uart->handle == NULL || data == NULL || len == 0u) {
        return BSP_ERR_PARAM;
    }
    if (len > 0xFFFFu) return BSP_ERR_PARAM;

    ret = hal_to_bsp(HAL_UART_Receive((UART_HandleTypeDef *)uart->handle,
                                      data,
                                      (uint16_t)len,
                                      timeout_ms));
    if (ret != BSP_OK) uart->last_error = ret;
    return ret;
}

bsp_err_t bsp_uart_start_it(bsp_uart_t *uart)
{
    bsp_err_t ret;

    if (uart == NULL || uart->handle == NULL) return BSP_ERR_PARAM;
    if (uart->rx_storage == NULL) return BSP_ERR_NOT_SUPPORTED;
    if (!uart->inited) return BSP_ERR_NOT_INIT;

    ret = hal_to_bsp(HAL_UART_Receive_IT((UART_HandleTypeDef *)uart->handle,
                                         &uart->rx_byte, 1u));
    if (ret == BSP_OK) {
        uart->it_running = 1;
    } else {
        uart->last_error = ret;
    }
    return ret;
}

bsp_err_t bsp_uart_stop_it(bsp_uart_t *uart)
{
    HAL_StatusTypeDef status;

    if (uart == NULL || uart->handle == NULL) return BSP_ERR_PARAM;
    if (!uart->inited) return BSP_ERR_NOT_INIT;

    status = HAL_UART_AbortReceive((UART_HandleTypeDef *)uart->handle);
    uart->it_running = 0;
    return hal_to_bsp(status);
}

uint16_t bsp_uart_available(const bsp_uart_t *uart)
{
    if (uart == NULL || uart->rx_storage == NULL) return 0;
    return ring_buffer_available(&uart->rx_ring);
}

bsp_err_t bsp_uart_read(bsp_uart_t *uart, uint8_t *data)
{
    if (uart == NULL || data == NULL) return BSP_ERR_PARAM;
    if (uart->rx_storage == NULL) return BSP_ERR_NOT_SUPPORTED;
    if (ring_buffer_get((ring_buffer_t *)&uart->rx_ring, data) == 0) {
        return BSP_ERR_EMPTY;
    }
    return BSP_OK;
}

void bsp_uart_flush(bsp_uart_t *uart)
{
    if (uart == NULL || uart->rx_storage == NULL) return;
    ring_buffer_reset(&uart->rx_ring);
}

void bsp_uart_set_rx_callback(bsp_uart_t *uart, bsp_uart_rx_cb_t cb, void *user)
{
    if (uart == NULL) return;
    uart->rx_cb = cb;
    uart->user = user;
}

void bsp_uart_set_tx_callback(bsp_uart_t *uart, bsp_uart_tx_cb_t cb, void *user)
{
    if (uart == NULL) return;
    uart->tx_cb = cb;
    uart->tx_user = user;
}

bsp_err_t bsp_uart_get_last_error(const bsp_uart_t *uart)
{
    if (uart == NULL) return BSP_ERR_PARAM;
    return uart->last_error;
}

void bsp_uart_clear_error(bsp_uart_t *uart)
{
    if (uart != NULL) uart->last_error = BSP_OK;
}

/* ---- HAL 中断回调：由 HAL 调用，BSP 负责分发 ---- */

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    bsp_uart_t *uart = find_by_handle(huart);

    if (uart == NULL) return;
    uart->tx_busy = 0;
    if (uart->tx_cb != NULL) {
        uart->tx_cb(uart, BSP_OK, uart->tx_user);
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    bsp_uart_t *uart = find_by_handle(huart);
    uint8_t byte;

    if (uart == NULL) return;

    byte = uart->rx_byte;

    if (uart->rx_storage != NULL) {
        if (ring_buffer_put(&uart->rx_ring, byte) == 0) {
            uart->last_error = BSP_ERR_NO_MEM;
        } else if (uart->rx_cb != NULL) {
            uart->rx_cb(uart, byte, uart->user);
        }
    }

    if (uart->it_running) {
        if (HAL_UART_Receive_IT(huart, &uart->rx_byte, 1u) != HAL_OK) {
            uart->last_error = BSP_ERR_HAL;
        }
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    bsp_uart_t *uart = find_by_handle(huart);

    if (uart == NULL) return;
    uart->last_error = BSP_ERR_HAL;

    if (uart->tx_busy) {
        uart->tx_busy = 0;
        if (uart->tx_cb != NULL) {
            uart->tx_cb(uart, BSP_ERR_HAL, uart->tx_user);
        }
    }

    if (uart->it_running) {
        (void)HAL_UART_Receive_IT(huart, &uart->rx_byte, 1u);
    }
}
