# 电脑端测试

当前测试文件：

```text
test_common.c
```

覆盖：

- ring buffer；
- CRC-8/ATM；
- 示例协议帧解析与 CRC 错误。

运行方式：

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

预期：

```text
failures=0
```

这些测试不依赖 STM32 板子，也不依赖 HAL/FreeRTOS。


