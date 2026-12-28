#include "mod_gray.h"
#include <stddef.h>

static uint8_t parse_line(const char *line, uint16_t out[8])
{
    const char *p = line;
    uint8_t n = 0;

    if (p[0] != '$' || p[1] != 'A') return 0;

    while (*p != '\0' && n < 8u) {
        uint32_t value = 0;
        uint8_t digits = 0;

        while (*p != '\0' && *p != ':') p++;
        if (*p == '\0') break;
        p++;

        while (*p >= '0' && *p <= '9') {
            value = value * 10u + (uint32_t)(*p - '0');
            p++;
            digits++;
        }
        if (digits == 0u) return 0;

        out[n++] = (uint16_t)(value > 65535u ? 65535u : value);

        while (*p != '\0' && *p != ',' && *p != '#') p++;
        if (*p == ',') p++;
    }

    return (uint8_t)(n == 8u);
}

bsp_err_t mod_gray_init(mod_gray_t *gray, bsp_uart_t *uart)
{
    uint8_t i;

    if (gray == NULL || uart == NULL) return BSP_ERR_PARAM;

    gray->uart = uart;
    for (i = 0; i < 8u; i++) gray->raw[i] = 0;
    gray->valid = 0;
    gray->inited = 1;
    gray->line_len = 0;
    return BSP_OK;
}

bsp_err_t mod_gray_process(mod_gray_t *gray)
{
    uint8_t byte;
    uint8_t got_frame = 0;

    if (gray == NULL) return BSP_ERR_PARAM;
    if (!gray->inited) return BSP_ERR_NOT_INIT;

    while (bsp_uart_read(gray->uart, &byte) == BSP_OK) {
        if (byte == '$') {
            gray->line_len = 0;
        }

        if (gray->line_len < (uint8_t)(sizeof(gray->line) - 1u)) {
            gray->line[gray->line_len++] = (char)byte;
        } else {
            gray->line_len = 0;
            continue;
        }

        if (byte == '#') {
            uint16_t tmp[8];
            gray->line[gray->line_len] = '\0';
            if (parse_line(gray->line, tmp) != 0u) {
                uint8_t i;
                for (i = 0; i < 8u; i++) gray->raw[i] = tmp[i];
                gray->valid = 1;
                got_frame = 1;
            }
            gray->line_len = 0;
        }
    }

    return (got_frame != 0u) ? BSP_OK : BSP_ERR_EMPTY;
}

void mod_gray_invalidate(mod_gray_t *gray)
{
    if (gray == NULL) return;
    gray->valid = 0;
}

bsp_err_t mod_gray_get(const mod_gray_t *gray, uint16_t raw[8],
                       uint8_t *valid)
{
    uint8_t i;

    if (gray == NULL || raw == NULL || valid == NULL) return BSP_ERR_PARAM;
    if (!gray->inited) return BSP_ERR_NOT_INIT;

    for (i = 0; i < 8u; i++) raw[i] = gray->raw[i];
    *valid = gray->valid;
    return (gray->valid != 0u) ? BSP_OK : BSP_ERR_EMPTY;
}
