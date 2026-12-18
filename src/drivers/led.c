#include "led.h"
#include "stm32h7xx.h"


void led_init(void)
{
  RCC->AHB4ENR |= RCC_AHB4ENR_GPIOEEN;
  (void)RCC->AHB4ENR;
  GPIOE->MODER = (GPIOE->MODER & ~(GPIO_MODER_MODE7 | GPIO_MODER_MODE8)) | (GPIO_MODER_MODE7_0 | GPIO_MODER_MODE8_0);
}

// PE7 controlling
void led_set(int on)
{
  GPIOE->BSRR = on ? GPIO_BSRR_BS7 : GPIO_BSRR_BR7; 
}

// PE7 controlling
void led_toggle(void)
{
  GPIOE->ODR ^= GPIO_ODR_OD7;
}
