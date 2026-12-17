#include <stdint.h>
#include "stm32h7xx.h"
#include "mpu.h"

/* From linker/linker.ld */
extern uint8_t dmaram_start, dmaram_end;
extern uint8_t dmarwaxi_start, dmarwaxi_end;
extern uint8_t dmarw_start, dmarw_end;

#define MPU_NUM_REGIONS 16U

/* TEX=1, C=0, B=0 -> Normal memory, non-cacheable (PM0253 section 4.6, TEX/C/B encoding table) */
#define TEX_NORMAL_NC 1U

/* An MPU region must be a power of two (>= 32 B) and its base aligned to that size.
 * Grow the size until one aligned block covers [start, end).
 * Returns the RASR SIZE field (log2(size) - 1) and writes the aligned base. */
static uint32_t mpu_fit(uint32_t start, uint32_t end, uint32_t *base)
{
  uint32_t size = 32;
  for (;;) {
    *base = start & ~(size - 1);
    if (*base + size >= end) {
      return (uint32_t)__builtin_ctz(size) - 1U;
    }
    size <<= 1;
  }
}

static void mpu_dma_region(uint32_t rnr, uint8_t *start, uint8_t *end)
{
  uint32_t s = (uint32_t)start;
  uint32_t e = (uint32_t)end;
  if (e <= s) {
    return;                              /* section empty: leave region disabled */
  }
  uint32_t base;
  uint32_t size = mpu_fit(s, e, &base);
  MPU->RBAR = ARM_MPU_RBAR(rnr, base);
  MPU->RASR = ARM_MPU_RASR(1U,                 /* XN: no code from DMA buffers */
                           ARM_MPU_AP_FULL,    /* read/write */
                           TEX_NORMAL_NC, 1U, 0U, 0U,   /* normal, shareable, not cached */
                           0U, size);
}

void mpu_init(void)
{
  /* 1. MPU off while regions are changed; finish all memory accesses first */
  __DMB();
  MPU->CTRL = 0;

  /* 2. Clear every region, so nothing is left over from before a soft reset */
  for (uint32_t r = 0; r < MPU_NUM_REGIONS; r++) {
    MPU->RNR  = r;
    MPU->RASR = 0;
  }

  /* 3. Region 0: ITCM read-only (writes -> MemManage). TCM ignores cache bits. */
  MPU->RBAR = ARM_MPU_RBAR(0U, 0x00000000U);
  MPU->RASR = ARM_MPU_RASR(0U,                 /* executable: FAST_CODE runs here */
                           ARM_MPU_AP_PRO,     /* privileged read-only, unprivileged none */
                           TEX_NORMAL_NC, 0U, 0U, 0U,
                           0U, ARM_MPU_REGION_SIZE_64KB);

  /* 4. DMA buffers: non-cacheable, so the CPU and DMA always see the same RAM */
  mpu_dma_region(1U, &dmaram_start,   &dmaram_end);
  mpu_dma_region(2U, &dmarwaxi_start, &dmarwaxi_end);
  mpu_dma_region(3U, &dmarw_start,    &dmarw_end);

  /* 5. MPU on. PRIVDEFENA: addresses outside all regions use the default map. */
  MPU->CTRL = MPU_CTRL_PRIVDEFENA_Msk | MPU_CTRL_ENABLE_Msk;
  __DSB();
  __ISB();
}
