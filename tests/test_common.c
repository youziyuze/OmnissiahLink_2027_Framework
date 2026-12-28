#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "bsp_err.h"
#include "ring_buffer.h"
#include "crc8.h"
#include "app_protocol.h"

static int failures = 0;

static void check(int cond, const char *name)
{
    if (!cond) {
        failures++;
        printf("FAIL: %s\n", name);
    } else {
        printf("PASS: %s\n", name);
    }
}

int main(void)
{
    uint8_t storage[8];
    uint8_t out;
    ring_buffer_t rb;
    app_protocol_t p;
    app_cmd_t cmd;
    uint8_t data[9] = {'1','2','3','4','5','6','7','8','9'};
    uint8_t frame[] = {0xAA, 0x55, 0x03, 0x01, 0x34, 0x12, 0x00};
    bsp_err_t ret;
    int i;

    check(ring_buffer_init(&rb, storage, sizeof(storage)) == BSP_OK,
          "ring init");
    for (i = 0; i < 7; i++) {
        check(ring_buffer_put(&rb, (uint8_t)i) == 1, "ring put");
    }
    check(ring_buffer_put(&rb, 99) == 0, "ring full");
    check(ring_buffer_available(&rb) == 7, "ring available");
    for (i = 0; i < 7; i++) {
        check(ring_buffer_get(&rb, &out) == 1 && out == (uint8_t)i,
              "ring order");
    }
    check(ring_buffer_get(&rb, &out) == 0, "ring empty");

    check(crc8_calc(data, sizeof(data)) == 0xF4u, "crc8 vector");

    frame[6] = crc8_calc(&frame[2], 4u);
    app_protocol_init(&p);
    for (i = 0; i < 6; i++) {
        ret = app_protocol_feed(&p, frame[i], &cmd);
        check(ret == BSP_ERR_EMPTY, "proto partial");
    }
    ret = app_protocol_feed(&p, frame[6], &cmd);
    check(ret == BSP_OK, "proto frame");
    check(cmd.cmd == 0x01 && cmd.value == 0x1234, "proto payload");

    app_protocol_init(&p);
    for (i = 0; i < 6; i++) (void)app_protocol_feed(&p, frame[i], &cmd);
    ret = app_protocol_feed(&p, (uint8_t)(frame[6] ^ 0xFFu), &cmd);
    check(ret == BSP_ERR_CRC, "proto crc fail");

    printf("failures=%d\n", failures);
    return failures ? 1 : 0;
}
