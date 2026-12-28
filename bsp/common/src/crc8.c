#include "crc8.h"

uint8_t crc8_update(uint8_t crc, uint8_t data)
{
    uint8_t i;

    crc ^= data;
    for (i = 0; i < 8u; i++) {
        if (crc & 0x80u) {
            crc = (uint8_t)((crc << 1) ^ 0x07u);
        } else {
            crc = (uint8_t)(crc << 1);
        }
    }
    return crc;
}

uint8_t crc8_calc(const uint8_t *data, size_t len)
{
    uint8_t crc = 0;
    size_t i;

    if (data == 0) return 0;
    for (i = 0; i < len; i++) {
        crc = crc8_update(crc, data[i]);
    }
    return crc;
}
