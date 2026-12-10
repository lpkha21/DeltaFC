#include "systime.h"
#include "stm32h7xx.h"

static volatile uint32_t ms_ticks;
static uint32_t cycles_per_us;

void SysTick_Handler(void) { ms_ticks++; }

void systime_init(void)
{
  cycles_per_us = SystemCoreClock / 1000000U;
  SysTick_Config(SystemCoreClock / 1000U);

  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;   /* power the DWT unit */
  DWT->LAR = 0xC5ACCE55U;                           /* Cortex-M7: unlock DWT writes */
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;              /* start the cycle counter */
}

uint32_t millis(void)              { return ms_ticks; }
uint32_t cycles(void)              { return DWT->CYCCNT; }
uint32_t us_to_cycles(uint32_t us) { return us * cycles_per_us; }

void delay_us(uint32_t us)
{
  uint32_t start = DWT->CYCCNT;
  uint32_t wait  = us * cycles_per_us;
  while ((DWT->CYCCNT - start) < wait) {}           /* unsigned math handles wrap */
}

void delay_ms(uint32_t ms)
{
  while (ms--) delay_us(1000U);
}

