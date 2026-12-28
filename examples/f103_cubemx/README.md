# STM32F103C8 参考工程

这是一个**可编译、可链接**的 Keil MDK 参考工程，用来证明框架不是一个“只有源文件的文件夹”。

## 目前状态

- 工程路径：`examples/f103_cubemx/MDK-ARM/task01_framework.uvprojx`
- 编译器：Arm Compiler 6.22（`uAC6=1`）
- 目标：STM32F103C8
- 生成的可下载文件：`f103_cubemx.hex`
- 当前构建结果：

```text
Code=39448  RO-data=1000  RW-data=16  ZI-data=13760
0 Error(s), 0 Warning(s)
```

- 已配置并编译：
  - USART1（PA9/PA10，115200，日志）
  - USART2（PA2/PA3，115200，灰度）
  - I2C2（PB10/PB11，OLED）
  - CAN1（PA11/PA12，1Mbps）
  - SPI1（PA5/PA6/PA7，CS=PA4，DMA1 Channel2/3）
  - TIM2 CH1/CH2（PA0/PA1，18kHz PWM）
  - TIM3（1ms 更新中断）
  - TIM4（PB6/PB7，编码器 TI12）
  - FreeRTOS V10.3.1（GCC/ARM_CM3 port，heap_4，10KB）
  - 框架的 BSP/Module/Application 全部源码
- **尚未在实物上下载运行**，也没有接 CAN 收发器、SPI 设备、OLED 实测。

## 为什么没有 `.ioc`

这个参考工程是在一个 CubeMX 生成的 USART1 基础工程上，**手工合并了其余外设初始化**；并删除了原始 `.ioc`，避免有人打开 CubeMX 后点“Generate Code”把手工配置覆盖掉。

如果你以后要用 CubeMX 重新生成：

1. 新建一个**新的** CubeMX 工程（不要用本工程目录覆盖）；
2. 严格按 [`docs/porting.md`](../../docs/porting.md) 配置 USART1/2、I2C2、CAN1、SPI1、TIM2/3/4、DMA、NVIC；
3. 按该文档重新处理 `SysTick_Handler`、`SVC_Handler`、`PendSV_Handler` 和 HAL 回调；
4. 再把本工程 `Core/Src` 里的 `i2c.c`、`can.c`、`spi.c`、`tim.c`、`usart.c` 的外设初始化合并进去。

## 构建

用 Keil 打开：

```text
MDK-ARM/task01_framework.uvprojx
```

或者命令行：

```text
UV4.exe -b MDK-ARM/task01_framework.uvprojx -j0 -o build.log
```

## 注意

- 目标名仍叫 `task01_framework`，只是工程目录改成了 `examples/f103_cubemx`；
- `bsp/port/stm32f1xx/board_f1.c` 需要 `huart1/huart2/hi2c2/hcan1/hspi1/htim2/htim3/htim4` 全部存在；
- 没有这些句柄时，可能先是链接失败，而不是 `board_check()` 运行时报错；
- 当前 `app_init()` 会初始化 motor/encoder/gray，但 OLED 仍需业务层显式初始化。
