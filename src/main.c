#include <stdint.h>
#include "clock.h"
#include "fault.h"
#include "mpu.h"
#include "gyro.h"
#include "systime.h"
#include "stm32h7xx.h"

volatile clock_source_t clock_source;
volatile gyro_status_t gyro_status;
volatile gyro_raw_t    imu;


static void gpioeSetup(void)
{
  RCC->AHB4ENR |= RCC_AHB4ENR_GPIOEEN;
  (void)RCC->AHB4ENR;
  GPIOE->MODER = (GPIOE->MODER & ~GPIO_MODER_MODE7) | GPIO_MODER_MODE7_0;
}

static void init(void)
{
  fault_init();
  mpu_init();
  SCB_EnableICache();
  SCB_EnableDCache();
  clock_source = clock_init();
  systime_init();
  gpioeSetup();
  gyro_status = gyro_init();
}


int main(void)
{

  init();
  if (gyro_status != GYRO_OK) {
    while (1) { GPIOE->BSRR = GPIO_BSRR_BS7; delay_ms(100);   /* fast blink = error */
                GPIOE->BSRR = GPIO_BSRR_BR7; delay_ms(100); }
  }
  while (1) {
    gyro_read((gyro_raw_t *)&imu);
    GPIOE->BSRR = GPIO_BSRR_BS7; delay_ms(250);
    GPIOE->BSRR = GPIO_BSRR_BR7; delay_ms(250);
  }

  // Code shouldn't return
}

