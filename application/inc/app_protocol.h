#ifndef APP_PROTOCOL_H
#define APP_PROTOCOL_H

#include <stdint.h>
#include "bsp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint8_t cmd;
    int16_t value;
} app_cmd_t;

/*
 * 极简示例帧：AA 55 LEN CMD VAL_L VAL_H CRC8
 * LEN = 3；CRC 覆盖 LEN + DATA。
 * 该协议仅用于框架演示，不代表正式机器人通信协议。
 */
typedef struct {
    uint8_t state;
    uint8_t len;
    uint8_t idx;
    uint8_t data[8];
} app_protocol_t;

void app_protocol_init(app_protocol_t *p);
/*
 * 返回 BSP_OK   = 收到一帧
 * 返回 BSP_ERR_EMPTY = 还需要更多字节
 * 返回 BSP_ERR_CRC   = 校验失败
 * 返回 BSP_ERR_PARAM = 长度非法
 */
bsp_err_t app_protocol_feed(app_protocol_t *p, uint8_t byte,
                            app_cmd_t *out);

#ifdef __cplusplus
}
#endif

#endif
