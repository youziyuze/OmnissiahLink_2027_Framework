#include "board.h"
#include <stddef.h>

/*
 * 这些句柄由 CubeMX 生成：
 *   huart1: USART1，调试/日志
 *   huart2: USART2，灰度传感器
 *   hi2c2 : I2C2，OLED
 *   hcan1 : CAN1，电机/总线
 *   hspi1 : SPI1，外部 SPI 设备
 *   htim2 : TIM2 CH1/CH2，PWM
 *   htim3 : TIM3，1ms 周期定时器
 *   htim4 : TIM4，编码器接口
 * 引脚分配见 docs/porting.md。
 */
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern I2C_HandleTypeDef hi2c2;
extern CAN_HandleTypeDef hcan1;
extern SPI_HandleTypeDef hspi1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim4;

static const board_t s_board = {
    .debug_uart  = &huart1,
    .sensor_uart = &huart2,
    .i2c_oled    = &hi2c2,
    .can1        = &hcan1,
    .spi1        = &hspi1,
    .pwm_tim     = &htim2,
    .encoder_tim = &htim4,
    .tick_tim    = &htim3,
    .pwm_channel_a = TIM_CHANNEL_1,
    .pwm_channel_b = TIM_CHANNEL_2,
    .motor_port  = GPIOB,
    .motor_ain1  = GPIO_PIN_12,
    .motor_ain2  = GPIO_PIN_13,
    .motor_bin1  = GPIO_PIN_14,
    .motor_bin2  = GPIO_PIN_15,
    .motor_stby  = GPIO_PIN_0,
    .required    = BOARD_REQ_DEBUG_UART | BOARD_REQ_SENSOR_UART |
                   BOARD_REQ_I2C | BOARD_REQ_CAN | BOARD_REQ_PWM |
                   BOARD_REQ_ENCODER | BOARD_REQ_TICK | BOARD_REQ_SPI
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
