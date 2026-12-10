#pragma once
#include <stdint.h>

typedef enum {
  SPI_OK = 0,
  SPI_ERR_TIMEOUT,
  SPI_ERR_PARAM,
} spi_status_t;

void spi2_init(void);
spi_status_t spi2_transfer(const uint8_t *tx, uint8_t *rx, uint16_t len);



#if defined(SPI_DMA)
void spi2_transfer_dma(const uint8_t *tx, uint8_t *rx, uint16_t len);
#endif
