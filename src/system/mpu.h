#pragma once

/* Configure the Cortex-M7 MPU:
 *   region 0: ITCM 0x00000000, 64 KB, privileged read-only, executable
 *   region 1: .dmaram_data/.dmaram_bss/.DMA_RAM (AXI SRAM)  non-cacheable
 *   region 2: .DMA_RW_AXI (AXI SRAM)                         non-cacheable
 *   region 3: .DMA_RW_D2 (D2 SRAM)                           non-cacheable
 * Empty DMA sections are skipped. Must run before the data cache is enabled. */
void mpu_init(void);
