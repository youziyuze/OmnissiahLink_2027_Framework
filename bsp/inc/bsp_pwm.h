#ifndef BSP_PWM_H
#define BSP_PWM_H

#include <stdint.h>
#include "bsp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    void *handle;
    uint32_t channel;
    uint16_t max_duty;
    uint8_t inited;
} bsp_pwm_t;

bsp_err_t bsp_pwm_init(bsp_pwm_t *pwm, void *handle,
                       uint32_t channel, uint16_t max_duty);
bsp_err_t bsp_pwm_start(bsp_pwm_t *pwm);
bsp_err_t bsp_pwm_set_duty(bsp_pwm_t *pwm, uint16_t duty);

#ifdef __cplusplus
}
#endif

#endif
