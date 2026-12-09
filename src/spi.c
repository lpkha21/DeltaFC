#include "spi.h"

#include "stm32h7xx.h"

#define SPI2_AF 5U   /* PB13/PC1/PC2 -> SPI2, AF5 (DS12110 alternate function table) */

void spi2_init(void){
  RCC->AHB4ENR |= RCC_AHB4ENR_GPIOCEN | RCC_AHB4ENR_GPIOBEN;
  (void)RCC->AHB4ENR;

  /* Chip selects: drive high (deselected) BEFORE switching to output,
   * so no device on the shared bus ever sees CS low by accident. */
  GPIOB->BSRR  = GPIO_BSRR_BS12 | GPIO_BSRR_BS14 | GPIO_BSRR_BS15;
  GPIOB->MODER = (GPIOB->MODER & ~(GPIO_MODER_MODE12 | GPIO_MODER_MODE14 | GPIO_MODER_MODE15))
               | GPIO_MODER_MODE12_0 | GPIO_MODER_MODE14_0 | GPIO_MODER_MODE15_0;   /* 01 = output */

  /* PB13 SCK: AF5, high speed, then hand the pin to SPI2 */
  GPIOB->AFR[1]  = (GPIOB->AFR[1] & ~GPIO_AFRH_AFSEL13) | (SPI2_AF << GPIO_AFRH_AFSEL13_Pos);
  GPIOB->OSPEEDR = (GPIOB->OSPEEDR & ~GPIO_OSPEEDR_OSPEED13) | GPIO_OSPEEDR_OSPEED13_1;     /* 10 = high */
  GPIOB->MODER   = (GPIOB->MODER & ~GPIO_MODER_MODE13) | GPIO_MODER_MODE13_1;             /* 10 = AF */

  /* PC1 MOSI, PC2 MISO: AF5; MOSI high speed (MISO is an input, speed has no effect) */
  GPIOC->AFR[0]  = (GPIOC->AFR[0] & ~(GPIO_AFRL_AFSEL1 | GPIO_AFRL_AFSEL2))
                 | (SPI2_AF << GPIO_AFRL_AFSEL1_Pos) | (SPI2_AF << GPIO_AFRL_AFSEL2_Pos);
  GPIOC->OSPEEDR = (GPIOC->OSPEEDR & ~GPIO_OSPEEDR_OSPEED1) | GPIO_OSPEEDR_OSPEED1_1;
  GPIOC->MODER   = (GPIOC->MODER & ~(GPIO_MODER_MODE1 | GPIO_MODER_MODE2))
                 | GPIO_MODER_MODE1_1 | GPIO_MODER_MODE2_1;


  // Enable SPI2 Clock
  RCC->APB1LENR |= RCC_APB1LENR_SPI2EN; 
  (void)RCC->APB1LENR;

  SPI2->CR1 |= SPI_CR1_SSI;
  // SPI2 config
  SPI2->CFG1 = (SPI2->CFG1 & ~(SPI_CFG1_MBR | SPI_CFG1_DSIZE | SPI_CFG1_FTHLV)) 
                  | (2U << SPI_CFG1_MBR_Pos) | (7U << SPI_CFG1_DSIZE_Pos);

  SPI2->CFG2 = SPI_CFG2_AFCNTR | SPI_CFG2_SSM | SPI_CFG2_MASTER;
  SPI2->IFCR = SPI_IFCR_MODFC;
}
void spi2_transfer(const uint8_t *tx, uint8_t *rx, uint16_t len){
  SPI2->CR2 = len;
  SPI2->CR1 |= SPI_CR1_SPE;
  SPI2->CR1 |= SPI_CR1_CSTART;

  for(uint16_t i = 0; i < len; i++){
    while (!(SPI2->SR & SPI_SR_TXP));
    *(volatile uint8_t *)&SPI2->TXDR = tx[i];
    while (!(SPI2->SR & SPI_SR_RXP));
    rx[i] = *(volatile uint8_t*)&SPI2->RXDR;
  }

  while (!(SPI2->SR & SPI_SR_EOT));

  SPI2->IFCR = SPI_IFCR_EOTC | SPI_IFCR_TXTFC;
  SPI2->CR1 &= ~SPI_CR1_SPE;
}
