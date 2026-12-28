# 与 2027 任务 01 要求对照

> 来源：Omnissiah Link 战队 2027 赛季电控组招新考核题 C 语言修订版，任务 01。

## 1. 基本三条

| 要求 | 实现位置 | 状态 |
|---|---|---|
| 至少封装 UART/USART | `bsp/inc/bsp_uart.h`、`bsp/src/bsp_uart.c` | 完成 |
| 至少封装 CAN | `bsp/inc/bsp_can.h`、`bsp/src/bsp_can.c` | 完成 |
| 至少封装 I2C | `bsp/inc/bsp_i2c.h`、`bsp/src/bsp_i2c.c` | 完成 |
| 至少封装 SPI | `bsp/inc/bsp_spi.h`、`bsp/src/bsp_spi.c` | 阻塞 + DMA |
| 封装所购买的物资 | `module/src/mod_motor.c`、`mod_encoder.c`、`mod_oled.c` | 电机/编码器/OLED 完成 |
| 封装所购买的物资 | `module/src/mod_gray.c` | 基础 YAHBOOM 串口解析完成，位置/丢线算法未完成 |
| 模块化、可扩展 | 分层 + BSP/Module/Application + BSP（port）资源表 | 完成 |

## 2. 工程要求

### 2.1 C 语言、分层、业务不直接调用 HAL

- 语言：C；
- 分层：`bsp/`、`module/`、`application/`；
- 外设通过统一 API 暴露；
- `application/` 和 `module/` 不含 `HAL_`；
- `bsp/inc` 的 BSP 头文件不包含 HAL 类型，句柄以 `void *` 传递；
- `bsp/port/inc/board.h` 是 BSP 的移植层，故意包含 HAL 类型；App 只读取资源表，不直接调用 HAL。

实现文件：

```text
bsp/common/inc/bsp_err.h
bsp/inc/bsp_uart.h
bsp/inc/bsp_i2c.h
bsp/inc/bsp_can.h
module/inc/mod_motor.h
application/inc/app.h
```

检查命令：

```powershell
Get-ChildItem .\application,.\module -Recurse -Include *.c,*.h | Select-String 'HAL_'
```

### 2.2 FreeRTOS 任务划分

实现文件：

```text
application/src/app_tasks.c
application/inc/app_tasks.h
freertos/FreeRTOSConfig.h
```

任务：

| 任务 | 优先级 | 周期/触发 | 栈 | 通信 |
|---|---:|---|---:|---|
| control | 6 | TIM3 1ms 信号量 | 256 word | cmd 队列、事件组 |
| comm | 5 | 信号量/队列，5ms 超时 | 256 word | UART 信号量、CAN 队列 |
| logger | 3 | 日志队列，10ms 超时 | 192 word | log 队列 |
| display | 2 | 100ms | 160 word | 事件组 |
| health | 1 | 500ms | 128 word | 事件组、故障停机钩子 |

详细理由见 [freertos_tasks.md](freertos_tasks.md)。

### 2.3 每个外设至少两种模式

| 外设 | 阻塞 | 中断 | DMA |
|---|---|---|---|
| UART | 发送/接收 | RX + 发送 IT + 环形缓冲 | 未实现 |
| I2C | 读写 | 读写 + 完成回调 | 未实现 |
| CAN | 发送 | RX FIFO0 中断 | - |
| SPI | 全双工收发 | - | 全双工 DMA |

结论：UART、I2C、CAN、SPI 均满足“至少两种”。  
SPI 已提供阻塞 + DMA；UART 已提供阻塞/中断 TX/RX；I2C/CAN 仍以阻塞 + 中断为主。

### 2.4 统一错误码和日志

- `bsp/common/inc/bsp_err.h`：统一错误码；
- `bsp/common/inc/bsp_log.h`：统一日志；
- 所有 BSP 返回值映射 HAL 状态；
- 初始化/超时/CRC 错误都有明确返回值；
- 示例协议 CRC 错误返回 `BSP_ERR_CRC`；
- 日志队列满返回 `BSP_ERR_BUSY`；
- 日志任务异步发送，避免阻塞控制任务。

### 2.5 静默失败与故障停机

- `app_can_rx_callback()` 检查 `xQueueSendFromISR()`；队列满计数 `s_can_drop_count`，comm 任务输出 `CAN RX queue overflow`；
- `board_t.required` + `board_check()`：F103 需要的 UART1/2、I2C2、CAN1、SPI1、TIM2/3/4 任一缺失时返回 `BSP_ERR_NOT_INIT`；
- 灰度 USART2 由 `mod_gray_process()` 在 comm 任务中消费，避免只收不读导致 128 字节环形缓冲溢出；
- UART 环形缓冲溢出由 BSP 设置 `BSP_ERR_NO_MEM`，comm 任务检测并记录；
- `mod_motor_stop()` 返回第一个 GPIO/PWM 错误，不再全部 `(void)` 忽略；
- `health` 超时设置 `APP_EVENT_FAULT` 并调用 `app_fault_stop()`；control 在 fault 状态下不再执行正常控制；
- 故障锁存：心跳恢复不自动清 FAULT，需 `app_clear_fault()` 人工确认；
- `app_fault_stop()` 默认停止已初始化电机；业务层可覆盖为整车急停；
- 日志发送使用 UART 中断发送 + 超时中止；失败计数由 health 上报；
- 协议半帧超过 50ms 超时重同步；灰度超过 200ms 无新帧则 `valid=0`；
- I2C/SPI 异步路径提供 `bsp_i2c_abort()` / `bsp_spi_abort()` 取消接口。

### 2.6 移植到另一块不同型号 STM32

- F103：`bsp/port/stm32f1xx/board_f1.c`，完整外设；
- F407：`bsp/port/stm32f4xx/board_f4.c`，只绑定 USART1 + TIM2；最小工程预定义 `APP_USE_I2C/CAN/SPI/MOTOR/ENCODER/GRAY=0`；
- 同一套 BSP/Module/Application 代码，只换 `bsp/port` 和 FreeRTOS port；
- 步骤见 [porting.md](porting.md)。

当前状态：

- F103 参考 Keil 工程已存在并通过完整编译、链接：`examples/f103_cubemx/MDK-ARM/task01_framework.uvprojx`；
- F407 只有 `board_f4.c` 和配置说明，尚未实物验证；
- 参考工程尚未下载实测。

## 3. 提交要求

| 要求 | 当前状态 |
|---|---|
| Git 仓库、完整 commit | 未建仓/未上传（按用户要求暂缓） |
| 架构图 | `docs/architecture.png`（README 已引用） |
| 目录说明 | `docs/directory.md` |
| 接口说明 | `docs/interfaces.md` |
| 移植步骤 | `docs/porting.md` |
| 测试视频 | 未录；测试计划见 `docs/testing.md` |
| AI Session | 占位 `ai-sessions/README.md`，需导出真实会话并脱敏 |

## 4. 明确未完成部分

- 灰度位置/丢线/校准算法（基础串口解析已完成）；
- OLED 文本字体/显示内容；
- PID/速度环/云台/蓝牙/IMU 等业务；
- UART/I2C/CAN 的 DMA 模式（SPI 已提供 DMA）；
- F407 实物验证；
- 测试视频；
- Git commit 历史。

这些不影响框架结构本身，但提交前需要按任务要求补齐或如实说明。


