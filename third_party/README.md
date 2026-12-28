# Third-party

## FreeRTOS

- 版本：V10.3.1；
- 来源：STM32Cube FW_F1 V1.8.7，`Middlewares/Third_Party/FreeRTOS/Source`；
- 许可：MIT（见 `third_party/FreeRTOS/Source/LICENSE`）；
- 已复制：
  - 核心 `*.c`；
  - `include/`；
  - `portable/RVDS/ARM_CM3`、`ARM_CM4F`；
  - `portable/GCC/ARM_CM3`、`ARM_CM4F`；
  - `portable/MemMang/heap_4.c`。

Keil/ARMCC 使用 `RVDS`，Keil/ARMCLANG 或 GCC 使用 `GCC`。  
不要同时把两种 port 加进同一个工程。

本项目未修改 FreeRTOS 内核源码；只新增 `freertos/FreeRTOSConfig.h`。
