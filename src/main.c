#include <stdint.h>
#include "clock.h"
#include "fault.h"


volatile clock_source_t clock_source;
int main(void){
  fault_init();
  clock_source = clock_init();

  while(1){}
  return 0;
}

