#pragma once
#include <stdint.h>
#include <stdbool.h>

#define CRSF_NUM_CHANNELS 16
bool crsf_parse_byte(uint8_t b, uint16_t ch[CRSF_NUM_CHANNELS]);
