#include <stdint.h>
#include "clock.h"
#include "fault.h"
#include "mpu.h"
#include "gyro.h"
#include "stm32h7xx.h"

volatile clock_source_t clock_source;
static volatile uint32_t ms_ticks;

void SysTick_Handler(void)
{
  ms_ticks++;
}

static void delay_ms()
{
  uint32_t start = ms_ticks;
  while( (ms_ticks - start) < 500) {}
}


static void gpioeSetup(void)
{
  RCC->AHB4ENR |= RCC_AHB4ENR_GPIOEEN;
  (void)RCC->AHB4ENR;
  GPIOE->MODER = (GPIOE->MODER & ~GPIO_MODER_MODE7) | GPIO_MODER_MODE7_0;
}

static void init(void)
{
  fault_init();
  mpu_init();
  SCB_EnableICache();
  SCB_EnableDCache();
  clock_source = clock_init();
  SysTick_Config(SystemCoreClock / 1000);
  gpioeSetup();
  gyro_init();
}


int main(void)
{

  init();

  while(1){
    GPIOE->BSRR = GPIO_BSRR_BS7;
    delay_ms();
    GPIOE->BSRR = GPIO_BSRR_BR7;
    delay_ms();
  }
  return 0;
}

