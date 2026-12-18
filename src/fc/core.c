#include "core.h"
#include "gyro.h"
#include "platform.h"

FAST_DATA_ZERO_INIT gyro_raw_t imu;

FAST_DATA_ZERO_INIT volatile uint32_t core_loop_count;
FAST_DATA_ZERO_INIT volatile uint32_t core_gyro_errors;



void core_flight_loop(void)
{
  if (gyro_read(&imu) != GYRO_OK) {
    core_gyro_errors++;
  }

  core_loop_count++;
}
