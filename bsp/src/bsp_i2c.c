#include "bsp_i2c.h"
#include "board.h"

#include <stddef.h>

#define BSP_I2C_MAX_INSTANCES 8u

static bsp_i2c_t *s_i2c_map[BSP_I2C_MAX_INSTANCES];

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

static bsp_i2c_t *find_by_handle(I2C_HandleTypeDef *hi2c)
{
    uint8_t i;
    for (i = 0; i < BSP_I2C_MAX_INSTANCES; i++) {
        if (s_i2c_map[i] != NULL &&
            (I2C_HandleTypeDef *)s_i2c_map[i]->handle == hi2c) {
            return s_i2c_map[i];
        }
    }
    return NULL;
}

bsp_err_t bsp_i2c_init(bsp_i2c_t *i2c, void *handle)
{
    uint8_t i;

    if (i2c == NULL || handle == NULL) return BSP_ERR_PARAM;

    i2c->handle = handle;
    i2c->busy = 0;
    i2c->last_error = BSP_OK;
    i2c->done_cb = NULL;
    i2c->user = NULL;

    for (i = 0; i < BSP_I2C_MAX_INSTANCES; i++) {
        if (s_i2c_map[i] == NULL) {
            s_i2c_map[i] = i2c;
            i2c->inited = 1;
            return BSP_OK;
        }
        if (s_i2c_map[i] == i2c) {
            i2c->inited = 1;
            return BSP_OK;
        }
    }
    return BSP_ERR_NO_MEM;
}

bsp_err_t bsp_i2c_write_blocking(bsp_i2c_t *i2c, uint16_t dev_addr,
                                 const uint8_t *data, uint16_t len,
                                 uint32_t timeout_ms)
{
    bsp_err_t ret;

    if (i2c == NULL || i2c->handle == NULL || data == NULL || len == 0u) {
        return BSP_ERR_PARAM;
    }
    if (i2c->busy) return BSP_ERR_BUSY;

    i2c->busy = 1;
    ret = hal_to_bsp(HAL_I2C_Master_Transmit(
        (I2C_HandleTypeDef *)i2c->handle, dev_addr,
        (uint8_t *)data, len, timeout_ms));
    i2c->busy = 0;

    if (ret != BSP_OK) i2c->last_error = ret;
    return ret;
}

bsp_err_t bsp_i2c_read_blocking(bsp_i2c_t *i2c, uint16_t dev_addr,
                                uint8_t *data, uint16_t len,
                                uint32_t timeout_ms)
{
    bsp_err_t ret;

    if (i2c == NULL || i2c->handle == NULL || data == NULL || len == 0u) {
        return BSP_ERR_PARAM;
    }
    if (i2c->busy) return BSP_ERR_BUSY;

    i2c->busy = 1;
    ret = hal_to_bsp(HAL_I2C_Master_Receive(
        (I2C_HandleTypeDef *)i2c->handle, dev_addr,
        data, len, timeout_ms));
    i2c->busy = 0;

    if (ret != BSP_OK) i2c->last_error = ret;
    return ret;
}

static void finish_it(bsp_i2c_t *i2c, bsp_err_t result)
{
    i2c->busy = 0;
    if (result != BSP_OK) i2c->last_error = result;
    if (i2c->done_cb != NULL) {
        i2c->done_cb(i2c, result, i2c->user);
    }
}

bsp_err_t bsp_i2c_write_it(bsp_i2c_t *i2c, uint16_t dev_addr,
                           const uint8_t *data, uint16_t len)
{
    HAL_StatusTypeDef status;

    if (i2c == NULL || i2c->handle == NULL || data == NULL || len == 0u) {
        return BSP_ERR_PARAM;
    }
    if (i2c->busy) return BSP_ERR_BUSY;

    i2c->busy = 1;
    status = HAL_I2C_Master_Transmit_IT(
        (I2C_HandleTypeDef *)i2c->handle, dev_addr,
        (uint8_t *)data, len);

    if (status != HAL_OK) {
        i2c->busy = 0;
        i2c->last_error = hal_to_bsp(status);
        return i2c->last_error;
    }
    return BSP_OK;
}

bsp_err_t bsp_i2c_read_it(bsp_i2c_t *i2c, uint16_t dev_addr,
                          uint8_t *data, uint16_t len)
{
    HAL_StatusTypeDef status;

    if (i2c == NULL || i2c->handle == NULL || data == NULL || len == 0u) {
        return BSP_ERR_PARAM;
    }
    if (i2c->busy) return BSP_ERR_BUSY;

    i2c->busy = 1;
    status = HAL_I2C_Master_Receive_IT(
        (I2C_HandleTypeDef *)i2c->handle, dev_addr, data, len);

    if (status != HAL_OK) {
        i2c->busy = 0;
        i2c->last_error = hal_to_bsp(status);
        return i2c->last_error;
    }
    return BSP_OK;
}

bsp_err_t bsp_i2c_abort(bsp_i2c_t *i2c, uint16_t dev_addr)
{
    HAL_StatusTypeDef status;

    if (i2c == NULL || i2c->handle == NULL) return BSP_ERR_PARAM;
    if (!i2c->busy) return BSP_OK;

    status = HAL_I2C_Master_Abort_IT((I2C_HandleTypeDef *)i2c->handle,
                                     dev_addr);
    if (status == HAL_OK) {
        i2c->busy = 0;
        i2c->last_error = BSP_ERR_TIMEOUT;
        return BSP_OK;
    }
    return hal_to_bsp(status);
}

uint8_t bsp_i2c_is_busy(const bsp_i2c_t *i2c)
{
    if (i2c == NULL) return 0;
    return i2c->busy;
}

void bsp_i2c_set_done_callback(bsp_i2c_t *i2c,
                               bsp_i2c_done_cb_t cb, void *user)
{
    if (i2c == NULL) return;
    i2c->done_cb = cb;
    i2c->user = user;
}

bsp_err_t bsp_i2c_get_last_error(const bsp_i2c_t *i2c)
{
    if (i2c == NULL) return BSP_ERR_PARAM;
    return i2c->last_error;
}

/* ---- HAL 中断回调 ---- */

void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    bsp_i2c_t *i2c = find_by_handle(hi2c);
    if (i2c != NULL) finish_it(i2c, BSP_OK);
}

void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    bsp_i2c_t *i2c = find_by_handle(hi2c);
    if (i2c != NULL) finish_it(i2c, BSP_OK);
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{
    bsp_i2c_t *i2c = find_by_handle(hi2c);
    uint32_t err;

    if (i2c == NULL) return;

    err = HAL_I2C_GetError(hi2c);
#ifdef HAL_I2C_ERROR_TIMEOUT
    if (err & HAL_I2C_ERROR_TIMEOUT) {
        finish_it(i2c, BSP_ERR_TIMEOUT);
        return;
    }
#endif
    finish_it(i2c, BSP_ERR_HAL);
}
