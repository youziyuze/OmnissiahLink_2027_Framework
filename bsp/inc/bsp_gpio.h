#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#include <stdint.h>
#include "bsp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    void *port;
    uint16_t pin;
} bsp_gpio_t;

bsp_err_t bsp_gpio_write(const bsp_gpio_t *gpio, uint8_t level);
bsp_err_t bsp_gpio_read(const bsp_gpio_t *gpio, uint8_t *level);
bsp_err_t bsp_gpio_toggle(const bsp_gpio_t *gpio);

#ifdef __cplusplus
}
#endif

#endif
