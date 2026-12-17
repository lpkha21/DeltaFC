#pragma once

/*
 * Memory placement (sections defined in linker/linker.ld).
 *
 *   FAST_*   DTCM 0x20000000: 0 wait states, never cached, NOT reachable by DMA1/DMA2
 *   FAST_CODE ITCM 0x00000000: copied from flash at boot, read-only via MPU region 0
 *   DMA_*    AXI SRAM, non-cacheable via MPU region 1 (dmaram_start..dmaram_end)
 *   PERSISTENT  AXI SRAM, neither zeroed nor loaded: survives a soft reset
 */

/* Hot flight-loop data */
#define FAST_DATA_ZERO_INIT  __attribute__((section(".fastram_bss"),  aligned(4)))
#define FAST_DATA            __attribute__((section(".fastram_data"), aligned(4)))

/* Hot flight-loop code */
#define FAST_CODE            __attribute__((section(".tcm_code")))

/* DMA buffers: 32-byte aligned = one cache line each */
#define DMA_DATA_ZERO_INIT   __attribute__((section(".dmaram_bss"),  aligned(32)))
#define DMA_DATA             __attribute__((section(".dmaram_data"), aligned(32)))
#define DMA_RAM              __attribute__((section(".DMA_RAM"),     aligned(32)))

/* Survives reset (fault record) */
#define PERSISTENT           __attribute__((section(".persistent_data"), aligned(4)))
