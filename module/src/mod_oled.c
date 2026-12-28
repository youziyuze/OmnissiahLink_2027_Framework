#include "mod_oled.h"
#include <stddef.h>

static const uint8_t s_init_cmds[] = {
    0xAE,             /* display off */
    0xD5, 0x80,       /* clock divide */
    0xA8, 0x3F,       /* multiplex 1/64 */
    0xD3, 0x00,       /* display offset */
    0x40,             /* start line 0 */
    0x8D, 0x14,       /* charge pump */
    0x20, 0x00,       /* horizontal addressing */
    0xA1,             /* segment remap */
    0xC8,             /* COM scan direction */
    0xDA, 0x12,       /* COM pins */
    0x81, 0xCF,       /* contrast */
    0xD9, 0xF1,       /* pre-charge */
    0xDB, 0x40,       /* VCOMH */
    0xA4,             /* resume RAM display */
    0xA6,             /* normal display */
    0x2E,             /* disable scroll */
    0xAF              /* display on */
};

bsp_err_t mod_oled_write_cmd(mod_oled_t *oled, uint8_t cmd)
{
    uint8_t buf[2];

    if (oled == NULL) return BSP_ERR_PARAM;
    if (!oled->inited) return BSP_ERR_NOT_INIT;

    buf[0] = 0x00;   /* control byte: command */
    buf[1] = cmd;
    return bsp_i2c_write_blocking(oled->i2c, oled->addr, buf, 2u, 100u);
}

bsp_err_t mod_oled_write_data(mod_oled_t *oled, const uint8_t *data,
                              uint16_t len)
{
    uint8_t buf[129];
    uint16_t offset = 0;

    if (oled == NULL || data == NULL || len == 0u) return BSP_ERR_PARAM;
    if (!oled->inited) return BSP_ERR_NOT_INIT;

    while (offset < len) {
        uint16_t chunk = (uint16_t)(len - offset);
        if (chunk > 128u) chunk = 128u;

        buf[0] = 0x40;   /* control byte: data */
        {
            uint16_t i;
            for (i = 0; i < chunk; i++) {
                buf[1u + i] = data[offset + i];
            }
        }
        {
            bsp_err_t ret = bsp_i2c_write_blocking(oled->i2c, oled->addr,
                                                   buf, (uint16_t)(chunk + 1u),
                                                   100u);
            if (ret != BSP_OK) return ret;
        }
        offset = (uint16_t)(offset + chunk);
    }
    return BSP_OK;
}

bsp_err_t mod_oled_clear(mod_oled_t *oled)
{
    uint8_t zeros[128] = {0};
    uint8_t page;
    bsp_err_t ret;

    if (oled == NULL) return BSP_ERR_PARAM;
    if (!oled->inited) return BSP_ERR_NOT_INIT;

    for (page = 0; page < 8u; page++) {
        /* set page and column 0 */
        ret = mod_oled_write_cmd(oled, (uint8_t)(0xB0u + page));
        if (ret != BSP_OK) return ret;
        ret = mod_oled_write_cmd(oled, 0x00);
        if (ret != BSP_OK) return ret;
        ret = mod_oled_write_cmd(oled, 0x10);
        if (ret != BSP_OK) return ret;

        ret = mod_oled_write_data(oled, zeros, 128u);
        if (ret != BSP_OK) return ret;
    }
    return BSP_OK;
}

bsp_err_t mod_oled_init(mod_oled_t *oled, bsp_i2c_t *i2c, uint16_t addr)
{
    uint16_t i;
    bsp_err_t ret;

    if (oled == NULL || i2c == NULL || addr == 0u) return BSP_ERR_PARAM;

    oled->i2c = i2c;
    oled->addr = addr;
    oled->inited = 1;

    for (i = 0; i < sizeof(s_init_cmds); i++) {
        ret = mod_oled_write_cmd(oled, s_init_cmds[i]);
        if (ret != BSP_OK) {
            oled->inited = 0;
            return ret;
        }
    }

    return mod_oled_clear(oled);
}
