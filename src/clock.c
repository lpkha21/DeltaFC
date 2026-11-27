#include "clock.h"
#include "stm32h7xx.h"

/*
 * Clock tree (RM0433 section 8, RCC):
 *
 *   HSE  8 MHz / M=1 --+
 *                      +--> 8 MHz --> PLL1 VCO x N=100 = 800 MHz
 *   HSI 64 MHz / M=8 --+                 |
 *                                        +-- /P=2 --> 400 MHz  SYSCLK (CPU)
 *                                        +-- /Q=8 --> 100 MHz  SPI1/2/3 kernel clock (default source)
 *                                        +-- /R=2 --> 400 MHz  (unused)
 *
 *   CPU      sys_ck / D1CPRE 1 = 400 MHz
 *   AXI/AHB  / HPRE 2          = 200 MHz  (max 200 at VOS1)
 *   APB1..4  / 2               = 100 MHz  (max 100 at VOS1)
 *
 * Both sources give the same 8 MHz PLL input, so only DIVM differs.
 */
#define PLL1_M_HSE  1U
#define PLL1_M_HSI  8U
#define PLL1_N      100U
#define PLL1_P      2U
#define PLL1_Q      8U
#define PLL1_R      2U

/* PLL1RGE: 3 = 8..16 MHz input range. PLL1VCOSEL stays 0 (wide VCO). */
#define PLL1_RGE_8_16MHZ  3U

/* Flash at VOS1 with 200 MHz AXI clock: 2 wait states, WRHIGHFREQ = 2
 * (RM0433 Table 17, row "185 MHz..210 MHz"). */
#define FLASH_WS            2U
#define FLASH_WRHIGHFREQ    2U

/* Busy-wait budget for HSE startup. Running from HSI at 64 MHz this is
 * roughly 50-100 ms; an 8 MHz crystal normally starts in ~2 ms. */
#define HSE_STARTUP_LOOPS   0x80000U

static int hse_start(void)
{
  RCC->CR |= RCC_CR_HSEON;

  uint32_t loops = HSE_STARTUP_LOOPS;
  while (((RCC->CR & RCC_CR_HSERDY) == 0U) && (--loops != 0U)) {
  }

  if ((RCC->CR & RCC_CR_HSERDY) == 0U) {
    RCC->CR &= ~RCC_CR_HSEON; 
    return 0;
  }
  return 1;
}

clock_source_t clock_init(void)
{
  clock_source_t source;

  /* 1. Core voltage to Scale 1 before raising the frequency (PWR_D3CR.VOS = 11).
   *    The LDO supply itself was already selected by ExitRun0Mode in startup. */
  MODIFY_REG(PWR->D3CR, PWR_D3CR_VOS, PWR_D3CR_VOS_1 | PWR_D3CR_VOS_0);
  while ((PWR->D3CR & PWR_D3CR_VOSRDY) == 0U) {
  }

  /* 2. Clock source for PLL1: try the crystal, fall back to HSI. */
  if (hse_start()) {
    source = CLOCK_SOURCE_HSE;
  } else {
    source = CLOCK_SOURCE_HSI;
    /* make sure HSI really is 64 MHz (HSIDIV = /1) */
    MODIFY_REG(RCC->CR, RCC_CR_HSIDIV, 0U);
    while ((RCC->CR & RCC_CR_HSIDIVF) == 0U) {
    }
  }

  /* 3. PLL1 must be off while it is configured (SystemInit left it off). */
  RCC->CR &= ~RCC_CR_PLL1ON;
  while ((RCC->CR & RCC_CR_PLL1RDY) != 0U) {
  }

  MODIFY_REG(RCC->PLLCKSELR,
             RCC_PLLCKSELR_PLLSRC | RCC_PLLCKSELR_DIVM1,
             ((source == CLOCK_SOURCE_HSE) ? RCC_PLLCKSELR_PLLSRC_HSE
                                           : RCC_PLLCKSELR_PLLSRC_HSI) |
             (((source == CLOCK_SOURCE_HSE) ? PLL1_M_HSE : PLL1_M_HSI)
              << RCC_PLLCKSELR_DIVM1_Pos));

  MODIFY_REG(RCC->PLLCFGR,
             RCC_PLLCFGR_PLL1RGE | RCC_PLLCFGR_PLL1VCOSEL | RCC_PLLCFGR_PLL1FRACEN,
             (PLL1_RGE_8_16MHZ << RCC_PLLCFGR_PLL1RGE_Pos));
  RCC->PLLCFGR |= RCC_PLLCFGR_DIVP1EN | RCC_PLLCFGR_DIVQ1EN | RCC_PLLCFGR_DIVR1EN;

  RCC->PLL1DIVR = ((PLL1_N - 1U) << RCC_PLL1DIVR_N1_Pos) |
                  ((PLL1_P - 1U) << RCC_PLL1DIVR_P1_Pos) |
                  ((PLL1_Q - 1U) << RCC_PLL1DIVR_Q1_Pos) |
                  ((PLL1_R - 1U) << RCC_PLL1DIVR_R1_Pos);
  RCC->PLL1FRACR = 0U;

  RCC->CR |= RCC_CR_PLL1ON;
  while ((RCC->CR & RCC_CR_PLL1RDY) == 0U) {
  }

  /* 4. Flash wait states for the new AXI clock, set BEFORE switching up. */
  MODIFY_REG(FLASH->ACR,
             FLASH_ACR_LATENCY | FLASH_ACR_WRHIGHFREQ,
             (FLASH_WS << FLASH_ACR_LATENCY_Pos) |
             (FLASH_WRHIGHFREQ << FLASH_ACR_WRHIGHFREQ_Pos));
  while ((FLASH->ACR & FLASH_ACR_LATENCY) != (FLASH_WS << FLASH_ACR_LATENCY_Pos)) {
  }

  /* 5. Bus prescalers, also before switching up. */
  RCC->D1CFGR = RCC_D1CFGR_D1CPRE_DIV1 | RCC_D1CFGR_HPRE_DIV2 | RCC_D1CFGR_D1PPRE_DIV2;
  RCC->D2CFGR = RCC_D2CFGR_D2PPRE1_DIV2 | RCC_D2CFGR_D2PPRE2_DIV2;
  RCC->D3CFGR = RCC_D3CFGR_D3PPRE_DIV2;

  /* 6. Switch SYSCLK to PLL1 P output. */
  MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL1);
  while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL1) {
  }

  /* 7. Let SystemCoreClock (and SystemD2Clock) reflect the new setting. */
  SystemCoreClockUpdate();

  return source;
}
