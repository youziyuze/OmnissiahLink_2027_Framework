#include "bsp_pwm.h"
#include "board.h"

bsp_err_t bsp_pwm_init(bsp_pwm_t *pwm, void *handle,
                       uint32_t channel, uint16_t max_duty)
{
    if (pwm == NULL || handle == NULL || max_duty == 0u) {
        return BSP_ERR_PARAM;
    }

    pwm->handle = handle;
    pwm->channel = channel;
    pwm->max_duty = max_duty;
    pwm->inited = 1;
    return BSP_OK;
}

bsp_err_t bsp_pwm_start(bsp_pwm_t *pwm)
{
    HAL_StatusTypeDef status;

    if (pwm == NULL || pwm->handle == NULL) return BSP_ERR_PARAM;
    if (!pwm->inited) return BSP_ERR_NOT_INIT;

    status = HAL_TIM_PWM_Start((TIM_HandleTypeDef *)pwm->handle,
                               pwm->channel);
    switch (status) {
    case HAL_OK:      return BSP_OK;
    case HAL_TIMEOUT: return BSP_ERR_TIMEOUT;
    case HAL_BUSY:    return BSP_ERR_BUSY;
    default:          return BSP_ERR_HAL;
    }
}

bsp_err_t bsp_pwm_set_duty(bsp_pwm_t *pwm, uint16_t duty)
{
    if (pwm == NULL || pwm->handle == NULL) return BSP_ERR_PARAM;
    if (!pwm->inited) return BSP_ERR_NOT_INIT;
    if (duty > pwm->max_duty) duty = pwm->max_duty;

    __HAL_TIM_SET_COMPARE((TIM_HandleTypeDef *)pwm->handle,
                          pwm->channel, duty);
    return BSP_OK;
}
