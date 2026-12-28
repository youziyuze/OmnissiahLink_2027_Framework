# 测试说明

## 1. 当前测试状态

### 已在电脑上通过的测试

`tests/test_common.c` 用 MinGW GCC 编译运行，结果：

```text
PASS: ring init
PASS: ring put (7 次)
PASS: ring full
PASS: ring available
PASS: ring order (7 次)
PASS: ring empty
PASS: crc8 vector
PASS: proto partial (6 次)
PASS: proto frame
PASS: proto payload
PASS: proto crc fail
failures=0
```

测试内容：

- 环形缓冲容量、满/空、顺序；
- CRC-8/ATM 对 `"123456789"` 的结果应为 `0xF4`；
- 示例帧解析：正常帧、CRC 错误帧。

### 已做的编译检查

使用 `armclang`（ARM Cortex-M3、F103 HAL、FreeRTOS ARM_CM3 头文件）对以下文件做过单文件编译：

```text
bsp/common/src/*.c
bsp/src/*.c
module/src/*.c
application/src/*.c
bsp/port/stm32f1xx/board_f1.c
```

结果：0 error。

### 参考工程完整构建

```text
examples/f103_cubemx/MDK-ARM/task01_framework.uvprojx
```

Keil Arm Compiler 6.22 构建结果：

```text
Code=39448  RO-data=1000  RW-data=16  ZI-data=13760
0 Error(s), 0 Warning(s)
```

> 完整链接已经通过，但这是编译/链接结果，不是实物运行。下载、串口日志、CAN/I2C/SPI 硬件联调仍需在你的板子上完成。

---

## 2. 测试环境

### 软件

- Keil MDK-ARM；或 armclang；
- STM32CubeMX；
- 串口助手；
- USB-TTL；
- ST-Link；
- 可选：CAN 收发器、逻辑分析仪。

### 硬件

- STM32F103C8T6 开发板；
- 3.3V USB-TTL；
- OLED（I2C，0x78）；
- CAN 收发器 + 120Ω 终端电阻（如果有）；
- F407 板（移植验证）。

---

## 3. 测试 1：串口启动日志

### 接线

```text
USB-TTL TX  → PA10 (USART1_RX)
USB-TTL RX  → PA9  (USART1_TX)
USB-TTL GND → GND
```

### 操作

1. 编译下载；
2. 串口助手 115200、8N1；
3. 按 Reset；
4. 观察输出。

### 期望

```text
[I][APP] init done
```

### 失败排查

- `app_init()` 在 `vTaskStartScheduler()` 前调用了吗；
- USART1 中断是否打开；
- logger 任务是否创建；
- `s_log_queue` 是否创建成功；
- `HAL_UART_RxCpltCallback` 是否被 BSP 占用（不要在别处重复定义）。

---

## 4. 测试 2：UART 命令解析

### 帧格式

```text
AA 55 03 CMD VAL_L VAL_H CRC8
```

CRC8 覆盖 `LEN + CMD + VAL_L + VAL_H`。

### 正确帧示例

```text
AA 55 03 01 34 12 <CRC>
```

含义：`cmd=0x01`，`value=0x1234`。

用串口助手按**十六进制**发送。  
如果 CRC 计算错误，日志任务应输出：

```text
[E][COMM] frame CRC error
```

### 期望

- 正确帧：comm 任务入队 `cmd`，设置 `APP_EVENT_RUN`；
- 错误 CRC：日志错误；
- 长度错误：日志 `frame length error`；
- 不应进入 HardFault 或卡死。

---

## 5. 测试 3：1ms 控制任务与健康检查

### 期望

- control 任务按 1ms 周期运行；
- health 任务 500ms 检查一次；
- 正常情况下不应出现：

```text
[E][HEALTH] control task heartbeat timeout
```

### 如何验证控制任务真的在跑

当前 `app_control_step()` 是空钩子。可在 `app_hooks.c` 临时加计数/翻转 LED：

```c
void app_control_step(const app_cmd_t *cmd)
{
    (void)cmd;
    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);  /* 临时测试，不要放业务层 */
}
```

> 正式业务中应通过 BSP GPIO 操作，不要把 HAL 直接写进 App。

---

## 6. 测试 4：CAN 收发

### 前提取决于硬件

- CAN 控制器必须外接收发器；
- 总线两端 120Ω；
- 双节点或回环模式。

### 测试项

1. 初始化返回 `BSP_OK`；
2. 发送一帧标准 ID（例如 `0x123`，长度 8）；
3. 另一节点或 loopback 收到相同数据；
4. 发送邮箱满/超时返回 `BSP_ERR_TIMEOUT`；
5. 接收回调入队，comm 任务能取出。

### 注意

- `bsp_can_send_blocking` 只检查发送邮箱，不表示对端一定收到；
- 如果只做软件编译，没有收发器，CAN 测试只能标记“未完成硬件验证”。

---

## 7. 测试 5：I2C OLED

### 接线

```text
OLED VCC → 3.3V
OLED GND → GND
OLED SCL → PB10
OLED SDA → PB11
```

### 测试

- 调用 `mod_oled_init()` 返回 `BSP_OK`；
- 清屏后 OLED 全黑；
- 错误地址返回 `BSP_ERR_HAL` 或超时；
- I2C 中断模式测试时，确认 `done_cb` 被调用且 busy 清零。

---

## 8. 测试 6：SPI DMA 回环

### 接线

```text
PA7 MOSI → PA6 MISO（回环）
PA5 SCK  → 外部 SPI 设备
PA4 CS   → 软件 GPIO 控制
```

### 测试

- `bsp_spi_transfer_blocking()` 发 4 字节，收到相同 4 字节；
- `bsp_spi_transfer_dma()` 发 4 字节，`done_cb` 被调用，`bsp_spi_is_busy()` 清零；
- 发送期间再次调用应返回 `BSP_ERR_BUSY`。

---

## 9. 测试 7：定时器控制节拍与故障停机

- TIM3 配置 1ms 更新中断；
- `app_tim_callback()` 每 1ms 给 `s_tim_sem`；
- control 任务不再使用 `vTaskDelayUntil`，而是等待 `s_tim_sem`；
- 人为停止 TIM3 或屏蔽 TIM3 中断后，health 应在 500ms 内检测到心跳超时；
- fault 置位后，control 不再调用正常 `app_control_step()`，而是调用 `app_fault_stop()`；
- 故障锁存：即使心跳恢复，也要调用 `app_clear_fault()` 才会解除 FAULT；
- 业务层必须覆盖 `app_fault_stop()` 为真正的电机/云台急停。

---

## 10. 测试 8：F407 最小移植

### 条件

- F407 工程已配置 USART1 + TIM2；
- board_f4.c 中的 `extern` 句柄名与 CubeMX 一致；
- FreeRTOS 使用 ARM_CM4F port。

### 期望

- 串口输出 `[I][APP] init done`；
- 1ms 控制任务运行；
- health 不报 fault；
- 说明 UART + Timer + FreeRTOS 移植成功。

---

## 11. 测试视频建议

1. 镜头 1：串口助手显示启动日志；
2. 镜头 2：发送正确/错误 CRC 帧，显示不同结果；
3. 镜头 3：CAN 收发（如果有收发器）；
4. 镜头 4：F407 板串口输出；
5. 镜头 5：代码结构/文档界面（可选）。

---

## 12. 未完成/待验证项

- [ ] 实物 F103 启动日志；
- [ ] UART 协议正确/错误帧；
- [ ] CAN 硬件收发；
- [ ] I2C OLED 实际点亮；
- [ ] SPI1 blocking/DMA 回环实测；
- [ ] TIM3 控制节拍与 fault 停机实测；
- [ ] F407 实物移植；
- [ ] 任务栈高水位实测；
- [ ] 测试视频。


