# 移植与集成步骤

> 仓库里已经有一个 F103C8 参考工程：`examples/f103_cubemx/MDK-ARM/task01_framework.uvprojx`。  
> 它已配置全部外设并完整编译、链接通过；其他板子仍按下文步骤集成。

## 1. 目标平台

| 平台 | 角色 | 外设 |
|---|---|---|
| STM32F103C8T6 | 主开发板 | USART1/2、I2C2、CAN1、SPI1、TIM2/3/4、GPIO |
| STM32F407 | 最小移植验证 | USART1、TIM2 |

> F407 只验证“UART + 一个定时器”，不要求运行电机/OLED/CAN。  
> 这是任务 01 第 5 条的最低要求。

---

## 2. STM32F103C8 引脚分配

| 功能 | 外设 | 引脚 | 说明 |
|---|---|---|---|
| 调试/日志 | USART1 | PA9 TX / PA10 RX | 115200，USB-TTL |
| 灰度传感器 | USART2 | PA2 TX / PA3 RX | YAHBOOM 8 路串口 |
| OLED | I2C2 | PB10 SCL / PB11 SDA | 硬件 I2C，OLED 地址 0x78 |
| CAN | CAN1 | PA11 RX / PA12 TX | 需要收发器 + 120Ω |
| SPI | SPI1 | PA5 SCK / PA6 MISO / PA7 MOSI | CS 用 PA4（软件 GPIO） |
| 电机 PWM | TIM2 CH1/CH2 | PA0 / PA1 | 18kHz：PSC=3，ARR=999 |
| 周期定时 | TIM3 | 内部时钟 | 1ms，不占外部引脚 |
| 编码器 | TIM4 | PB6 / PB7 | 编码器模式 TI12 |
| 左电机 | GPIO | PB12 AIN1 / PB13 AIN2 | TB6612 A 路 |
| 右电机 | GPIO | PB14 BIN1 / PB15 BIN2 | TB6612 B 路 |
| 电机使能 | GPIO | PB0 STBY | 拉高使能 |

### 为什么这样分配

- I2C2 使用 PB10/PB11，避开 TIM4 编码器的 PB6/PB7；
- STBY 从 PB11 改到 PB0，避免和 I2C2 冲突；
- USART1 做日志，USART2 做灰度，避免日志和传感器抢占同一个串口；
- CAN 使用 PA11/PA12（USB 不使用）。

> 如果你的板子已经固定了其他引脚，只要修改 `board_f1.c` 里的引脚宏，
> 并在 CubeMX 中配置同样的复用功能。**不要改 BSP/Module/Application 的业务代码。**

`board_f1.c` 的 `required` 标记了 F103 必须存在的外设（UART1/2、I2C2、CAN1、SPI1、TIM2/3/4）。  
如果其中任何一个句柄为 NULL，`board_check()` 会返回 `BSP_ERR_NOT_INIT`，`app_init()` 直接失败，不会继续运行。

---

## 3. CubeMX 配置（F103）

### 3.1 RCC / SYS / 时钟

- RCC → HSE Crystal；
- SYS → Serial Wire；
- 时钟 72MHz：HSE 8MHz ×9，AHB /1，APB1 /2，APB2 /1。

### 3.2 外设

| 外设 | 配置 |
|---|---|
| USART1 | Asynchronous，115200，8N1 |
| USART2 | Asynchronous，115200，8N1 |
| I2C2 | I2C，标准/快速模式；OLED 常见 100k |
| CAN1 | PA11/PA12，Normal 模式，Prescaler 按 1Mbps 配置 |
| SPI1 | Full-Duplex Master，8-bit，Mode 0/3 按设备手册，PA4 用 GPIO 做 CS |
| TIM2 | PWM Generation CH1/CH2，PSC=3，ARR=999 |
| TIM3 | Internal Clock，PSC/ARR 产生 1ms 更新中断 |
| TIM4 | Combined Channels → Encoder Mode TI12 |
| GPIO | PA4/PA5/PA6/PA7 给 SPI1；PB0/PB12-15 输出 |

### 3.3 NVIC

必须打开：

- USART1 global interrupt；
- USART2 global interrupt；
- CAN1 RX FIFO0 message pending interrupt；
- I2C2 event/error interrupt（如果使用中断模式）；
- SPI1 global interrupt；
- DMA1 Channel2 / Channel3（SPI1 RX / TX DMA）；
- TIM3 global interrupt。

**中断优先级**：

- 调用 `xQueueSendFromISR` / `xSemaphoreGiveFromISR` 的中断，抢占优先级数值必须 `>= 5`；
- 例如：USART1=5、USART2=5、CAN1=6、TIM3=7、SysTick=15；
- 数值越大，优先级越低。

### 3.4 生成

- Toolchain/IDE：MDK-ARM；
- 勾选 `Generate peripheral initialization as a pair of .c/.h files`；
- 保持用户代码。

---

## 4. 添加框架源文件

### 4.1 文件夹

在工程根目录增加：

```text
bsp/
  common/
  inc/
  src/
  port/
module/
application/
freertos/
third_party/FreeRTOS/
```

### 4.2 Keil Group 建议

```text
BSP Common   bsp/common/src/bsp_err.c
             bsp/common/src/bsp_log.c
             bsp/common/src/ring_buffer.c
             bsp/common/src/crc8.c

BSP          bsp/src/bsp_uart.c
             bsp/src/bsp_i2c.c
             bsp/src/bsp_can.c
             bsp/src/bsp_spi.c
             bsp/src/bsp_tim.c
             bsp/src/bsp_gpio.c
             bsp/src/bsp_pwm.c
             bsp/src/bsp_encoder.c

Module       module/src/mod_motor.c
             module/src/mod_encoder.c
             module/src/mod_oled.c
             module/src/mod_gray.c

Application  application/src/app_tasks.c
             application/src/app_protocol.c
             application/src/app_hooks.c

BSP Port     bsp/port/stm32f1xx/board_f1.c

FreeRTOS     third_party/FreeRTOS/Source/tasks.c
             third_party/FreeRTOS/Source/queue.c
             third_party/FreeRTOS/Source/list.c
             third_party/FreeRTOS/Source/event_groups.c
             third_party/FreeRTOS/Source/stream_buffer.c
             third_party/FreeRTOS/Source/portable/RVDS/ARM_CM3/port.c
             third_party/FreeRTOS/Source/portable/MemMang/heap_4.c
```

> Keil 使用 ARMCC 时使用 `RVDS/ARM_CM3`；使用 ARMCLANG/GCC 时使用 `GCC/ARM_CM3`。  
> F407 使用 `ARM_CM4F` 对应版本。不要同时添加两个 port。

### 4.3 Include Paths

```text
bsp/common/inc
bsp/inc
module/inc
application/inc
bsp/port/inc
freertos
third_party/FreeRTOS/Source/include
third_party/FreeRTOS/Source/portable/RVDS/ARM_CM3
```

---

## 5. main.c 入口

在 `main.c` 的 USER CODE 区域：

```c
/* USER CODE BEGIN Includes */
#include "app.h"
/* USER CODE END Includes */
```

```c
/* USER CODE BEGIN 2 */
if (app_init() != BSP_OK) {
    Error_Handler();
}
if (app_create_tasks() != BSP_OK) {
    Error_Handler();
}
app_start_scheduler();
/* USER CODE END 2 */
```

`app_start_scheduler()` 不会返回；后面的 `while(1)` 保留也无妨。

> `app_init()` 只绑定 BSP、初始化模块，不开启 UART/CAN/TIM 中断；  
> 调度器启动后，`comm` 任务调用 `app_hw_start()` 才开启中断并启动 TIM3。  
> 这样避免中断在 FreeRTOS 任务/调度器就绪前调用 `FromISR` API。

---

## 6. FreeRTOS 与 SysTick

`FreeRTOSConfig.h` 中已经映射：

```c
#define vPortSVCHandler    SVC_Handler
#define xPortPendSVHandler PendSV_Handler
```

但 **SysTick** 需要和 STM32 HAL 共存，不能简单用 port 宏覆盖。  
在 `stm32f1xx_it.c` 中包含：

```c
#include "FreeRTOS.h"
#include "task.h"
```

把 `SysTick_Handler` 改成：

```c
void SysTick_Handler(void)
{
    HAL_IncTick();
    xPortSysTickHandler();
}
```

> 如果 CubeMX 重新生成后覆盖了 `SysTick_Handler`，需要重新加这一行。  
> 建议在 CubeMX 的 `Project Manager → Advanced Settings` 中把 `SysTick_Handler` 的生成方式改为“不生成”，在用户代码中保留实现。

### 6.1 避免重复符号

`FreeRTOSConfig.h` 已经映射：

```c
#define vPortSVCHandler    SVC_Handler
#define xPortPendSVHandler PendSV_Handler
```

因此 FreeRTOS port 会提供 `SVC_Handler`、`PendSV_Handler`。  
如果 CubeMX 生成的 `stm32f1xx_it.c` 里也有这两个函数，链接会出现重复定义。

处理方式：

1. 在 `stm32f1xx_it.c` 中删除或注释 `SVC_Handler`、`PendSV_Handler`（或让 CubeMX 不生成这两个 IRQ handler）；
2. 保留 `SysTick_Handler`，按上文加入 `HAL_IncTick()` 和 `xPortSysTickHandler()`；
3. 不要在 App/Module 中再定义：
   - `HAL_UART_RxCpltCallback` / `HAL_UART_ErrorCallback`；
   - `HAL_I2C_MasterTxCpltCallback` / `HAL_I2C_MasterRxCpltCallback` / `HAL_I2C_ErrorCallback`；
   - `HAL_CAN_RxFifo0MsgPendingCallback` / `HAL_CAN_ErrorCallback`；
   - `HAL_SPI_TxRxCpltCallback` / `HAL_SPI_ErrorCallback`；
   - `HAL_TIM_PeriodElapsedCallback`。
   这些回调由 BSP 统一分发，用户应使用 BSP 的实例回调/事件回调。

---

## 7. 移植到 STM32F407

### 7.1 最小目标

只要求：

- USART1 能打印；
- TIM2 周期中断能触发；
- 控制台/日志能看到启动信息。

### 7.2 CubeMX

- MCU：STM32F407（具体型号按你手上的板子）；
- USART1：Asynchronous，115200；
- TIM2：Internal Clock，1ms 更新中断；
- SYS：Serial Wire；
- Toolchain：MDK-ARM。

### 7.3 最小移植只需 UART + TIM

F407 工程中在预处理器符号里加：

```text
APP_USE_I2C=0
APP_USE_CAN=0
APP_USE_SPI=0
APP_USE_MOTOR=0
APP_USE_ENCODER=0
APP_USE_GRAY=0
```

这样 `app_tasks.c` 不会引用 I2C/CAN/SPI BSP 和 motor/encoder/gray 模块，最小工程只需添加：

```text
bsp/common/src/bsp_err.c
bsp/common/src/bsp_log.c
bsp/common/src/ring_buffer.c
bsp/common/src/crc8.c
bsp/src/bsp_uart.c
bsp/src/bsp_tim.c
application/src/app_tasks.c
application/src/app_protocol.c
application/src/app_hooks.c
bsp/port/stm32f4xx/board_f4.c
FreeRTOS 内核 + ARM_CM4F port
```

### 7.4 BSP Port 绑定

`bsp/port/stm32f4xx/board_f4.c` 中：

```c
extern UART_HandleTypeDef huart1;
extern TIM_HandleTypeDef htim2;
```

如果你的 CubeMX 生成的句柄名不同，改这两行。  
F407 的 `board_t` 其余字段为 NULL，`app_init()` 会跳过 I2C/CAN/SPI/PWM/Encoder。

### 7.5 FreeRTOS port

F407 使用 Cortex-M4F：

```text
third_party/FreeRTOS/Source/portable/RVDS/ARM_CM4F/port.c
```

或 GCC 版 `GCC/ARM_CM4F/port.c`。  
`FreeRTOSConfig.h` 不需要改；`configCPU_CLOCK_HZ` 使用 `SystemCoreClock`。

### 7.6 验证

- F407 上电后串口应输出 `[I][APP] init done`；
- 每 500ms 左右 health 任务运行，控制任务正常，不应出现 fault；
- 说明 UART + TIM + FreeRTOS 已跑通。

---

## 8. F103 验证顺序

1. 只编译：0 error；
2. 下载：串口输出启动日志；
3. 发送示例帧，看 comm 任务能否解析；
4. 拔掉/改错 CRC，确认日志返回 `frame CRC error`；
5. CAN 收发（有收发器时）；
6. I2C OLED（如果已实现显示）；
7. 控制任务 1ms 心跳，health 不报 fault；
8. 再看是否移植 F407。

---

## 9. 常见问题

### 9.1 `xQueueSendFromISR` 断言/死机

中断优先级数值小于 5。把 USART/CAN 中断的抢占优先级改为 5 或更大。

### 9.2 串口没有日志

- 确认 `app_init()` 在 `vTaskStartScheduler()` 前执行；
- 确认 `USART1` 的 TX 引脚正确；
- 确认 `app_logger_backend()` 队列创建成功；
- 确认 logger 任务已经创建；
- 确认 `stm32f1xx_it.c` 的 USART1 中断调用了 `HAL_UART_IRQHandler(&huart1)`。

### 9.3 CAN 收不到

- 必须有 CAN 收发器，不是直接接 STM32 引脚；
- 检查 120Ω 终端电阻；
- 检查波特率、过滤器、`CAN_RX_FIFO0`；
- 先做 loopback 测试。

### 9.4 I2C OLED 不亮

- OLED 必须 3.3V，不要 5V；
- 确认 PB10/PB11 有上拉；
- 确认地址 0x78；
- 确认 I2C2 没有和 STBY/TIM4 冲突。

### 9.5 栈溢出

- 用 `uxTaskGetStackHighWaterMark()` 看剩余栈；
- 控制/通信 256 word，日志 192 word，显示 160 word，health 128 word；
- F103 RAM 只有 20KB，不要盲目加栈/队列。


