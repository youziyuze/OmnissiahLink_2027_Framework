#ifndef MOD_OLED_H
#define MOD_OLED_H

#include <stdint.h>
#include "bsp_err.h"
#include "bsp_i2c.h"

#ifdef __cplusplus
extern "C" {
#endif

/* SSD1306 基础封装；文本显示/字体表属于后续模块内容。 */
typedef struct {
    bsp_i2c_t *i2c;
    uint16_t addr;       /* 8 位写地址，常见 0x78 */
    uint8_t inited;
} mod_oled_t;

bsp_err_t mod_oled_init(mod_oled_t *oled, bsp_i2c_t *i2c, uint16_t addr);
bsp_err_t mod_oled_write_cmd(mod_oled_t *oled, uint8_t cmd);
bsp_err_t mod_oled_write_data(mod_oled_t *oled, const uint8_t *data,
                              uint16_t len);
bsp_err_t mod_oled_clear(mod_oled_t *oled);

#ifdef __cplusplus
}
#endif

#endif
