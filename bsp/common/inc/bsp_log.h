#ifndef BSP_LOG_H
#define BSP_LOG_H

#include <stddef.h>
#include "bsp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BSP_LOG_DEBUG = 0,
    BSP_LOG_INFO,
    BSP_LOG_WARN,
    BSP_LOG_ERROR
} bsp_log_level_t;

/* 后端只负责“把一段字节送出去”，例如写入 FreeRTOS 日志队列或串口。 */
typedef bsp_err_t (*bsp_log_backend_t)(const char *buf, size_t len);

/* 在调度器启动前/任务启动前调用一次；backend 不能为空。 */
bsp_err_t bsp_log_init(bsp_log_backend_t backend);

/*
 * 统一日志接口。返回错误码，调用者应检查初始化/队列满等错误。
 * 不建议在 ISR 中调用；ISR 只设置标志或发送队列。
 */
bsp_err_t bsp_log_printf(bsp_log_level_t level,
                         const char *tag,
                         const char *fmt, ...);

const char *bsp_log_level_name(bsp_log_level_t level);

#ifdef __cplusplus
}
#endif

#endif
