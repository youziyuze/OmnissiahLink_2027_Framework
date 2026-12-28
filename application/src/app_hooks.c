#include "app_hooks.h"
#include "bsp_compiler.h"

BSP_WEAK void app_control_step(const app_cmd_t *cmd)
{
    (void)cmd;
    /* TODO: 在这里接入电机/云台控制。 */
}

BSP_WEAK void app_display_update(uint32_t events)
{
    (void)events;
    /* TODO: 在这里刷新 OLED/调试显示。 */
}

BSP_WEAK void app_can_frame_received(const app_can_frame_t *frame)
{
    (void)frame;
    /* TODO: 在这里解析 CAN 电机/裁判系统帧。 */
}
