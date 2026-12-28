# FreeRTOS 配置说明

- 内核位于 `third_party/FreeRTOS/Source`（V10.3.1，MIT）。
- 本目录只放 `FreeRTOSConfig.h`。
- F103 使用 `portable/RVDS/ARM_CM3`（Keil ARMCC）或 `portable/GCC/ARM_CM3`（GCC/ARMCLANG）。
- F407 使用 `ARM_CM4F` 对应 port。
- `configTOTAL_HEAP_SIZE` 为 12KB；F103C8 只有 20KB SRAM，实测时用 `uxTaskGetStackHighWaterMark()` 检查栈。
- `SysTick_Handler` 必须同时调用 `HAL_IncTick()` 和 `xPortSysTickHandler()`，见 `docs/porting.md`。
