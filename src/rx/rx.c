#include "rx.h"
#include "crsf.h"
#include "platform.h"
#include "uart.h"
#include "systime.h"

#define RX_FAILSAFE_MS 250

FAST_DATA rx_state_t rx_state = {.failsafe = true};

void rx_update(void)
{
  uint8_t b;
  uint16_t raw[CRSF_NUM_CHANNELS];

  while(uart1_read(&b)) {
    if (crsf_parse_byte(b, raw)) {
      for (int i = 0; i < CRSF_NUM_CHANNELS; i++) {
        rx_state.ch_us[i] = 1500 + ((int32_t)raw[i] - 992) * 5 / 8;
      }
      rx_state.last_frame_ms = millis();
      rx_state.failsafe = false;
    }
  }

  if (millis() - rx_state.last_frame_ms > RX_FAILSAFE_MS) {
    rx_state.failsafe = true;
  }
}

