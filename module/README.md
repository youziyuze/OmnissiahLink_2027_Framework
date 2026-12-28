# Module 层说明

当前实现：

| 模块 | 状态 | 说明 |
|---|---|---|
| `mod_motor` | 可用 | TB6612 双路，BSP PWM/GPIO |
| `mod_encoder` | 可用 | 编码器增量 → RPM |
| `mod_oled` | 基础可用 | I2C 命令/清屏；字符显示待加 |
| `mod_gray` | 基础可用 | YAHBOOM `$A,x1:...,x8:...#` 原始值解析；位置/丢线算法待加 |

约束：

- Module 只调用 BSP；
- Module 不包含 `HAL_`；
- 8 路灰度 `mod_gray_process()` 负责消费 USART2 字节并解析完整帧；未收到完整帧时返回 `BSP_ERR_EMPTY`。

后续扩展：

1. 在原始值基础上完成 8 路灰度归一化/位置/丢线算法；
2. 增加 OLED 字体/字符串显示；
3. 增加 PID/滤波等算法模块（如果任务 02 需要）；
4. 每个模块都保持 `init/read/write/error` 统一风格。
