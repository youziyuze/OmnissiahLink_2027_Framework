#include "bsp_spi.h"
#include "board.h"

#include <stddef.h>

#define BSP_SPI_MAX_INSTANCES 4u

static bsp_spi_t *s_spi_map[BSP_SPI_MAX_INSTANCES];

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

static bsp_spi_t *find_by_handle(SPI_HandleTypeDef *hspi)
{
    uint8_t i;
    for (i = 0; i < BSP_SPI_MAX_INSTANCES; i++) {
        if (s_spi_map[i] != NULL &&
            (SPI_HandleTypeDef *)s_spi_map[i]->handle == hspi) {
            return s_spi_map[i];
        }
    }
    return NULL;
}

bsp_err_t bsp_spi_init(bsp_spi_t *spi, void *handle)
{
    uint8_t i;

    if (spi == NULL || handle == NULL) return BSP_ERR_PARAM;

    spi->handle = handle;
    spi->busy = 0;
    spi->last_error = BSP_OK;
    spi->done_cb = NULL;
    spi->user = NULL;

    for (i = 0; i < BSP_SPI_MAX_INSTANCES; i++) {
        if (s_spi_map[i] == NULL) {
            s_spi_map[i] = spi;
            spi->inited = 1;
            return BSP_OK;
        }
        if (s_spi_map[i] == spi) {
            spi->inited = 1;
            return BSP_OK;
        }
    }
    return BSP_ERR_NO_MEM;
}

bsp_err_t bsp_spi_transfer_blocking(bsp_spi_t *spi,
                                    const uint8_t *tx, uint8_t *rx,
                                    uint16_t len, uint32_t timeout_ms)
{
    bsp_err_t ret;

    if (spi == NULL || spi->handle == NULL ||
        tx == NULL || rx == NULL || len == 0u) {
        return BSP_ERR_PARAM;
    }
    if (spi->busy) return BSP_ERR_BUSY;

    spi->busy = 1;
    ret = hal_to_bsp(HAL_SPI_TransmitReceive(
        (SPI_HandleTypeDef *)spi->handle,
        (uint8_t *)tx, rx, len, timeout_ms));
    spi->busy = 0;

    if (ret != BSP_OK) spi->last_error = ret;
    return ret;
}

bsp_err_t bsp_spi_transfer_dma(bsp_spi_t *spi,
                               const uint8_t *tx, uint8_t *rx,
                               uint16_t len)
{
    HAL_StatusTypeDef status;
    bsp_err_t ret;

    if (spi == NULL || spi->handle == NULL ||
        tx == NULL || rx == NULL || len == 0u) {
        return BSP_ERR_PARAM;
    }
    if (spi->busy) return BSP_ERR_BUSY;

    spi->busy = 1;
    status = HAL_SPI_TransmitReceive_DMA(
        (SPI_HandleTypeDef *)spi->handle,
        (uint8_t *)tx, rx, len);

    if (status != HAL_OK) {
        spi->busy = 0;
        ret = hal_to_bsp(status);
        spi->last_error = ret;
        return ret;
    }
    return BSP_OK;
}

bsp_err_t bsp_spi_abort(bsp_spi_t *spi)
{
    HAL_StatusTypeDef status;

    if (spi == NULL || spi->handle == NULL) return BSP_ERR_PARAM;
    if (!spi->busy) return BSP_OK;

    status = HAL_SPI_Abort((SPI_HandleTypeDef *)spi->handle);
    if (status == HAL_OK) {
        spi->busy = 0;
        spi->last_error = BSP_ERR_TIMEOUT;
        return BSP_OK;
    }
    return hal_to_bsp(status);
}

uint8_t bsp_spi_is_busy(const bsp_spi_t *spi)
{
    if (spi == NULL) return 0;
    return spi->busy;
}

void bsp_spi_set_done_callback(bsp_spi_t *spi,
                               bsp_spi_done_cb_t cb, void *user)
{
    if (spi == NULL) return;
    spi->done_cb = cb;
    spi->user = user;
}

bsp_err_t bsp_spi_get_last_error(const bsp_spi_t *spi)
{
    if (spi == NULL) return BSP_ERR_PARAM;
    return spi->last_error;
}

/* ---- HAL SPI 中断/DMA 回调 ---- */

void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi)
{
    bsp_spi_t *spi = find_by_handle(hspi);
    if (spi == NULL) return;

    spi->busy = 0;
    if (spi->done_cb != NULL) {
        spi->done_cb(spi, BSP_OK, spi->user);
    }
}

void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi)
{
    bsp_spi_t *spi = find_by_handle(hspi);
    if (spi == NULL) return;

    spi->busy = 0;
    spi->last_error = BSP_ERR_HAL;
    if (spi->done_cb != NULL) {
        spi->done_cb(spi, BSP_ERR_HAL, spi->user);
    }
}
