# Omnissiah Link 2027 电控组任务 01 · 基础框架

> 面向 RoboMaster / 电赛电控的 BSP / Module / Application 分层框架。  
> 本阶段只搭框架，不实现 PID、云台控制、视觉、整车策略等业务。

![架构图](docs/architecture.png)

---

## 1. 这套框架解决什么问题

当前机器人代码常见问题：

```text
main.c 直接调用 HAL_UART_Transmit / HAL_GPIO_WritePin / HAL_TIM_PWM_Start
换一块板子、换一个电机、换一个串口，很多文件都要改
出错时只有 HAL 返回值，没有统一错误码和日志
中断回调、协议解析、控制任务全部挤在一起
```

本框架把它们拆成：

```text
Application  业务：控制任务、通信任务、显示任务
    ↓ 只调用
Module       设备：电机、编码器、OLED、灰度
    ↓ 只调用
BSP          板级外设：UART / I2C / CAN / SPI / TIM / GPIO / PWM / Encoder
    ↓ 只调用
HAL          ST 官方库
```

任务要求的“三层”是**核心功能分层**：

```text
BSP          底层外设封装
Module       设备模块
Application  应用/业务
```

另外有以下**支撑目录**，它们不属于第四个业务层：

```text
bsp/common   错误码、日志、环形缓冲、CRC8（BSP 的公共支撑）
bsp/port     F1/F4 等 MCU 的板级适配（BSP 的移植部分）
freertos     FreeRTOSConfig.h（RTOS 配置）
third_party  FreeRTOS 内核
docs/tests   文档与测试
```

---

## 2. 已实现内容

| 层 | 内容 | 状态 |
|---|---|---|
| BSP（common） | `bsp_err_t` 统一错误码 | 完成 |
| BSP（common） | `bsp_log_printf` 统一日志接口 | 完成 |
| BSP（common） | 环形缓冲区 | 完成 |
| BSP（common） | CRC-8/ATM | 完成 |
| BSP UART | 阻塞 + 中断 TX/RX + 环形缓冲 | 完成 |
| BSP I2C | 阻塞 + 中断 | 完成 |
| BSP CAN | 阻塞发送 + RX FIFO0 中断接收 | 完成 |
| BSP SPI | 阻塞 + DMA 全双工 | 完成 |
| BSP TIM | 周期中断 + 回调分发 | 完成 |
| BSP GPIO/PWM/Encoder | 供 Module 使用 | 完成 |
| Module | TB6612 电机、编码器、OLED 基础封装 | 完成 |
| Module | 8 路灰度接口 | 基础串口解析完成；位置/丢线算法待完成 |
| Application | FreeRTOS 5 个任务骨架、队列/信号量/事件组 | 完成 |
| Application | 初始化 motor/encoder/gray，fault 停机钩子 | 完成 |
| Application | 示例帧解析 + CRC 校验 | 完成 |
| BSP（port） | STM32F103C8 资源表 | 完成 |
| BSP（port） | STM32F407 最小移植资源表 | 完成（代码级） |
| Docs | 架构、接口、任务、移植、测试文档 | 完成 |

**暂不实现：**

- PID 调参、速度环/位置环；
- 云台、蓝牙、IMU；
- 完整整车策略；
- 8 路灰度的位置/丢线/校准算法（基础串口解析已完成）。

---

## 3. 目录

```text
bsp/                    BSP 层
 ├─ common/             错误码、日志、环形缓冲、CRC
 ├─ inc/ src/           UART / I2C / CAN / SPI / TIM / GPIO / PWM / Encoder
 └─ port/               F1/F4 板级适配
module/                 Module 层
application/            Application 层（任务与业务钩子）
freertos/               FreeRTOSConfig.h
third_party/            FreeRTOS 内核（V10.3.1，STM32Cube FW_F1 自带）
tests/                  电脑端纯 C 测试
docs/                   开发文档
ai-sessions/            AI 会话记录占位
```

详细目录说明见 [docs/directory.md](docs/directory.md)。

---

## 4. 核心约束

1. **业务代码不直接调用 HAL**：`application/`、`module/` 中不出现 `HAL_`。
2. **Module 不直接调用 HAL**：只调用 BSP。
3. **`bsp/inc` 的 BSP 头文件不暴露 HAL 类型**：句柄用 `void *`。`bsp/port/inc/board.h` 是移植层，故意包含 HAL 类型；App 只读取资源表，不直接调用 HAL。
4. **业务逻辑优先走 Module**；框架任务层（通信/日志/任务初始化）可以使用 BSP 统一接口，但同样不能直接调 HAL。
5. **可失败接口返回 `bsp_err_t`**：不能静默失败。
6. **中断里只做短操作**：设标志、发队列/信号量，不做长循环。
7. **换 MCU 只改 `bsp/port/` 和 FreeRTOS port**：Application/Module/BSP 接口保持不变。
8. **Application 默认不使用阻塞 HAL**：日志使用 UART 中断发送 + 完成信号量；BSP 仍保留阻塞模式作为兼容接口。

检查：

```powershell
Get-ChildItem .\application,.\module -Recurse -Include *.c,*.h | Select-String 'HAL_'
```

应没有输出。

---

## 5. 和 STM32 工程集成

本仓库现在包含一个 **F103C8 参考工程**：

```text
examples/f103_cubemx/MDK-ARM/task01_framework.uvprojx
```

它已经配置并链接了：
USART1/2、I2C2、CAN1、SPI1、TIM2/3/4、FreeRTOS、框架全部源码。

当前 Keil 构建结果：

```text
Code=39448  RO-data=1000  RW-data=16  ZI-data=13760
0 Error(s), 0 Warning(s)
```

> 参考工程是“CubeMX 基础工程 + 手工合并外设初始化”，没有保留原始 `.ioc`，避免被重新生成覆盖。  
> 其他板子仍按 [docs/porting.md](docs/porting.md) 新建 CubeMX 工程后集成。

最小步骤：

1. 用 CubeMX 新建 F103 工程，配置 USART1/USART2/I2C2/CAN1/SPI1/TIM2/TIM3/TIM4；
2. 添加本仓库的 `bsp/`、`module/`、`application/` 源文件（`bsp/common` 和 `bsp/port` 也在 `bsp/` 下）；
3. 添加 FreeRTOS 内核和 `freertos/FreeRTOSConfig.h`；
4. 在 `main.c` 中调用：

```c
if (app_init() != BSP_OK) Error_Handler();
if (app_create_tasks() != BSP_OK) Error_Handler();
app_start_scheduler();
```

5. 在 `SysTick_Handler` 中调用 `HAL_IncTick()` 和 `xPortSysTickHandler()`；
6. 把使用 FreeRTOS API 的中断优先级设置为数值 `>= 5`；
7. UART/CAN/TIM 中断由 `app_hw_start()` 在调度器启动后开启（由 `comm` 任务调用），不要在 `app_init()` 中提前开启。

> 参考工程已用 Keil Arm Compiler 6.22 完整编译、链接通过；
> 但还没有下载到你的实物板做运行验证，CAN/SPI/OLED 也没有实测。

---

## 6. 电脑端测试

```powershell
cd D:\deepseek-harness\default-workspace\OmnissiahLink_2027_Framework
E:\msys64\mingw64\bin\gcc.exe -Wall -Wextra `
  -Ibsp\common\inc -Iapplication\inc `
  tests\test_common.c `
  bsp\common\src\bsp_err.c bsp\common\src\ring_buffer.c bsp\common\src\crc8.c `
  application\src\app_protocol.c `
  -o tests\test_common.exe
.\tests\test_common.exe
```

当前应看到：

```text
PASS: ring init
...
PASS: proto crc fail
failures=0
```

---

## 7. 文档

- [docs/architecture.md](docs/architecture.md) 架构与调用关系
- [docs/directory.md](docs/directory.md) 目录说明
- [docs/interfaces.md](docs/interfaces.md) BSP/Module/Application 接口
- [docs/freertos_tasks.md](docs/freertos_tasks.md) 任务划分、优先级、周期、栈、通信方式
- [docs/porting.md](docs/porting.md) F103/F407 移植步骤
- [docs/testing.md](docs/testing.md) 测试方法
- [docs/requirements_trace.md](docs/requirements_trace.md) 与 2027 任务 01 要求对照
- [docs/design_decisions.md](docs/design_decisions.md) 设计取舍与已知限制
- [examples/f103_cubemx/README.md](examples/f103_cubemx/README.md) F103 参考工程与构建结果

---

## 8. 提交前待办

- [ ] 在自己的 Keil/CubeMX 工程中实际编译、下载；
- [ ] 接 USB-TTL 验证 `app_init`/日志任务输出；
- [ ] 按 [docs/testing.md](docs/testing.md) 做 F103 测试；
- [ ] 按 [docs/porting.md](docs/porting.md) 做 F407 最小移植；
- [ ] 录制测试视频；
- [ ] 导出 AI Session（删除 API Key/密码）；
- [ ] 建 Git 仓库，按阶段提交（勿只提交最终版）。


