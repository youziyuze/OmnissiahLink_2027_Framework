#ifndef BSP_CAN_H
#define BSP_CAN_H

#include <stdint.h>
#include "bsp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct bsp_can bsp_can_t;
typedef void (*bsp_can_rx_cb_t)(bsp_can_t *can, uint32_t std_id,
                                const uint8_t *data, uint8_t len,
                                void *user);

struct bsp_can {
    void *handle;
    uint32_t filter_id;
    uint32_t filter_mask;
    uint8_t inited;
    uint8_t started;
    volatile bsp_err_t last_error;
    bsp_can_rx_cb_t rx_cb;
    void *user;
};

/* id/mask 使用 11 位标准 ID；mask 中 1 表示“比较该位”。 */
bsp_err_t bsp_can_init(bsp_can_t *can, void *handle,
                       uint32_t filter_id, uint32_t filter_mask);
bsp_err_t bsp_can_start_it(bsp_can_t *can);
bsp_err_t bsp_can_stop(bsp_can_t *can);
bsp_err_t bsp_can_send_blocking(bsp_can_t *can, uint32_t std_id,
                                const uint8_t *data, uint8_t len,
                                uint32_t timeout_ms);
void bsp_can_set_rx_callback(bsp_can_t *can, bsp_can_rx_cb_t cb, void *user);
bsp_err_t bsp_can_get_last_error(const bsp_can_t *can);

#ifdef __cplusplus
}
#endif

#endif
