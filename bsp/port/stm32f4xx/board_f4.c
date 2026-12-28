#include "board.h"
#include <stddef.h>

/*
 * 最小移植目标：只保证 USART1 + TIM2，用于满足任务 01 的移植验证。
 * F407 工程由 CubeMX 生成，句柄名由 CubeMX 决定；这里仅演示绑定方式。
 */
extern UART_HandleTypeDef huart1;
extern TIM_HandleTypeDef htim2;

static const board_t s_board = {
    .debug_uart  = &huart1,
    .sensor_uart = NULL,
    .i2c_oled    = NULL,
    .can1        = NULL,
    .spi1        = NULL,
    .pwm_tim     = NULL,
    .encoder_tim = NULL,
    .tick_tim    = &htim2,
    .pwm_channel_a = 0,
    .pwm_channel_b = 0,
    .motor_port  = NULL,
    .motor_ain1  = 0,
    .motor_ain2  = 0,
    .motor_bin1  = 0,
    .motor_bin2  = 0,
    .motor_stby  = 0,
    .required    = BOARD_REQ_DEBUG_UART | BOARD_REQ_TICK
};

const board_t *board_get(void)
{
    return &s_board;
}

bsp_err_t board_check(const board_t *board)
{
    if (board == NULL) return BSP_ERR_PARAM;

    if ((board->required & BOARD_REQ_DEBUG_UART) && board->debug_uart == NULL)
        return BSP_ERR_NOT_INIT;
    if ((board->required & BOARD_REQ_SENSOR_UART) && board->sensor_uart == NULL)
        return BSP_ERR_NOT_INIT;
    if ((board->required & BOARD_REQ_I2C) && board->i2c_oled == NULL)
        return BSP_ERR_NOT_INIT;
    if ((board->required & BOARD_REQ_CAN) && board->can1 == NULL)
        return BSP_ERR_NOT_INIT;
    if ((board->required & BOARD_REQ_SPI) && board->spi1 == NULL)
        return BSP_ERR_NOT_INIT;
    if ((board->required & BOARD_REQ_PWM) && board->pwm_tim == NULL)
        return BSP_ERR_NOT_INIT;
    if ((board->required & BOARD_REQ_ENCODER) && board->encoder_tim == NULL)
        return BSP_ERR_NOT_INIT;
    if ((board->required & BOARD_REQ_TICK) && board->tick_tim == NULL)
        return BSP_ERR_NOT_INIT;

    return BSP_OK;
}
