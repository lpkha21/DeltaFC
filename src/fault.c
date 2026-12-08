#include <stdint.h>
#include "stm32h7xx.h"
#include "fault.h"

typedef struct {
  uint32_t magic;
  uint32_t pc, lr, xpsr;
  uint32_t cfsr, hfsr, mmfar, bfar;
} fault_info_t;

#define FAULT_MAGIC 0xDEADFA17U

__attribute__((section(".persistent_data")))
volatile fault_info_t fault_info;

void fault_init(void){
  SCB->SHCSR |= SCB_SHCSR_MEMFAULTENA_Msk |
                SCB_SHCSR_BUSFAULTENA_Msk |
                SCB_SHCSR_USGFAULTENA_Msk;
  SCB->CCR   |= SCB_CCR_DIV_0_TRP_Msk;
  __DSB();
  __ISB();
}



void fault_handler_c(uint32_t *frame)
{
  fault_info.pc    = frame[6];
  fault_info.lr    = frame[5];
  fault_info.xpsr  = frame[7];
  fault_info.cfsr  = SCB->CFSR;
  fault_info.hfsr  = SCB->HFSR;
  fault_info.mmfar = SCB->MMFAR;
  fault_info.bfar  = SCB->BFAR;
  fault_info.magic = FAULT_MAGIC;          
  
  SCB_CleanDCache();

  if (CoreDebug->DHCSR & CoreDebug_DHCSR_C_DEBUGEN_Msk) {
    __BKPT(0);                             /* debugger attached: stop here */
  }

  while(1){}
}
