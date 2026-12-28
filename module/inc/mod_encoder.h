#ifndef MOD_ENCODER_H
#define MOD_ENCODER_H

#include <stdint.h>
#include "bsp_err.h"
#include "bsp_encoder.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    bsp_encoder_t enc;
    uint16_t cpr;          /* 每转计数（按实际校准值填写） */
    uint8_t inited;
} mod_encoder_t;

bsp_err_t mod_encoder_init(mod_encoder_t *encoder,
                           void *timer_handle, uint16_t cpr);
bsp_err_t mod_encoder_read_rpm(mod_encoder_t *encoder,
                               uint32_t period_ms, int32_t *rpm);
bsp_err_t mod_encoder_reset(mod_encoder_t *encoder);

#ifdef __cplusplus
}
#endif

#endif
