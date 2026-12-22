#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "crsf.h"

typedef struct {
  bool failsafe;
  int32_t ch_us[CRSF_NUM_CHANNELS];
  uint32_t last_frame_ms;  
} rx_state_t;

extern rx_state_t rx_state;
void rx_update(void);
