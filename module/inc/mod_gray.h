#ifndef MOD_GRAY_H
#define MOD_GRAY_H

#include <stdint.h>
#include "bsp_err.h"
#include "bsp_uart.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 8 路灰度模块：YAHBOOM $A,x1:...,x8:...# 协议的基础封装。 */
typedef struct {
    bsp_uart_t *uart;
    uint16_t raw[8];
    uint8_t valid;
    uint8_t inited;
    char line[96];
    uint8_t line_len;
} mod_gray_t;

bsp_err_t mod_gray_init(mod_gray_t *gray, bsp_uart_t *uart);
bsp_err_t mod_gray_process(mod_gray_t *gray);
bsp_err_t mod_gray_get(const mod_gray_t *gray, uint16_t raw[8],
                       uint8_t *valid);
void mod_gray_invalidate(mod_gray_t *gray);

#ifdef __cplusplus
}
#endif

#endif
