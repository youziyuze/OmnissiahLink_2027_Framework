# 接口说明

> 所有可能失败的函数都返回 `bsp_err_t`。  
> `bsp/inc` 的 BSP 接口头不包含 HAL 类型；`bsp/port/inc/board.h` 是移植层，故意暴露 HAL 句柄。Application/Module 不直接调用 HAL。

---

## 1. BSP Common（公共支撑）

### 1.1 错误码

```c
typedef enum {
    BSP_OK = 0,
    BSP_ERR_PARAM = -1,
    BSP_ERR_NOT_INIT = -2,
    BSP_ERR_TIMEOUT = -3,
    BSP_ERR_BUSY = -4,
    BSP_ERR_CRC = -5,
    BSP_ERR_HAL = -6,
    BSP_ERR_NO_MEM = -7,
    BSP_ERR_NOT_SUPPORTED = -8,
    BSP_ERR_NOT_IMPLEMENTED = -9,
    BSP_ERR_EMPTY = -10
} bsp_err_t;
```

`bsp_err_str()` 用于打印可读名称。

### 1.2 日志

```c
typedef enum {
    BSP_LOG_DEBUG = 0,
    BSP_LOG_INFO,
    BSP_LOG_WARN,
    BSP_LOG_ERROR
} bsp_log_level_t;

typedef bsp_err_t (*bsp_log_backend_t)(const char *buf, size_t len);

bsp_err_t bsp_log_init(bsp_log_backend_t backend);
bsp_err_t bsp_log_printf(bsp_log_level_t level,
                         const char *tag,
                         const char *fmt, ...);
```

- backend 由 App 注入（当前注入日志队列）；
- `bsp_log_printf` 返回 `BSP_ERR_NOT_INIT` / `BSP_ERR_PARAM` / `BSP_ERR_NO_MEM` / `BSP_ERR_BUSY`；
- 不建议在 ISR 中调用。

### 1.3 环形缓冲区

```c
bsp_err_t ring_buffer_init(ring_buffer_t *rb, uint8_t *storage, uint16_t capacity);
void ring_buffer_reset(ring_buffer_t *rb);
uint16_t ring_buffer_available(const ring_buffer_t *rb);
uint16_t ring_buffer_free(const ring_buffer_t *rb);
int ring_buffer_put(ring_buffer_t *rb, uint8_t data);
int ring_buffer_get(ring_buffer_t *rb, uint8_t *data);
```

- 单生产者/单消费者；
- `capacity` 中保留一个空位，实际最多存 `capacity-1` 字节；
- `ring_buffer_put` 满返回 0；`ring_buffer_get` 空返回 0。

### 1.4 CRC8

```c
uint8_t crc8_calc(const uint8_t *data, size_t len);
uint8_t crc8_update(uint8_t crc, uint8_t data);
```

CRC-8/ATM：poly `0x07`，init `0x00`，不反射，xorout `0x00`。

---

## 2. BSP UART

```c
typedef struct bsp_uart bsp_uart_t;
typedef void (*bsp_uart_rx_cb_t)(bsp_uart_t *uart, uint8_t byte, void *user);

bsp_err_t bsp_uart_init(bsp_uart_t *uart, void *handle,
                        uint8_t *rx_storage, uint16_t rx_capacity);
bsp_err_t bsp_uart_send_blocking(bsp_uart_t *uart, const uint8_t *data,
                                 uint32_t len, uint32_t timeout_ms);
bsp_err_t bsp_uart_send_it(bsp_uart_t *uart, const uint8_t *data,
                           uint32_t len);
bsp_err_t bsp_uart_abort_tx(bsp_uart_t *uart);
uint8_t bsp_uart_tx_busy(const bsp_uart_t *uart);
bsp_err_t bsp_uart_recv_blocking(bsp_uart_t *uart, uint8_t *data,
                                 uint32_t len, uint32_t timeout_ms);
bsp_err_t bsp_uart_start_it(bsp_uart_t *uart);
bsp_err_t bsp_uart_stop_it(bsp_uart_t *uart);
uint16_t bsp_uart_available(const bsp_uart_t *uart);
bsp_err_t bsp_uart_read(bsp_uart_t *uart, uint8_t *data);
void bsp_uart_flush(bsp_uart_t *uart);
void bsp_uart_set_rx_callback(bsp_uart_t *uart, bsp_uart_rx_cb_t cb, void *user);
bsp_err_t bsp_uart_get_last_error(const bsp_uart_t *uart);
void bsp_uart_clear_error(bsp_uart_t *uart);
```

| 模式 | 接口 | 使用场景 |
|---|---|---|
| 阻塞 | `send_blocking` / `recv_blocking` | 兼容保留；App 默认不使用 |
| 中断 | `start_it` / `send_it` + 环形缓冲 + 回调 | 命令接收、日志发送、低 CPU 占用 |

注意：

- 句柄由 CubeMX 生成，例如 `&huart1`；
- 中断模式需要 CubeMX 使能 USART 中断；
- `bsp_uart_read` 非阻塞，缓冲区空时返回 `BSP_ERR_EMPTY`；
- HAL 回调 `HAL_UART_RxCpltCallback` / `HAL_UART_TxCpltCallback` 由 BSP 占用，App 不要重复定义；
- `bsp_uart_send_it()` 是中断发送，发送缓冲区在完成回调前不能释放。

---

## 3. BSP I2C

```c
typedef struct bsp_i2c bsp_i2c_t;
typedef void (*bsp_i2c_done_cb_t)(bsp_i2c_t *i2c, bsp_err_t result, void *user);

bsp_err_t bsp_i2c_init(bsp_i2c_t *i2c, void *handle);
bsp_err_t bsp_i2c_write_blocking(bsp_i2c_t *i2c, uint16_t dev_addr,
                                 const uint8_t *data, uint16_t len,
                                 uint32_t timeout_ms);
bsp_err_t bsp_i2c_read_blocking(bsp_i2c_t *i2c, uint16_t dev_addr,
                                uint8_t *data, uint16_t len,
                                uint32_t timeout_ms);
bsp_err_t bsp_i2c_write_it(bsp_i2c_t *i2c, uint16_t dev_addr,
                           const uint8_t *data, uint16_t len);
bsp_err_t bsp_i2c_read_it(bsp_i2c_t *i2c, uint16_t dev_addr,
                          uint8_t *data, uint16_t len);
bsp_err_t bsp_i2c_abort(bsp_i2c_t *i2c, uint16_t dev_addr);
uint8_t bsp_i2c_is_busy(const bsp_i2c_t *i2c);
void bsp_i2c_set_done_callback(bsp_i2c_t *i2c,
                               bsp_i2c_done_cb_t cb, void *user);
```

| 模式 | 接口 | 使用场景 |
|---|---|---|
| 阻塞 | `write_blocking` / `read_blocking` | OLED 初始化/刷屏、低频配置 |
| 中断 | `write_it` / `read_it` + done 回调 | 传感器异步读取、任务解耦 |

注意：

- `dev_addr` 是 8 位 HAL 地址，如 OLED `0x78`；
- 中断使用的 data 缓冲区在回调完成前不能释放/复用；
- 一次只能一个事务，busy 时返回 `BSP_ERR_BUSY`；
- HAL 回调由 BSP 占用。

---

## 4. BSP CAN

```c
typedef struct bsp_can bsp_can_t;
typedef void (*bsp_can_rx_cb_t)(bsp_can_t *can, uint32_t std_id,
                                const uint8_t *data, uint8_t len,
                                void *user);

bsp_err_t bsp_can_init(bsp_can_t *can, void *handle,
                       uint32_t filter_id, uint32_t filter_mask);
bsp_err_t bsp_can_start_it(bsp_can_t *can);
bsp_err_t bsp_can_stop(bsp_can_t *can);
bsp_err_t bsp_can_send_blocking(bsp_can_t *can, uint32_t std_id,
                                const uint8_t *data, uint8_t len,
                                uint32_t timeout_ms);
void bsp_can_set_rx_callback(bsp_can_t *can, bsp_can_rx_cb_t cb, void *user);
```

| 模式 | 接口 | 使用场景 |
|---|---|---|
| 阻塞发送 | `send_blocking` | 低频命令、初始化测试、控制帧 |
| 中断接收 | `start_it` + RX FIFO0 回调 | 电机反馈、裁判系统、实时性要求高 |

注意：

- 当前使用标准 11 位 ID 和过滤器组 0；
- CAN 必须外接收发器 + 120Ω 终端电阻；
- 发送邮箱满时等到 `timeout_ms`，超时返回 `BSP_ERR_TIMEOUT`；
- CAN 硬件校验由外设完成；应用层帧可用 `crc8` 再验证。

---

## 5. BSP SPI

```c
typedef struct bsp_spi bsp_spi_t;
typedef void (*bsp_spi_done_cb_t)(bsp_spi_t *spi, bsp_err_t result, void *user);

bsp_err_t bsp_spi_init(bsp_spi_t *spi, void *handle);
bsp_err_t bsp_spi_transfer_blocking(bsp_spi_t *spi,
                                    const uint8_t *tx, uint8_t *rx,
                                    uint16_t len, uint32_t timeout_ms);
bsp_err_t bsp_spi_transfer_dma(bsp_spi_t *spi,
                               const uint8_t *tx, uint8_t *rx,
                               uint16_t len);
bsp_err_t bsp_spi_abort(bsp_spi_t *spi);
uint8_t bsp_spi_is_busy(const bsp_spi_t *spi);
void bsp_spi_set_done_callback(bsp_spi_t *spi,
                               bsp_spi_done_cb_t cb, void *user);
bsp_err_t bsp_spi_get_last_error(const bsp_spi_t *spi);
```

| 模式 | 接口 | 使用场景 |
|---|---|---|
| 阻塞 | `transfer_blocking` | 初始化、短寄存器读写、低频 |
| DMA | `transfer_dma` + done 回调 | 高速传感器/显示/大批量数据 |

注意：

- 当前使用全双工 `HAL_SPI_TransmitReceive` / `HAL_SPI_TransmitReceive_DMA`；
- DMA 的 tx/rx 缓冲区在回调完成前不能释放或复用；
- CS 引脚由 Module/Application 用 GPIO 控制；
- SPI 回调由 BSP 占用，App 不要重复定义。

---

## 6. BSP TIM / GPIO / PWM / Encoder

### TIM

```c
bsp_err_t bsp_tim_init(bsp_tim_t *tim, void *handle);
bsp_err_t bsp_tim_start_it(bsp_tim_t *tim);
bsp_err_t bsp_tim_stop(bsp_tim_t *tim);
void bsp_tim_set_callback(bsp_tim_t *tim, bsp_tim_cb_t cb, void *user);
```

用于周期定时器/移植验证；计时周期由 CubeMX 的 PSC/ARR 决定。

### GPIO

```c
bsp_err_t bsp_gpio_write(const bsp_gpio_t *gpio, uint8_t level);
bsp_err_t bsp_gpio_read(const bsp_gpio_t *gpio, uint8_t *level);
bsp_err_t bsp_gpio_toggle(const bsp_gpio_t *gpio);
```

### PWM

```c
bsp_err_t bsp_pwm_init(bsp_pwm_t *pwm, void *handle,
                       uint32_t channel, uint16_t max_duty);
bsp_err_t bsp_pwm_start(bsp_pwm_t *pwm);
bsp_err_t bsp_pwm_set_duty(bsp_pwm_t *pwm, uint16_t duty);
```

### Encoder

```c
bsp_err_t bsp_encoder_init(bsp_encoder_t *enc, void *handle);
bsp_err_t bsp_encoder_read_delta(bsp_encoder_t *enc, int16_t *delta);
bsp_err_t bsp_encoder_read_raw(bsp_encoder_t *enc, uint16_t *count);
bsp_err_t bsp_encoder_reset(bsp_encoder_t *enc);
```

---

## 7. Module

### TB6612

```c
bsp_err_t mod_motor_init(mod_motor_t *motor, const mod_motor_t *config);
bsp_err_t mod_motor_set(mod_motor_t *motor, int16_t left, int16_t right);
bsp_err_t mod_motor_stop(mod_motor_t *motor);
```

- `left/right`：`-1000~1000`；
- 内部自动限幅并转换为 PWM 占空比；
- 只调用 `bsp_pwm` / `bsp_gpio`；
- 需要 `STBY` 拉高。

### 编码器

```c
bsp_err_t mod_encoder_init(mod_encoder_t *encoder,
                           void *timer_handle, uint16_t cpr);
bsp_err_t mod_encoder_read_rpm(mod_encoder_t *encoder,
                               uint32_t period_ms, int32_t *rpm);
bsp_err_t mod_encoder_reset(mod_encoder_t *encoder);
```

- `cpr` 必须按实际电机校准；
- `rpm = delta * 1000 * 60 / (period_ms * cpr)`。

### OLED

```c
bsp_err_t mod_oled_init(mod_oled_t *oled, bsp_i2c_t *i2c, uint16_t addr);
bsp_err_t mod_oled_write_cmd(mod_oled_t *oled, uint8_t cmd);
bsp_err_t mod_oled_write_data(mod_oled_t *oled, const uint8_t *data,
                              uint16_t len);
bsp_err_t mod_oled_clear(mod_oled_t *oled);
```

当前只提供基础命令/清屏；字符字体显示属于后续模块内容。

### 灰度

```c
bsp_err_t mod_gray_init(mod_gray_t *gray, bsp_uart_t *uart);
bsp_err_t mod_gray_process(mod_gray_t *gray);
bsp_err_t mod_gray_get(const mod_gray_t *gray, uint16_t raw[8],
                       uint8_t *valid);
```

已实现 YAHBOOM `$A,x1:...,x8:...#` 基础串口解析；`raw` 为 8 路原始值，`valid=1` 表示收到完整帧。尚未实现 8 路加权位置/丢线判定。

---

## 8. Application 接口

```c
bsp_err_t app_init(void);
bsp_err_t app_create_tasks(void);
void app_start_scheduler(void);
bsp_err_t app_clear_fault(void);

mod_motor_t *app_get_motor(void);
mod_encoder_t *app_get_encoder(void);
mod_gray_t *app_get_gray(void);
bsp_i2c_t *app_get_i2c(void);
bsp_spi_t *app_get_spi(void);
```

`app_init()` 会初始化电机、编码器和灰度对象；业务钩子通过 `app_get_*()` 获取，未初始化时返回 NULL。I2C/SPI 对象也通过 getter 暴露，供业务层配置自己的 Module。

业务钩子：

```c
void app_control_step(const app_cmd_t *cmd);
void app_fault_stop(void);
void app_display_update(uint32_t events);
void app_can_frame_received(const app_can_frame_t *frame);
```

默认实现为空；后续业务可以覆盖同名函数（弱符号）。  
`app_fault_stop()` 在 health 检测到故障时由 health/control 任务调用；默认会调用已初始化电机的 `mod_motor_stop()`，业务层应覆盖为显式急停（包含云台或其他执行器）。  
故障是**锁存**的：心跳恢复不会自动清除 `APP_EVENT_FAULT`，必须由业务层确认后调用 `app_clear_fault()`；如果故障原因仍在，health 会再次置位。

---

## 9. 模式选择建议

| 外设 | 阻塞 | 中断 | DMA | 适合场景 |
|---|---|---|---|---|
| UART | 发送/接收 | RX + 环形缓冲 | 未实现 | 调试/日志用中断；命令/传感器用中断 |
| I2C | OLED 初始化/清屏 | 异步读传感器 | 未实现 | 简单、低频优先阻塞；不要长时间占任务 |
| CAN | 发送 | RX FIFO0 中断 | - | 发送用阻塞+超时；接收必须中断 |
| SPI | 全双工收发 | - | 全双工 DMA | 寄存器/短命令用阻塞；批量数据用 DMA |
| TIM | - | 周期回调 | - | 定时、控制周期、移植验证 |

本任务 01 修订版要求至少封装 UART/USART、CAN、I2C、SPI；当前四类均已提供实现。
