# 设计取舍与说明

## 1. 参考 basic_framework，但不照抄

参考：

- HNUYueLuRM/basic_framework
- basic_framework_MC02
- la-defense/mc-02_framework

借鉴：

- BSP / Module / Application 分层；
- 外设实例化与统一接口；
- 错误码/日志；
- 文档结构。

没有照抄：

- 不使用 C++ 风格/FreeRTOS 封装类；
- 不直接复用的 F407 电机/CAN 协议代码；
- 不引入完整云台/视觉/整车模块；
- 不强制 CMake（Keil 工程也能组织同样源码）。

## 2. 为什么保留 FreeRTOS 动态分配

- 任务/队列/信号量使用 `xTaskCreate`、`xQueueCreate` 等动态创建；
- 便于初学者理解，减少静态任务内存配置的复杂度；
- `configTOTAL_HEAP_SIZE` 设置为 10KB，F103C8 20KB SRAM 下需要实测；
- 后续若 RAM 紧张，可改为静态分配或削减日志队列。

## 3. 为什么 UART 接收用环形缓冲

- 中断每次只收 1 字节，不能做复杂解析；
- 环形缓冲将“收字节”和“解析协议”解耦；
- `comm` 任务可以按自己的节奏读取，不会被中断打断；
- 采用单生产者/单消费者模型，不在 ISR 中加锁。

## 4. 为什么日志先入队

- 日志串口发送是阻塞的；
- 如果控制任务直接打印，1ms 控制周期会被破坏；
- 所有任务只把日志写入队列，logger 任务低优先级发送；
- 队列满返回 `BSP_ERR_BUSY`，不静默丢掉（调用者可检查返回值）。

## 5. 为什么用 5 个任务

- 控制、通信、日志、显示、健康检查分别有不同周期/实时性；
- 一个任务里塞所有逻辑会导致控制被日志/显示阻塞；
- 5 个任务对 F103 还能承受，后续可以合并 logger/display。

## 6. 为什么 F407 只做 UART + TIM

- 任务 01 的移植要求是“至少跑通串口与一个定时器”；
- 先验证 UART、FreeRTOS、TIM 链路，再逐步迁移 I2C/CAN；
- 降低移植工作量，避免一次改太多变量；
- F407 的 board_f4.c 目前只绑定 `huart1`、`htim2`。

## 7. SPI 的实现方式

SPI 已补上，提供：

- `bsp_spi_transfer_blocking()`：阻塞全双工收发；
- `bsp_spi_transfer_dma()`：DMA 全双工收发 + 完成回调；
- `bsp_spi_is_busy()` / `bsp_spi_get_last_error()`。

SPI1 绑定在 F103 的 PA5/PA6/PA7，CS 由应用/Module 用 GPIO 管理。  
F407 最小移植不强制启用 SPI，因此 `board_f4.c` 中 `spi1 = NULL`。

## 8. DMA 与中断的使用

当前模式：

- UART：阻塞兼容模式 + 中断发送/接收（RX 逐字节 + 环形缓冲）；
- I2C：阻塞 + 中断；
- CAN：阻塞发送 + 中断接收；
- SPI：阻塞 + DMA（全双工）。

已满足“至少两种模式”。  
UART 逐字节中断在 115200 下会频繁进中断，但当前框架以可读性/可移植性为先；后续可以把 UART RX 改为 DMA + IDLE。  
DMA 需要 CubeMX 配置 DMA 通道，并在工程中启用对应 `stm32f1xx_hal_dma.c` / `stm32f1xx_hal_spi.c`。

## 9. 为什么日志接口返回错误码

统一日志接口也返回 `bsp_err_t`：

- backend 未初始化 → `BSP_ERR_NOT_INIT`；
- 格式/参数错误 → `BSP_ERR_PARAM`；
- 队列满 → `BSP_ERR_BUSY`。

这样符合“不允许静默失败”的要求。调用者可以决定是否处理日志失败。

## 10. 当前设计边界

- 没有在实物上验证；
- 没有 CAN 收发器就无法验证真实 CAN；
- 没有 F407 板就无法验证最小移植；
- 8 路灰度串口已实现基础解析，但还没有实物校准/丢线位置算法；
- 没有测试视频和 Git 提交历史；
- `uxTaskGetStackHighWaterMark()` 已加入 health 任务，但还没有实物数据；
- SPI1 已封装 blocking+DMA，尚未接具体 SPI 设备实测；
- UART 逐字节中断在大流量下中断次数多，后续可改 DMA+IDLE。
