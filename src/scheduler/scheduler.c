#include "scheduler.h"
#include "core.h"
#include "systime.h"
#include "platform.h"

#define SCHED_SPIN_US 5U /* busy waiting*/

static FAST_DATA_ZERO_INIT uint32_t period_cycles;
static FAST_DATA_ZERO_INIT uint32_t spin_cycles;
static FAST_DATA_ZERO_INIT uint32_t next_tick;

FAST_DATA_ZERO_INIT  volatile uint32_t sched_late_max;
FAST_DATA_ZERO_INIT  volatile uint32_t sched_skipped;

void scheduler_init(void) 
{
  period_cycles = us_to_cycles(1000000U / SCHED_LOOP_HZ);
  spin_cycles   = us_to_cycles(SCHED_SPIN_US);
  next_tick     = cycles() + period_cycles;
}

void scheduler(void)
{
  int32_t remaining = (int32_t)(next_tick - cycles());

  if (remaining < -(int32_t)period_cycles) {
    uint32_t missed = (uint32_t)(-remaining) / period_cycles;
    next_tick += (missed + 1U) * period_cycles;
    sched_skipped += missed;
    remaining = (int32_t)(next_tick - cycles());
  }

  if (remaining < (int32_t)spin_cycles) {
    while ((int32_t)(next_tick - cycles()) > 0) {}

    uint32_t late = cycles() - next_tick;
    if (late > sched_late_max) sched_late_max = late;

    core_flight_loop();
    next_tick += period_cycles;
    return;
  }
}
