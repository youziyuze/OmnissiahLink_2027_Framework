#ifndef CRC8_H
#define CRC8_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* CRC-8/ATM: poly=0x07, init=0x00, no reflection, xorout=0x00 */
uint8_t crc8_calc(const uint8_t *data, size_t len);
uint8_t crc8_update(uint8_t crc, uint8_t data);

#ifdef __cplusplus
}
#endif

#endif
