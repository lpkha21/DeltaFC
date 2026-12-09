#pragma once
#include <stdint.h>

void spi2_init(void);
void spi2_transfer(const uint8_t *tx, uint8_t *rx, uint16_t len);
