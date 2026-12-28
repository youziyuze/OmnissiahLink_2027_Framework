#include "bsp_err.h"

const char *bsp_err_str(bsp_err_t err)
{
    switch (err) {
    case BSP_OK: return "OK";
    case BSP_ERR_PARAM: return "PARAM";
    case BSP_ERR_NOT_INIT: return "NOT_INIT";
    case BSP_ERR_TIMEOUT: return "TIMEOUT";
    case BSP_ERR_BUSY: return "BUSY";
    case BSP_ERR_CRC: return "CRC";
    case BSP_ERR_HAL: return "HAL";
    case BSP_ERR_NO_MEM: return "NO_MEM";
    case BSP_ERR_NOT_SUPPORTED: return "NOT_SUPPORTED";
    case BSP_ERR_NOT_IMPLEMENTED: return "NOT_IMPLEMENTED";
    case BSP_ERR_EMPTY: return "EMPTY";
    default: return "UNKNOWN";
    }
}
