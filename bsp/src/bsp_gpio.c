#include "bsp_gpio.h"
#include "board.h"

bsp_err_t bsp_gpio_write(const bsp_gpio_t *gpio, uint8_t level)
{
    if (gpio == NULL || gpio->port == NULL) return BSP_ERR_PARAM;
    HAL_GPIO_WritePin((GPIO_TypeDef *)gpio->port,
                      gpio->pin,
                      (level != 0u) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    return BSP_OK;
}

bsp_err_t bsp_gpio_read(const bsp_gpio_t *gpio, uint8_t *level)
{
    GPIO_PinState state;

    if (gpio == NULL || gpio->port == NULL || level == NULL) {
        return BSP_ERR_PARAM;
    }
    state = HAL_GPIO_ReadPin((GPIO_TypeDef *)gpio->port, gpio->pin);
    *level = (state == GPIO_PIN_SET) ? 1u : 0u;
    return BSP_OK;
}

bsp_err_t bsp_gpio_toggle(const bsp_gpio_t *gpio)
{
    if (gpio == NULL || gpio->port == NULL) return BSP_ERR_PARAM;
    HAL_GPIO_TogglePin((GPIO_TypeDef *)gpio->port, gpio->pin);
    return BSP_OK;
}
