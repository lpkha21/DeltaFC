#include "gyro.h"
#include "spi.h"
#include "stm32h7xx.h"

volatile uint8_t whoami;

void gyro_init(void)
{
  spi2_init();

  uint8_t tx[2] = { 0x75 | 0x80, 0x00 };
  uint8_t rx[2];

  // cs low
  GPIOB->BSRR = GPIO_BSRR_BR14;
  spi2_transfer(tx, rx, 2);
  GPIOB->BSRR = GPIO_BSRR_BS14;
  
  whoami = rx[1];

}
