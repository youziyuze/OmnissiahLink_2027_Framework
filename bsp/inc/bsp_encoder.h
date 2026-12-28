#ifndef BSP_ENCODER_H
#define BSP_ENCODER_H

#include <stdint.h>
#include "bsp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    void *handle;
    uint8_t inited;
    uint16_t last_count;
} bsp_encoder_t;

bsp_err_t bsp_encoder_init(bsp_encoder_t *enc, void *handle);
bsp_err_t bsp_encoder_read_delta(bsp_encoder_t *enc, int16_t *delta);
bsp_err_t bsp_encoder_reset(bsp_encoder_t *enc);
bsp_err_t bsp_encoder_read_raw(bsp_encoder_t *enc, uint16_t *count);

#ifdef __cplusplus
}
#endif

#endif
