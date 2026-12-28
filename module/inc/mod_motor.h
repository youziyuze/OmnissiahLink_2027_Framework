#ifndef MOD_MOTOR_H
#define MOD_MOTOR_H

#include <stdint.h>
#include "bsp_err.h"
#include "bsp_gpio.h"
#include "bsp_pwm.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * TB6612 双路电机模块（Module 层）。
 * 只调用 BSP 的 GPIO/PWM，不直接包含 HAL。
 */
typedef struct {
    bsp_pwm_t pwm_a;
    bsp_pwm_t pwm_b;
    bsp_gpio_t ain1;
    bsp_gpio_t ain2;
    bsp_gpio_t bin1;
    bsp_gpio_t bin2;
    bsp_gpio_t stby;
    uint8_t inited;
} mod_motor_t;

bsp_err_t mod_motor_init(mod_motor_t *motor, const mod_motor_t *config);
bsp_err_t mod_motor_set(mod_motor_t *motor, int16_t left, int16_t right);
bsp_err_t mod_motor_stop(mod_motor_t *motor);

#ifdef __cplusplus
}
#endif

#endif
