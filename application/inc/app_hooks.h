#ifndef APP_HOOKS_H
#define APP_HOOKS_H

#include <stdint.h>
#include "app.h"
#include "app_protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 以下钩子默认是空实现，后续在业务层覆盖。 */
void app_control_step(const app_cmd_t *cmd);
void app_fault_stop(void);
void app_display_update(uint32_t events);
void app_can_frame_received(const app_can_frame_t *frame);

#ifdef __cplusplus
}
#endif

#endif
