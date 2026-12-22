#include <stdint.h>
#include "clock.h"
#include "fault.h"
#include "mpu.h"
#include "gyro.h"
#include "systime.h"
#include "stm32h7xx.h"
#include "scheduler.h"
#include "led.h"
#include "task.h"
#include "uart.h"


volatile clock_source_t clock_source;
volatile gyro_status_t gyro_status;



static void init(void)
{
  fault_init();
  mpu_init();
  SCB_EnableICache();
  SCB_EnableDCache();
  clock_source = clock_init();
  systime_init();
  led_init();
  gyro_status = gyro_init();
  uart1_init();
  scheduler_init(tasks, task_count);
}


int main(void)
{

  init();
  if (gyro_status != GYRO_OK) {
    /* fast blink = error */
    while (1) { 
      led_toggle(); 
      delay_ms(100);   
      led_toggle(); 
      delay_ms(100); 
    }
  }

  while (1) {
    scheduler();
  }

  // Code shouldn't return
}

