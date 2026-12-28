#ifndef BOARD_H
#define BOARD_H

#include "main.h"       /* CubeMX 生成的 main.h，按芯片型号包含对应 HAL */
#include "bsp_err.h"

/*
 * CubeMX 只会在 hal_conf.h 里启用已配置的外设模块。
 * BSP 头文件需要这些外设类型，所以这里按芯片家族显式包含模块头；
 * 正式工程仍必须在 CubeMX 中启用并生成对应外设。
 */
#if defined(STM32F1)
#include "stm32f1xx_hal_i2c.h"
#include "stm32f1xx_hal_can.h"
#include "stm32f1xx_hal_tim.h"
#include "stm32f1xx_hal_spi.h"
#elif defined(STM32F4)
#include "stm32f4xx_hal_i2c.h"
#include "stm32f4xx_hal_can.h"
#include "stm32f4xx_hal_tim.h"
#include "stm32f4xx_hal_spi.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 板级资源表：只暴露“外设句柄和引脚”，不包含业务逻辑。
 * 具体由 board/stm32f1xx 或 board/stm32f4xx 实现。
 */
#define BOARD_REQ_DEBUG_UART   (1u << 0)
#define BOARD_REQ_SENSOR_UART  (1u << 1)
#define BOARD_REQ_I2C          (1u << 2)
#define BOARD_REQ_CAN          (1u << 3)
#define BOARD_REQ_PWM          (1u << 4)
#define BOARD_REQ_ENCODER      (1u << 5)
#define BOARD_REQ_TICK         (1u << 6)
#define BOARD_REQ_SPI          (1u << 7)

typedef struct {
    UART_HandleTypeDef *debug_uart;
    UART_HandleTypeDef *sensor_uart;
    I2C_HandleTypeDef  *i2c_oled;
    CAN_HandleTypeDef  *can1;
    SPI_HandleTypeDef  *spi1;
    TIM_HandleTypeDef  *pwm_tim;
    TIM_HandleTypeDef  *encoder_tim;
    TIM_HandleTypeDef  *tick_tim;
    uint32_t pwm_channel_a;
    uint32_t pwm_channel_b;

    GPIO_TypeDef *motor_port;
    uint16_t motor_ain1;
    uint16_t motor_ain2;
    uint16_t motor_bin1;
    uint16_t motor_bin2;
    uint16_t motor_stby;

    uint32_t required;      /* BOARD_REQ_* 位掩码 */
} board_t;

const board_t *board_get(void);
bsp_err_t board_check(const board_t *board);

#ifdef __cplusplus
}
#endif

#endif
