#include "bsp_tim.h"
#include "board.h"

#include <stddef.h>

#define BSP_TIM_MAX_INSTANCES 8u

static bsp_tim_t *s_tim_map[BSP_TIM_MAX_INSTANCES];

static bsp_err_t hal_to_bsp(HAL_StatusTypeDef status)
{
    switch (status) {
    case HAL_OK:      return BSP_OK;
    case HAL_TIMEOUT: return BSP_ERR_TIMEOUT;
    case HAL_BUSY:    return BSP_ERR_BUSY;
    case HAL_ERROR:
    default:          return BSP_ERR_HAL;
    }
}

static bsp_tim_t *find_by_handle(TIM_HandleTypeDef *htim)
{
    uint8_t i;
    for (i = 0; i < BSP_TIM_MAX_INSTANCES; i++) {
        if (s_tim_map[i] != NULL &&
            (TIM_HandleTypeDef *)s_tim_map[i]->handle == htim) {
            return s_tim_map[i];
        }
    }
    return NULL;
}

bsp_err_t bsp_tim_init(bsp_tim_t *tim, void *handle)
{
    uint8_t i;

    if (tim == NULL || handle == NULL) return BSP_ERR_PARAM;

    tim->handle = handle;
    tim->running = 0;
    tim->last_error = BSP_OK;
    tim->cb = NULL;
    tim->user = NULL;

    for (i = 0; i < BSP_TIM_MAX_INSTANCES; i++) {
        if (s_tim_map[i] == NULL) {
            s_tim_map[i] = tim;
            tim->inited = 1;
            return BSP_OK;
        }
        if (s_tim_map[i] == tim) {
            tim->inited = 1;
            return BSP_OK;
        }
    }
    return BSP_ERR_NO_MEM;
}

bsp_err_t bsp_tim_start_it(bsp_tim_t *tim)
{
    HAL_StatusTypeDef status;

    if (tim == NULL || tim->handle == NULL) return BSP_ERR_PARAM;
    if (!tim->inited) return BSP_ERR_NOT_INIT;

    status = HAL_TIM_Base_Start_IT((TIM_HandleTypeDef *)tim->handle);
    if (status == HAL_OK) {
        tim->running = 1;
        return BSP_OK;
    }

    tim->last_error = hal_to_bsp(status);
    return tim->last_error;
}

bsp_err_t bsp_tim_stop(bsp_tim_t *tim)
{
    HAL_StatusTypeDef status;

    if (tim == NULL || tim->handle == NULL) return BSP_ERR_PARAM;

    status = HAL_TIM_Base_Stop_IT((TIM_HandleTypeDef *)tim->handle);
    tim->running = 0;
    return hal_to_bsp(status);
}

void bsp_tim_set_callback(bsp_tim_t *tim, bsp_tim_cb_t cb, void *user)
{
    if (tim == NULL) return;
    tim->cb = cb;
    tim->user = user;
}

bsp_err_t bsp_tim_get_last_error(const bsp_tim_t *tim)
{
    if (tim == NULL) return BSP_ERR_PARAM;
    return tim->last_error;
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    bsp_tim_t *tim = find_by_handle(htim);

    if (tim == NULL) return;
    if (tim->cb != NULL) {
        tim->cb(tim, tim->user);
    }
}
