#ifndef BSP_TIM_H
#define BSP_TIM_H

#include <stdint.h>
#include "bsp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct bsp_tim bsp_tim_t;
typedef void (*bsp_tim_cb_t)(bsp_tim_t *tim, void *user);

struct bsp_tim {
    void *handle;
    uint8_t inited;
    uint8_t running;
    bsp_tim_cb_t cb;
    void *user;
    volatile bsp_err_t last_error;
};

bsp_err_t bsp_tim_init(bsp_tim_t *tim, void *handle);
bsp_err_t bsp_tim_start_it(bsp_tim_t *tim);
bsp_err_t bsp_tim_stop(bsp_tim_t *tim);
void bsp_tim_set_callback(bsp_tim_t *tim, bsp_tim_cb_t cb, void *user);
bsp_err_t bsp_tim_get_last_error(const bsp_tim_t *tim);

#ifdef __cplusplus
}
#endif

#endif
