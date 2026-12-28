# BSP Port（板级适配）说明

`bsp/port` 是 BSP 的 MCU 适配子层，只负责“把 CubeMX 生成的句柄和引脚交给 BSP”，不包含业务，不属于第四个业务层。

- `stm32f1xx/board_f1.c`：F103C8 主开发板，绑定 UART1/2、I2C2、CAN1、SPI1、TIM2/3/4、电机引脚；
- `stm32f4xx/board_f4.c`：F407 最小移植，只绑定 UART1 + TIM2。

`board_t` 定义在 `bsp/port/inc/board.h`：

```c
typedef struct {
    UART_HandleTypeDef *debug_uart;
    UART_HandleTypeDef *sensor_uart;
    I2C_HandleTypeDef  *i2c_oled;
    CAN_HandleTypeDef  *can1;
    SPI_HandleTypeDef  *spi1;
    TIM_HandleTypeDef  *pwm_tim;
    TIM_HandleTypeDef  *encoder_tim;
    TIM_HandleTypeDef  *tick_tim;
    GPIO_TypeDef *motor_port;
    uint16_t motor_ain1;
    ...
    uint32_t required;      /* BOARD_REQ_* 位掩码 */
} board_t;
```

换板子时：

1. 修改 `board_f1.c` / `board_f4.c`；
2. 保持 BSP/Module/Application 不变；
3. 在 CubeMX 中配置相同外设并生成对应句柄。

如果 CubeMX 生成的句柄名不同，修改 board 文件里的 `extern` 名称即可。

`required` 用 `BOARD_REQ_*` 标记“必须存在”的外设。F103 全功能板要求 UART1/2、I2C2、CAN1、SPI1、TIM2/3/4 都存在；任一缺失时 `board_check()` 返回 `BSP_ERR_NOT_INIT`，`app_init()` 不会继续运行。

