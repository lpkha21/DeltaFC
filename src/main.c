#include "clock.h"

volatile clock_source_t clock_source;

int main(void){
  clock_source = clock_init();
  

  
  return 0;
}
