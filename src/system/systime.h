#pragma once
#include <stdint.h>

void      systime_init(void);
uint32_t  millis(void);
uint32_t  cycles(void);
uint32_t  us_to_cycles(uint32_t us);
void      delay_us(uint32_t us);
void      delay_ms(uint32_t ms);
