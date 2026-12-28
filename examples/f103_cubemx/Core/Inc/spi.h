#ifndef __SPI_H__
#define __SPI_H__

#include "main.h"

extern SPI_HandleTypeDef hspi1;
extern DMA_HandleTypeDef hdma_spi1_tx;
extern DMA_HandleTypeDef hdma_spi1_rx;

void MX_SPI1_Init(void);

#endif /* __SPI_H__ */
