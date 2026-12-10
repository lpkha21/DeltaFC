#include "spi.h"
#include "systime.h"

#include "stm32h7xx.h"

#define SPI2_AF 5U   /* PB13/PC1/PC2 -> SPI2, AF5 (DS12110 alternate function table) */
#define SPI2_TIMEOUT_US 100U   /* 15 B @ 12.5 MHz ≈ 10 µs; plenty of margin */

static int spi2_wait(uint32_t flag, uint32_t start, uint32_t limit)
{
  while (!(SPI2->SR & flag)) {
    if ((cycles() - start) > limit) return 0;
  }
  return 1;
}
#if defined(SPI_DMA)
__attribute__((section(".DMA_RAM"))) static uint8_t spi2_dma_tx[16];
__attribute__((section(".DMA_RAM"))) static uint8_t spi2_dma_rx[16];

static void dma_init(void){
  RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;
  (void)RCC->AHB1ENR;

  // Disabling Streams
  DMA1_Stream0->CR &= ~DMA_SxCR_EN;
  while (DMA1_Stream0->CR & DMA_SxCR_EN) {}
  DMA1_Stream1->CR &= ~DMA_SxCR_EN;
  while (DMA1_Stream1->CR & DMA_SxCR_EN) {}

  DMAMUX1_Channel0->CCR = 39U;   /* spi2_rx_dma (RM0433 DMAMUX1 request table) */
  DMAMUX1_Channel1->CCR = 40U;   /* spi2_tx_dma */
  DMA1_Stream0->CR = DMA_SxCR_MINC;                     /* RX: DIR = 00 (periph → mem), byte sizes */
  DMA1_Stream1->CR = DMA_SxCR_MINC | DMA_SxCR_DIR_0;    /* TX: DIR = 01 (mem → periph) */
}
#endif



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

#if defined(SPI_DMA)
  dma_init();
#endif
}


spi_status_t spi2_transfer(const uint8_t *tx, uint8_t *rx, uint16_t len)
{
  if (len == 0U) return SPI_ERR_PARAM;   /* TSIZE = 0 means "endless transfer" on H7! */

  const uint32_t start = cycles();
  const uint32_t limit = us_to_cycles(SPI2_TIMEOUT_US);
  spi_status_t status = SPI_OK;

  SPI2->CR2 = len;
  SPI2->CR1 |= SPI_CR1_SPE;
  SPI2->CR1 |= SPI_CR1_CSTART;

  for (uint16_t i = 0; i < len; i++) {
    if (!spi2_wait(SPI_SR_TXP, start, limit)) { status = SPI_ERR_TIMEOUT; break; }
    *(volatile uint8_t *)&SPI2->TXDR = tx[i];
    if (!spi2_wait(SPI_SR_RXP, start, limit)) { status = SPI_ERR_TIMEOUT; break; }
    rx[i] = *(volatile uint8_t *)&SPI2->RXDR;
  }
  if (status == SPI_OK && !spi2_wait(SPI_SR_EOT, start, limit)) {
    status = SPI_ERR_TIMEOUT;
  }

  /* Always clean up, also on error, so the next transfer starts clean */
  SPI2->IFCR = SPI_IFCR_EOTC | SPI_IFCR_TXTFC | SPI_IFCR_MODFC
             | SPI_IFCR_OVRC | SPI_IFCR_UDRC;
  SPI2->CR1 &= ~SPI_CR1_SPE;
  return status;
}
