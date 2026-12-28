#include "bsp_can.h"
#include "board.h"

#include <stddef.h>

#define BSP_CAN_MAX_INSTANCES 4u

static bsp_can_t *s_can_map[BSP_CAN_MAX_INSTANCES];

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

static bsp_can_t *find_by_handle(CAN_HandleTypeDef *hcan)
{
    uint8_t i;
    for (i = 0; i < BSP_CAN_MAX_INSTANCES; i++) {
        if (s_can_map[i] != NULL &&
            (CAN_HandleTypeDef *)s_can_map[i]->handle == hcan) {
            return s_can_map[i];
        }
    }
    return NULL;
}

bsp_err_t bsp_can_init(bsp_can_t *can, void *handle,
                       uint32_t filter_id, uint32_t filter_mask)
{
    uint8_t i;
    CAN_FilterTypeDef filter;
    HAL_StatusTypeDef status;

    if (can == NULL || handle == NULL) return BSP_ERR_PARAM;

    can->handle = handle;
    can->filter_id = filter_id & 0x7FFu;
    can->filter_mask = filter_mask & 0x7FFu;
    can->started = 0;
    can->last_error = BSP_OK;
    can->rx_cb = NULL;
    can->user = NULL;

    for (i = 0; i < BSP_CAN_MAX_INSTANCES; i++) {
        if (s_can_map[i] == NULL) {
            s_can_map[i] = can;
            break;
        }
        if (s_can_map[i] == can) break;
    }
    if (i == BSP_CAN_MAX_INSTANCES) return BSP_ERR_NO_MEM;

    filter.FilterIdHigh = (uint16_t)((can->filter_id << 5) & 0xFFFFu);
    filter.FilterIdLow = 0;
    filter.FilterMaskIdHigh = (uint16_t)((can->filter_mask << 5) & 0xFFFFu);
    filter.FilterMaskIdLow = 0;
    filter.FilterFIFOAssignment = CAN_RX_FIFO0;
    filter.FilterBank = 0;
    filter.FilterMode = CAN_FILTERMODE_IDMASK;
    filter.FilterScale = CAN_FILTERSCALE_32BIT;
    filter.FilterActivation = CAN_FILTER_ENABLE;
    filter.SlaveStartFilterBank = 14;

    status = HAL_CAN_ConfigFilter((CAN_HandleTypeDef *)handle, &filter);
    if (status != HAL_OK) {
        can->last_error = hal_to_bsp(status);
        return can->last_error;
    }

    can->inited = 1;
    return BSP_OK;
}

bsp_err_t bsp_can_start_it(bsp_can_t *can)
{
    HAL_StatusTypeDef status;

    if (can == NULL || can->handle == NULL) return BSP_ERR_PARAM;
    if (!can->inited) return BSP_ERR_NOT_INIT;

    status = HAL_CAN_Start((CAN_HandleTypeDef *)can->handle);
    if (status != HAL_OK) {
        can->last_error = hal_to_bsp(status);
        return can->last_error;
    }

    status = HAL_CAN_ActivateNotification(
        (CAN_HandleTypeDef *)can->handle,
        CAN_IT_RX_FIFO0_MSG_PENDING);
    if (status != HAL_OK) {
        can->last_error = hal_to_bsp(status);
        return can->last_error;
    }

    can->started = 1;
    return BSP_OK;
}

bsp_err_t bsp_can_stop(bsp_can_t *can)
{
    HAL_StatusTypeDef status;

    if (can == NULL || can->handle == NULL) return BSP_ERR_PARAM;

    (void)HAL_CAN_DeactivateNotification(
        (CAN_HandleTypeDef *)can->handle,
        CAN_IT_RX_FIFO0_MSG_PENDING);
    status = HAL_CAN_Stop((CAN_HandleTypeDef *)can->handle);
    can->started = 0;
    return hal_to_bsp(status);
}

bsp_err_t bsp_can_send_blocking(bsp_can_t *can, uint32_t std_id,
                                const uint8_t *data, uint8_t len,
                                uint32_t timeout_ms)
{
    CAN_HandleTypeDef *hcan;
    CAN_TxHeaderTypeDef header;
    uint32_t mailbox = 0;
    uint32_t start_tick;

    if (can == NULL || can->handle == NULL || data == NULL) {
        return BSP_ERR_PARAM;
    }
    if (len > 8u || std_id > 0x7FFu) return BSP_ERR_PARAM;
    if (!can->started) return BSP_ERR_NOT_INIT;

    hcan = (CAN_HandleTypeDef *)can->handle;
    start_tick = HAL_GetTick();

    while (HAL_CAN_GetTxMailboxesFreeLevel(hcan) == 0u) {
        if ((HAL_GetTick() - start_tick) >= timeout_ms) {
            can->last_error = BSP_ERR_TIMEOUT;
            return BSP_ERR_TIMEOUT;
        }
    }

    header.StdId = std_id;
    header.ExtId = 0;
    header.IDE = CAN_ID_STD;
    header.RTR = CAN_RTR_DATA;
    header.DLC = len;
    header.TransmitGlobalTime = DISABLE;

    if (HAL_CAN_AddTxMessage(hcan, &header, (uint8_t *)data,
                             &mailbox) != HAL_OK) {
        can->last_error = BSP_ERR_HAL;
        return BSP_ERR_HAL;
    }
    return BSP_OK;
}

void bsp_can_set_rx_callback(bsp_can_t *can, bsp_can_rx_cb_t cb, void *user)
{
    if (can == NULL) return;
    can->rx_cb = cb;
    can->user = user;
}

bsp_err_t bsp_can_get_last_error(const bsp_can_t *can)
{
    if (can == NULL) return BSP_ERR_PARAM;
    return can->last_error;
}

/* ---- HAL CAN 中断回调 ---- */

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    bsp_can_t *can = find_by_handle(hcan);
    CAN_RxHeaderTypeDef header;
    uint8_t data[8];

    if (can == NULL) return;

    while (HAL_CAN_GetRxFifoFillLevel(hcan, CAN_RX_FIFO0) > 0u) {
        if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &header, data) != HAL_OK) {
            can->last_error = BSP_ERR_HAL;
            break;
        }
        if (can->rx_cb != NULL) {
            can->rx_cb(can, header.StdId, data, (uint8_t)header.DLC,
                       can->user);
        }
    }
}

void HAL_CAN_ErrorCallback(CAN_HandleTypeDef *hcan)
{
    bsp_can_t *can = find_by_handle(hcan);
    if (can != NULL) can->last_error = BSP_ERR_HAL;
}
