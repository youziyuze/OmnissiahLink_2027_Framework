#ifndef BSP_SPI_H
#define BSP_SPI_H

#include <stdint.h>
#include "bsp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct bsp_spi bsp_spi_t;
typedef void (*bsp_spi_done_cb_t)(bsp_spi_t *spi, bsp_err_t result, void *user);

struct bsp_spi {
    void *handle;
    uint8_t inited;
    volatile uint8_t busy;
    volatile bsp_err_t last_error;
    bsp_spi_done_cb_t done_cb;
    void *user;
};

bsp_err_t bsp_spi_init(bsp_spi_t *spi, void *handle);
bsp_err_t bsp_spi_transfer_blocking(bsp_spi_t *spi,
                                    const uint8_t *tx, uint8_t *rx,
                                    uint16_t len, uint32_t timeout_ms);
bsp_err_t bsp_spi_transfer_dma(bsp_spi_t *spi,
                               const uint8_t *tx, uint8_t *rx,
                               uint16_t len);
bsp_err_t bsp_spi_abort(bsp_spi_t *spi);
uint8_t bsp_spi_is_busy(const bsp_spi_t *spi);
void bsp_spi_set_done_callback(bsp_spi_t *spi,
                               bsp_spi_done_cb_t cb, void *user);
bsp_err_t bsp_spi_get_last_error(const bsp_spi_t *spi);

#ifdef __cplusplus
}
#endif

#endif
