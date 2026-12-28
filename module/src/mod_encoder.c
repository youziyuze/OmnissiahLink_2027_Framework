#include "mod_encoder.h"
#include <stddef.h>

bsp_err_t mod_encoder_init(mod_encoder_t *encoder,
                           void *timer_handle, uint16_t cpr)
{
    bsp_err_t ret;

    if (encoder == NULL || timer_handle == NULL || cpr == 0u) {
        return BSP_ERR_PARAM;
    }

    ret = bsp_encoder_init(&encoder->enc, timer_handle);
    if (ret != BSP_OK) return ret;

    encoder->cpr = cpr;
    encoder->inited = 1;
    return BSP_OK;
}

bsp_err_t mod_encoder_read_rpm(mod_encoder_t *encoder,
                               uint32_t period_ms, int32_t *rpm)
{
    int16_t delta = 0;
    int64_t value;
    bsp_err_t ret;

    if (encoder == NULL || rpm == NULL || period_ms == 0u) {
        return BSP_ERR_PARAM;
    }
    if (!encoder->inited) return BSP_ERR_NOT_INIT;
    if (encoder->cpr == 0u) return BSP_ERR_PARAM;

    ret = bsp_encoder_read_delta(&encoder->enc, &delta);
    if (ret != BSP_OK) return ret;

    value = (int64_t)delta * 1000ll * 60ll;
    value /= (int64_t)period_ms;
    value /= (int64_t)encoder->cpr;
    *rpm = (int32_t)value;
    return BSP_OK;
}

bsp_err_t mod_encoder_reset(mod_encoder_t *encoder)
{
    if (encoder == NULL) return BSP_ERR_PARAM;
    if (!encoder->inited) return BSP_ERR_NOT_INIT;
    return bsp_encoder_reset(&encoder->enc);
}
