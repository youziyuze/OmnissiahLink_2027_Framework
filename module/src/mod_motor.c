#include "mod_motor.h"
#include <stddef.h>

static int16_t clamp_cmd(int16_t value)
{
    if (value > 1000) return 1000;
    if (value < -1000) return -1000;
    return value;
}

static bsp_err_t set_side(bsp_pwm_t *pwm,
                          const bsp_gpio_t *in1,
                          const bsp_gpio_t *in2,
                          int16_t cmd)
{
    bsp_err_t ret;
    uint16_t duty;

    cmd = clamp_cmd(cmd);

    if (cmd > 0) {
        ret = bsp_gpio_write(in1, 1);
        if (ret != BSP_OK) return ret;
        ret = bsp_gpio_write(in2, 0);
        if (ret != BSP_OK) return ret;
        duty = (uint16_t)((uint32_t)cmd * pwm->max_duty / 1000u);
    } else if (cmd < 0) {
        ret = bsp_gpio_write(in1, 0);
        if (ret != BSP_OK) return ret;
        ret = bsp_gpio_write(in2, 1);
        if (ret != BSP_OK) return ret;
        duty = (uint16_t)((uint32_t)(-cmd) * pwm->max_duty / 1000u);
    } else {
        ret = bsp_gpio_write(in1, 0);
        if (ret != BSP_OK) return ret;
        ret = bsp_gpio_write(in2, 0);
        if (ret != BSP_OK) return ret;
        duty = 0;
    }

    return bsp_pwm_set_duty(pwm, duty);
}

bsp_err_t mod_motor_init(mod_motor_t *motor, const mod_motor_t *config)
{
    bsp_err_t ret;

    if (motor == NULL || config == NULL) return BSP_ERR_PARAM;

    *motor = *config;
    motor->inited = 0;

    ret = bsp_pwm_start(&motor->pwm_a);
    if (ret != BSP_OK) return ret;
    ret = bsp_pwm_start(&motor->pwm_b);
    if (ret != BSP_OK) return ret;

    ret = bsp_gpio_write(&motor->stby, 1);
    if (ret != BSP_OK) return ret;

    motor->inited = 1;
    ret = mod_motor_stop(motor);
    if (ret != BSP_OK) return ret;

    return BSP_OK;
}

bsp_err_t mod_motor_set(mod_motor_t *motor, int16_t left, int16_t right)
{
    bsp_err_t ret;

    if (motor == NULL) return BSP_ERR_PARAM;
    if (!motor->inited) return BSP_ERR_NOT_INIT;

    ret = set_side(&motor->pwm_a, &motor->ain1, &motor->ain2, left);
    if (ret != BSP_OK) return ret;

    ret = set_side(&motor->pwm_b, &motor->bin1, &motor->bin2, right);
    return ret;
}

bsp_err_t mod_motor_stop(mod_motor_t *motor)
{
    bsp_err_t first = BSP_OK;
    bsp_err_t ret;

    if (motor == NULL) return BSP_ERR_PARAM;
    if (!motor->inited) return BSP_ERR_NOT_INIT;

    ret = bsp_gpio_write(&motor->ain1, 0);
    if (ret != BSP_OK && first == BSP_OK) first = ret;
    ret = bsp_gpio_write(&motor->ain2, 0);
    if (ret != BSP_OK && first == BSP_OK) first = ret;
    ret = bsp_gpio_write(&motor->bin1, 0);
    if (ret != BSP_OK && first == BSP_OK) first = ret;
    ret = bsp_gpio_write(&motor->bin2, 0);
    if (ret != BSP_OK && first == BSP_OK) first = ret;
    ret = bsp_pwm_set_duty(&motor->pwm_a, 0);
    if (ret != BSP_OK && first == BSP_OK) first = ret;
    ret = bsp_pwm_set_duty(&motor->pwm_b, 0);
    if (ret != BSP_OK && first == BSP_OK) first = ret;
    return first;
}
