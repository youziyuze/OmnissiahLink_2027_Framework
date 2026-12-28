# FreeRTOS 任务划分

## 1. 任务表

| 任务 | 优先级 | 周期/触发 | 栈大小（word） | 栈字节（近似） | 主要工作 |
|---|---:|---|---:|---:|---|
| control | 6 | TIM3 中断触发（1ms 目标） | 256 | 1024 B | 等待定时器信号量，执行控制钩子 |
| comm | 5 | 信号量/队列事件，5 ms 超时 | 256 | 1024 B | 串口命令解析、CAN 帧分发 |
| logger | 3 | 日志队列，10 ms 超时 | 192 | 768 B | 从日志队列取出，UART IT 发送并等完成信号量 |
| display | 2 | 100 ms | 160 | 640 B | 读取事件组，刷新显示钩子 |
| health | 1 | 500 ms | 128 | 512 B | 检查控制任务心跳，设置故障事件 |
| idle | 0 | 空闲时运行 | 128 | 512 B | FreeRTOS 空闲任务 |

> Cortex-M 上 `StackType_t` 为 4 字节，所以 256 word ≈ 1024 B。  
> 栈大小是初值，实测时应使用 `uxTaskGetStackHighWaterMark()` 确认余量。  
> `FreeRTOSConfig.h` 已把 `configCHECK_FOR_STACK_OVERFLOW` 设为 2，并提供 `vApplicationStackOverflowHook()`；触发时停在 hook 中，先把调试器接上再定位。

### 启动顺序

```text
app_init()
  创建队列/信号量/事件组
  绑定 BSP 句柄，但不启动中断

app_create_tasks()
  创建 5 个任务（此时调度器还没运行）

app_start_scheduler()
  control 任务先运行，等待 s_tim_sem
  comm 任务运行 app_hw_start()
    → 开启 UART/CAN 中断
    → 注册并启动 TIM3 中断
  TIM3 每 1ms 给 s_tim_sem，control 被唤醒
```

这样避免中断在调度器启动前触发 `FromISR` API。

> 注意：`app_hw_start()` 目前由 `comm` 任务调用；如果 `app_hw_start()` 失败，会记录错误并设置 `APP_EVENT_FAULT`。

---

## 2. 为什么这样划分

### control 任务优先级最高

- 控制周期 1ms，是机器人最严格的时间约束；
- 只做短时间计算/调用钩子，不阻塞；
- 由 TIM3 周期中断 `app_tim_callback()` 发 `s_tim_sem`，control 任务等待信号量后运行；
- 这样控制节拍来自硬件定时器，而不是 FreeRTOS 软件 tick 延时。

### comm 任务次高

- 串口命令解析、CRC 校验、CAN 帧分发；
- 需要较低延迟，但不能抢占 1ms 控制任务；
- 通过信号量/队列被事件唤醒，没有事件时最多等 5ms。

### logger 任务低于控制和通信

- 串口打印相对慢；
- 日志队列可以缓冲突发日志；
- 即使日志任务短暂延迟，也不影响控制周期。

### display 任务低优先级

- OLED 刷新 100ms 级即可；
- 不参与实时控制；
- 通过事件组读取系统状态，不阻塞控制/通信。

### health 任务最低（Idle 以上）

- 500ms 检查一次控制心跳；
- 控制任务长时间不更新心跳时设置 `APP_EVENT_FAULT` 并调用 `app_fault_stop()`；
- 故障锁存：心跳恢复不会自动清 FAULT，必须 `app_clear_fault()` 人工确认；如果原因仍在会再次置位；
- 记录 `uxTaskGetStackHighWaterMark()` 的低水位告警；
- 只做监控，不参与 1ms 控制。

---

## 3. 通信方式

| 通信对象 | 类型 | 长度 | 生产者 | 消费者 | 用途 |
|---|---|---|---:|---|---|
| `s_cmd_queue` | Queue | 4 | comm | control | 解析后的命令 |
| `s_can_queue` | Queue | 8 | CAN RX ISR | comm | CAN 帧 |
| `s_log_queue` | Queue | 8 | 任意任务（经 `bsp_log`） | logger | 日志文本 |
| `s_uart_rx_sem` | Binary Semaphore | - | UART RX ISR | comm | 通知串口有新字节 |
| `s_uart_tx_sem` | Binary Semaphore | - | UART TX 完成 ISR | logger | 通知中断发送完成 |
| `s_tim_sem` | Binary Semaphore | - | TIM3 ISR | control | 1ms 控制节拍 |
| `s_events` | Event Group | - | comm/health | display/其他任务 | RUN/FAULT/CALIB 状态 |

### UART 数据流

```text
USART1 RX 中断
  → bsp_uart 存入环形缓冲
  → app_uart_rx_callback() 只 Give 信号量
  → comm 任务被唤醒
  → 从环形缓冲逐字节读出
  → app_protocol_feed() 解析
  → 完整帧写入 cmd 队列
```

### CAN 数据流

```text
CAN RX FIFO0 中断
  → bsp_can 读取邮箱
  → app_can_rx_callback() 只 Send 队列
  → comm 任务处理 app_can_frame_received()
```

### 日志数据流

```text
任意任务 bsp_log_printf()
  → app_logger_backend() 写入 log 队列
  → logger 任务取出
  → bsp_uart_send_it() 发送 USART1
  → 等待 s_uart_tx_sem（100ms 超时）
```

---

## 4. 为什么用队列/信号量/事件组

- **队列**：传输带数据的内容（命令、CAN 帧、日志），解耦生产/消费速率；
- **信号量**：只通知“有事件”，不携带数据，适合 UART RX；
- **事件组**：表示系统状态位，多个任务可以读取，适合 RUN/FAULT/CALIB。

---

## 5. 中断优先级要求

FreeRTOS 的 `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY` 为 5。  
调用 `xQueueSendFromISR` / `xSemaphoreGiveFromISR` 的中断，其 NVIC 抢占优先级数值必须 **>= 5**（数值越大优先级越低）。

需要检查：

- USART1/USART2 中断；
- CAN1 RX FIFO0 中断；
- I2C 中断（如果未来在 ISR 中给信号量）。

> 如果 IRQ 优先级数值小于 5，不能调用 `FromISR` API，否则会触发断言/破坏调度。

---

## 6. 内存预算

配置：`configTOTAL_HEAP_SIZE = 10 * 1024`。

大致占用：

- 5 个用户任务栈：256+256+192+160+128 = 992 word ≈ 3968 B；
- idle 栈：128 word ≈ 512 B；
- 日志队列：8 × 160 B ≈ 1280 B；
- CAN 队列：8 × 16 B ≈ 128 B；
- 命令队列：4 × 4 B ≈ 16 B；
- 任务控制块、队列控制块、信号量/事件组控制块：若干百字节。

F103C8T6 只有 20KB SRAM，剩余还要给 HAL、全局变量和堆。  
如果实测 RAM 不足：

1. 减小日志队列长度或消息长度；
2. 减小 display 栈；
3. 去掉暂时不用的任务；
4. 不要盲目增大 `configTOTAL_HEAP_SIZE`。

---

## 7. 已知简化

- `app_control_step()` 目前是空钩子，没有电机闭环；
- `app_display_update()` 目前是空钩子，没有 OLED 文本；
- `app_can_frame_received()` 目前是空钩子，没有电机协议解析；
- 示例 UART 协议仅用于演示 CRC/状态机，不是正式机器人协议；
- 控制任务没有做超时/堵转保护，后续业务层必须补。

---

## 8. 下一步建议

1. 在 `app_control_step()` 中接入电机/编码器 Module；
2. 用 `vTaskGetRunTimeStats()` 或 `uxTaskGetStackHighWaterMark()` 实测栈；
3. 增加任务看门狗/故障停机策略；
4. 根据实际机器人需求调整任务优先级，不要长期让控制任务被日志/显示阻塞。
