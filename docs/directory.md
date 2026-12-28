# 目录说明

```text
OmnissiahLink_2027_Framework/
├─ README.md
├─ bsp/                    BSP 层（核心三层之一）
│  ├─ common/
│  │  ├─ inc/
│  │  │  ├─ bsp_err.h      统一错误码
│  │  │  ├─ bsp_log.h      统一日志接口
│  │  │  ├─ bsp_compiler.h 弱符号兼容宏
│  │  │  ├─ ring_buffer.h  环形缓冲区
│  │  │  └─ crc8.h         CRC-8/ATM
│  │  └─ src/
│  ├─ inc/
│  │  ├─ bsp_uart.h        UART：阻塞 + 中断
│  │  ├─ bsp_i2c.h         I2C：阻塞 + 中断
│  │  ├─ bsp_can.h         CAN：阻塞发送 + 中断接收
│  │  ├─ bsp_spi.h         SPI：阻塞 + DMA
│  │  ├─ bsp_tim.h         定时器周期中断
│  │  ├─ bsp_gpio.h        GPIO 读写/翻转
│  │  ├─ bsp_pwm.h         PWM 启停/占空比
│  │  └─ bsp_encoder.h     编码器计数/增量
│  ├─ src/
│  └─ port/                BSP 的 MCU 适配子层
│     ├─ inc/board.h       board_t 资源表
│     ├─ stm32f1xx/board_f1.c
│     └─ stm32f4xx/board_f4.c
├─ module/                 Module 层（核心三层之一）
│  ├─ inc/
│  │  ├─ mod_motor.h       TB6612 双路电机
│  │  ├─ mod_encoder.h     编码器 RPM
│  │  ├─ mod_oled.h        SSD1306 基础命令
│  │  └─ mod_gray.h        8 路灰度接口
│  └─ src/
├─ application/            Application 层（核心三层之一）
│  ├─ inc/
│  │  ├─ app.h             事件位、CAN 帧类型、入口
│  │  ├─ app_tasks.h       任务优先级/周期/栈/队列长度
│  │  ├─ app_protocol.h    示例帧格式与解析器
│  │  └─ app_hooks.h       可覆盖的业务钩子
│  └─ src/
│     ├─ app_tasks.c       5 个 FreeRTOS 任务 + 同步对象
│     ├─ app_protocol.c    AA 55 LEN DATA CRC8 解析
│     └─ app_hooks.c       默认空业务钩子
├─ freertos/               RTOS 配置
│  └─ FreeRTOSConfig.h
├─ third_party/            RTOS 内核
│  └─ FreeRTOS/Source/     FreeRTOS V10.3.1
├─ tests/                  电脑端纯 C 测试
├─ docs/                   开发文档
├─ ai-sessions/            AI 会话记录占位
└─ .gitignore
```

## 入口关系

```text
main.c (CubeMX)
  调用 app_init()
  调用 app_create_tasks()
  调用 app_start_scheduler()
```

`app_init()` 在 `application/src/app_tasks.c` 中实现。  
`app_hooks.c` 提供默认空实现，后续业务覆盖：

```c
void app_control_step(const app_cmd_t *cmd);
void app_display_update(uint32_t events);
void app_can_frame_received(const app_can_frame_t *frame);
```

## 依赖规则

- `bsp/common` 不依赖 HAL、FreeRTOS；
- `bsp` 可以依赖 `bsp/port`（只为了获得 HAL 句柄/引脚）；
- `bsp/port` 负责 MCU 差异，包含 HAL 类型，是 BSP 的移植部分；
- `module` 只能依赖 `bsp`（包括 `bsp/common`）；
- `application` 的业务钩子依赖 `module`；框架任务层为了初始化/通信/日志可以使用 `bsp` 统一接口；
- `application`、`module` 中都不能出现 `HAL_`。

## Application 入口说明

真正的入口函数在 `app_tasks.c`：

```c
bsp_err_t app_init(void);
bsp_err_t app_create_tasks(void);
void app_start_scheduler(void);
```

后续如果增加 `app_speed.c`、`app_gimbal.c` 等，应放在 `application/src/`，由 `app_tasks.c` 调用或覆盖钩子。

