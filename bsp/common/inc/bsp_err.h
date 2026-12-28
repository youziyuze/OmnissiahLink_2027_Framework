#ifndef BSP_ERR_H
#define BSP_ERR_H

#ifdef __cplusplus
extern "C" {
#endif

/* 所有可失败接口统一返回此类型。负值表示失败，0 表示成功。 */
typedef enum {
    BSP_OK = 0,
    BSP_ERR_PARAM = -1,
    BSP_ERR_NOT_INIT = -2,
    BSP_ERR_TIMEOUT = -3,
    BSP_ERR_BUSY = -4,
    BSP_ERR_CRC = -5,
    BSP_ERR_HAL = -6,
    BSP_ERR_NO_MEM = -7,
    BSP_ERR_NOT_SUPPORTED = -8,
    BSP_ERR_NOT_IMPLEMENTED = -9,
    BSP_ERR_EMPTY = -10
} bsp_err_t;

const char *bsp_err_str(bsp_err_t err);

#ifdef __cplusplus
}
#endif

#endif
