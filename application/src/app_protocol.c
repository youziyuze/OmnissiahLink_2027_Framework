#include "app_protocol.h"
#include "crc8.h"

enum {
    PROTO_WAIT_AA = 0,
    PROTO_WAIT_55,
    PROTO_WAIT_LEN,
    PROTO_WAIT_DATA,
    PROTO_WAIT_CRC
};

void app_protocol_init(app_protocol_t *p)
{
    if (p == NULL) return;
    p->state = PROTO_WAIT_AA;
    p->len = 0;
    p->idx = 0;
    {
        uint8_t i;
        for (i = 0; i < sizeof(p->data); i++) p->data[i] = 0;
    }
}

bsp_err_t app_protocol_feed(app_protocol_t *p, uint8_t byte,
                            app_cmd_t *out)
{
    if (p == NULL || out == NULL) return BSP_ERR_PARAM;

    switch (p->state) {
    case PROTO_WAIT_AA:
        if (byte == 0xAA) p->state = PROTO_WAIT_55;
        break;

    case PROTO_WAIT_55:
        if (byte == 0x55) p->state = PROTO_WAIT_LEN;
        else if (byte == 0xAA) p->state = PROTO_WAIT_55;
        else p->state = PROTO_WAIT_AA;
        break;

    case PROTO_WAIT_LEN:
        if (byte != 3u) {
            p->state = PROTO_WAIT_AA;
            return BSP_ERR_PARAM;
        }
        p->len = byte;
        p->idx = 0;
        p->state = PROTO_WAIT_DATA;
        break;

    case PROTO_WAIT_DATA:
        p->data[p->idx++] = byte;
        if (p->idx >= p->len) p->state = PROTO_WAIT_CRC;
        break;

    case PROTO_WAIT_CRC:
        {
            uint8_t crc_data[9];
            uint8_t crc;
            uint8_t i;

            crc_data[0] = p->len;
            for (i = 0; i < p->len; i++) crc_data[1u + i] = p->data[i];
            crc = crc8_calc(crc_data, (size_t)p->len + 1u);

            p->state = PROTO_WAIT_AA;
            if (crc != byte) return BSP_ERR_CRC;

            out->cmd = p->data[0];
            out->value = (int16_t)((uint16_t)p->data[1] |
                                   ((uint16_t)p->data[2] << 8));
            return BSP_OK;
        }

    default:
        p->state = PROTO_WAIT_AA;
        break;
    }

    return BSP_ERR_EMPTY;
}
