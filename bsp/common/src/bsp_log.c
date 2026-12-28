#include "bsp_log.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static bsp_log_backend_t s_backend = 0;

bsp_err_t bsp_log_init(bsp_log_backend_t backend)
{
    if (backend == 0) return BSP_ERR_PARAM;
    s_backend = backend;
    return BSP_OK;
}

const char *bsp_log_level_name(bsp_log_level_t level)
{
    switch (level) {
    case BSP_LOG_DEBUG: return "D";
    case BSP_LOG_INFO:  return "I";
    case BSP_LOG_WARN:  return "W";
    case BSP_LOG_ERROR: return "E";
    default:            return "?";
    }
}

bsp_err_t bsp_log_printf(bsp_log_level_t level,
                         const char *tag,
                         const char *fmt, ...)
{
    char line[160];
    int prefix_len;
    int body_len;
    va_list ap;

    if (s_backend == 0) return BSP_ERR_NOT_INIT;
    if (tag == 0 || fmt == 0) return BSP_ERR_PARAM;

    prefix_len = snprintf(line, sizeof(line), "[%s][%s] ",
                          bsp_log_level_name(level), tag);
    if (prefix_len < 0 || (size_t)prefix_len >= sizeof(line)) {
        return BSP_ERR_NO_MEM;
    }

    va_start(ap, fmt);
    body_len = vsnprintf(&line[prefix_len],
                         sizeof(line) - (size_t)prefix_len,
                         fmt, ap);
    va_end(ap);

    if (body_len < 0) return BSP_ERR_PARAM;

    {
        size_t total = (size_t)prefix_len + (size_t)body_len;
        if (total >= sizeof(line)) total = sizeof(line) - 1u;
        line[total] = '\0';
        return s_backend(line, total);
    }
}
