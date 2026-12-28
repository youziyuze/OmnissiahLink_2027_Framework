#include "bsp_encoder.h"
#include "board.h"

bsp_err_t bsp_encoder_init(bsp_encoder_t *enc, void *handle)
{
    HAL_StatusTypeDef status;

    if (enc == NULL || handle == NULL) return BSP_ERR_PARAM;

    status = HAL_TIM_Encoder_Start((TIM_HandleTypeDef *)handle,
                                   TIM_CHANNEL_ALL);
    if (status != HAL_OK) {
        switch (status) {
        case HAL_TIMEOUT: return BSP_ERR_TIMEOUT;
        case HAL_BUSY:    return BSP_ERR_BUSY;
        default:          return BSP_ERR_HAL;
        }
    }

    enc->handle = handle;
    enc->last_count = (uint16_t)__HAL_TIM_GET_COUNTER(
        (TIM_HandleTypeDef *)handle);
    enc->inited = 1;
    return BSP_OK;
}

bsp_err_t bsp_encoder_read_raw(bsp_encoder_t *enc, uint16_t *count)
{
    if (enc == NULL || enc->handle == NULL || count == NULL) {
        return BSP_ERR_PARAM;
    }
    if (!enc->inited) return BSP_ERR_NOT_INIT;

    *count = (uint16_t)__HAL_TIM_GET_COUNTER(
        (TIM_HandleTypeDef *)enc->handle);
    return BSP_OK;
}

bsp_err_t bsp_encoder_read_delta(bsp_encoder_t *enc, int16_t *delta)
{
    uint16_t now;

    if (enc == NULL || delta == NULL) return BSP_ERR_PARAM;
    if (!enc->inited) return BSP_ERR_NOT_INIT;

    now = (uint16_t)__HAL_TIM_GET_COUNTER(
        (TIM_HandleTypeDef *)enc->handle);
    *delta = (int16_t)(now - enc->last_count);
    enc->last_count = now;
    return BSP_OK;
}

bsp_err_t bsp_encoder_reset(bsp_encoder_t *enc)
{
    if (enc == NULL || enc->handle == NULL) return BSP_ERR_PARAM;
    if (!enc->inited) return BSP_ERR_NOT_INIT;

    __HAL_TIM_SET_COUNTER((TIM_HandleTypeDef *)enc->handle, 0);
    enc->last_count = 0;
    return BSP_OK;
}
