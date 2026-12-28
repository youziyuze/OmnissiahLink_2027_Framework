# 架构说明

![架构图](architecture.png)

## 1. 分层

```text
┌──────────────────────────────────────────────┐
│ Application                                  │
│ app_tasks / app_protocol / app_hooks         │
│ 控制、通信、显示、健康检查；不直接调用 HAL   │
└──────────────────────┬───────────────────────┘
                       │ 只调用 Module
┌──────────────────────▼───────────────────────┐
│ Module                                       │
│ mod_motor / mod_encoder / mod_oled / mod_gray│
│ 设备语义；不直接调用 HAL                     │
└──────────────────────┬───────────────────────┘
                       │ 只调用 BSP
┌──────────────────────▼───────────────────────┐
│ BSP                                          │
│ common / port / UART / I2C / CAN / SPI       │
│ 统一外设接口；头文件不暴露 HAL 类型          │
└──────────────────────┬───────────────────────┘
                       │
┌──────────────────────▼───────────────────────┐
│ HAL / CubeMX（厂商库，不属于框架业务层）      │
│ bsp/port/stm32f1xx + stm32f4xx 绑定句柄       │
└──────────────────────────────────────────────┘

bsp/common：错误码、日志、环形缓冲、CRC8（BSP 公共支撑）
FreeRTOS：任务、队列、信号量、事件组（Application 使用）
```

核心层只有三个：`bsp/`、`module/`、`application/`。  
`bsp/common` 和 `bsp/port` 是 BSP 的内部支撑/移植子目录，不是第四个业务层。

依赖方向：

```text
业务逻辑：Application → Module → BSP → HAL
系统服务：Application 可以直接使用 BSP 的通信/日志/任务基础设施接口，但不能直接调用 HAL
```

`bsp/port/` 是例外：它包含 HAL 类型，负责把 CubeMX 句柄和引脚交给 BSP，不属于业务层。

---

## 2. 为什么这样分

### BSP 的职责

- 把 HAL 的阻塞/中断/DMA 接口包装成统一 API；
- 管理外设句柄、状态、回调分发、错误码；
- 处理 HAL 回调的“全局函数冲突”；
- 不包含“电机要转多少”“云台指哪里”等业务语义。

### Module 的职责

- 把“TB6612 的左/右电机”“编码器 RPM”“OLED 命令”翻译成 BSP 调用；
- 做参数限幅、单位换算、设备初始化；
- 不直接碰 `HAL_GPIO_WritePin` 等 HAL 符号。

### Application 的职责

- 任务划分与周期；
- 协议解析、命令分发；
- 控制策略（当前是钩子，未实现 PID/云台）；
- 通过 `bsp_log_printf` 记录错误。

---

## 3. 启动流程

```text
main()
 ├─ HAL_Init()
 ├─ SystemClock_Config()
 ├─ MX_GPIO/USART/I2C/CAN/SPI/TIM 初始化
 ├─ app_init()
 │   ├─ board_get()/board_check()
 │   ├─ 创建队列、信号量、事件组
 │   ├─ bsp_log_init()
 │   ├─ 绑定 BSP UART/I2C/CAN/SPI/TIM
 │   ├─ 初始化 mod_motor / mod_encoder / mod_gray
 │   └─ 不启动中断（留给调度器之后）
 ├─ app_create_tasks()
 │   └─ 创建 5 个 FreeRTOS 任务
 └─ app_start_scheduler()
     └─ vTaskStartScheduler()
         └─ comm 任务 app_hw_start()
             ├─ 启动 UART IT / CAN IT
             └─ 启动 TIM3 IT，control 由 s_tim_sem 触发
```

`app_init()` 失败必须返回错误码，`main` 不得忽略。  
`app_hw_start()` 失败会设置 `APP_EVENT_FAULT`，避免“初始化失败还继续跑”。

---

## 4. 一次 UART 命令的路径

```text
USART1 RX 中断
  ↓
HAL_UART_IRQHandler()
  ↓
HAL_UART_RxCpltCallback()  (bsp_uart.c)
  ↓
bsp_uart 环形缓冲 + 用户回调
  ↓
app_uart_rx_callback()  (app_tasks.c)
  ↓
xSemaphoreGiveFromISR()
  ↓
comm 任务被唤醒
  ↓
app_protocol_feed() 逐字节解析 + CRC 校验
  ↓
xQueueSend(cmd_queue)
  ↓
control 任务取出命令，调用 app_control_step()
```

要点：

- UART 中断只做“存字节 + 发信号量”，不做协议解析；
- 协议解析在任务里做，避免长时间占中断；
- 校验失败返回 `BSP_ERR_CRC`，协议解析器不会交出不完整/错误命令；
- 控制任务和通信任务解耦，通信卡住不会阻塞 1ms 控制任务。

---

## 5. 错误处理原则

所有可能失败的函数返回 `bsp_err_t`：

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

明确覆盖：

- 初始化失败：`BSP_ERR_NOT_INIT` / `BSP_ERR_HAL`；
- 通信超时：`BSP_ERR_TIMEOUT`；
- 数据校验失败：`BSP_ERR_CRC`；
- 参数错误：`BSP_ERR_PARAM`；
- 资源不足：`BSP_ERR_NO_MEM`。

不允许：

```c
HAL_UART_Transmit(...);   /* 不检查返回值 */
```

允许：

```c
ret = bsp_uart_send_blocking(...);
if (ret != BSP_OK) {
    (void)bsp_log_printf(BSP_LOG_ERROR, "UART", "send failed:%d", ret);
}
```

---

## 6. 日志设计

`bsp_log` 不依赖 FreeRTOS：

```c
typedef bsp_err_t (*bsp_log_backend_t)(const char *buf, size_t len);
```

App 把 backend 设置为日志队列：

```text
bsp_log_printf()
  ↓
app_logger_backend()
  ↓
xQueueSend(log_queue)
  ↓
logger 任务
  ↓
bsp_uart_send_it()
  ↓
等待 s_uart_tx_sem（超时 100ms）
```

这样：

- 其他任务打印日志不会阻塞在串口发送上；
- 日志队列满会返回 `BSP_ERR_BUSY`，不会静默；
- 日志形成统一格式 `[E][TAG] ...`；
- 日志任务优先级低于控制/通信任务，不抢占关键实时性。

---

## 7. 中断规则

ISR 中只允许：

- 读/清硬件标志；
- 写环形缓冲区；
- `xQueueSendFromISR` / `xSemaphoreGiveFromISR`；
- 设置简单标志。

ISR 中禁止：

- `HAL_Delay`、长循环；
- 阻塞式串口发送；
- 动态内存分配；
- 调用 `bsp_log_printf`（日志走任务）；
- 复杂协议解析。

---

## 8. 可扩展点

新增外设时：

1. 在 `bsp/inc` 加接口，在 `bsp/src` 加实现；
2. 若涉及新 MCU，只在 `bsp/port/` 增加资源表和端口代码；
3. 在 `module/` 加设备语义；
4. 在 `application/` 加任务或钩子；
5. 更新 `docs/`。

新增任务时：

1. 在 `app_tasks.c` 定义任务函数；
2. 在 `app_create_tasks()` 创建；
3. 用队列/信号量/事件组与其它任务通信；
4. 在 `docs/freertos_tasks.md` 记录优先级、周期、栈、通信方式。

---

## 9. 已知边界

- F103 的 RAM 只有 20 KB，任务栈和日志队列不能无限加；
- F103 的 CAN/I2C/TIM 引脚存在复用冲突，必须按 `docs/porting.md` 的引脚表配置；
- F407 当前只做最小 UART + TIM 移植验证，不运行完整模块；
- 8 路灰度已完成基础串口解析，但位置/丢线/校准算法未实现；
- SPI1 已封装 blocking+DMA，尚未接具体 SPI 设备实测；
- 本框架尚未做实物联调，测试状态见 `docs/testing.md`。

