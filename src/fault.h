#pragma once
#include <stdint.h>

void fault_init(void);

void fault_handler_c(uint32_t *frame);
