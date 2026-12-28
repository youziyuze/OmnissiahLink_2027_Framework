#ifndef BSP_I2C_H
#define BSP_I2C_H

#include <stdint.h>
#include "bsp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct bsp_i2c bsp_i2c_t;
typedef void (*bsp_i2c_done_cb_t)(bsp_i2c_t *i2c, bsp_err_t result, void *user);

struct bsp_i2c {
    void *handle;
    uint8_t inited;
    volatile uint8_t busy;
    volatile bsp_err_t last_error;
    bsp_i2c_done_cb_t done_cb;
    void *user;
};

bsp_err_t bsp_i2c_init(bsp_i2c_t *i2c, void *handle);
bsp_err_t bsp_i2c_write_blocking(bsp_i2c_t *i2c, uint16_t dev_addr,
                                 const uint8_t *data, uint16_t len,
                                 uint32_t timeout_ms);
bsp_err_t bsp_i2c_read_blocking(bsp_i2c_t *i2c, uint16_t dev_addr,
                                uint8_t *data, uint16_t len,
                                uint32_t timeout_ms);
bsp_err_t bsp_i2c_write_it(bsp_i2c_t *i2c, uint16_t dev_addr,
                           const uint8_t *data, uint16_t len);
bsp_err_t bsp_i2c_read_it(bsp_i2c_t *i2c, uint16_t dev_addr,
                          uint8_t *data, uint16_t len);
bsp_err_t bsp_i2c_abort(bsp_i2c_t *i2c, uint16_t dev_addr);
uint8_t bsp_i2c_is_busy(const bsp_i2c_t *i2c);
void bsp_i2c_set_done_callback(bsp_i2c_t *i2c,
                               bsp_i2c_done_cb_t cb, void *user);
bsp_err_t bsp_i2c_get_last_error(const bsp_i2c_t *i2c);

#ifdef __cplusplus
}
#endif

#endif
