#pragma once
#include <stdbool.h>
#include <stdint.h>

#define UART1_BAUD 420000U

void uart1_init(void);
bool uart1_read(uint8_t *b);
