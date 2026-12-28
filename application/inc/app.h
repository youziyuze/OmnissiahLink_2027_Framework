#ifndef APP_H
#define APP_H

#include <stdint.h>
#include "bsp_err.h"
#include "mod_motor.h"
#include "mod_encoder.h"
#include "mod_gray.h"
#include "bsp_i2c.h"
#include "bsp_spi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define APP_EVENT_RUN    (1u << 0)
#define APP_EVENT_FAULT  (1u << 1)
#define APP_EVENT_CALIB  (1u << 2)

typedef struct {
    uint32_t id;
    uint8_t data[8];
    uint8_t len;
} app_can_frame_t;

bsp_err_t app_init(void);
bsp_err_t app_create_tasks(void);
void app_start_scheduler(void);
bsp_err_t app_clear_fault(void);

/* 框架已初始化的设备对象，供业务钩子使用；未初始化时返回 NULL。 */
mod_motor_t *app_get_motor(void);
mod_encoder_t *app_get_encoder(void);
mod_gray_t *app_get_gray(void);
bsp_i2c_t *app_get_i2c(void);
bsp_spi_t *app_get_spi(void);

#ifdef __cplusplus
}
#endif

#endif
