#include <stdint.h>
#include "clock.h"

volatile clock_source_t clock_source;
int main(void){
  clock_source = clock_init();

  while(1){}
  return 0;
}

