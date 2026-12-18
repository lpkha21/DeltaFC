#include "scheduler.h"
#include "core.h"
#include "systime.h"
#include "platform.h"
#include "led.h"

#define SCHED_SPIN_US 5U /* busy waiting*/
#define SCHED_MAX_TASKS 16U

static FAST_DATA_ZERO_INIT uint32_t period_cycles;
static FAST_DATA_ZERO_INIT uint32_t spin_cycles;
static FAST_DATA_ZERO_INIT uint32_t next_tick;

FAST_DATA_ZERO_INIT  volatile uint32_t sched_late_max;
FAST_DATA_ZERO_INIT  volatile uint32_t sched_skipped;

typedef struct {
  const task_def_t *def;
  uint32_t period_cycles;
  uint32_t last_run;
  uint32_t est_cycles;
  uint32_t max_cycles;
} task_state_t;



static FAST_DATA_ZERO_INIT task_state_t task_state[SCHED_MAX_TASKS];
static FAST_DATA_ZERO_INIT uint32_t num_tasks;

void scheduler_init(const task_def_t *defs, uint32_t count) 
{
  if (count > SCHED_MAX_TASKS) {
    /* fast blink = error */
    while (1) { 
      led_toggle(); 
      delay_ms(100);   
      led_toggle(); 
      delay_ms(100); 
    }
  }

  period_cycles = us_to_cycles(1000000U / SCHED_LOOP_HZ);
  spin_cycles   = us_to_cycles(SCHED_SPIN_US);

  num_tasks = count;
  uint32_t now = cycles();
  for(uint32_t i = 0; i < count; i++){
    task_state[i].def = &defs[i];
    task_state[i].period_cycles = us_to_cycles(defs[i].period_us);
    task_state[i].last_run = now;
  } 

  next_tick = cycles() + period_cycles;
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

  for(uint32_t i = 0; i < num_tasks; i++){
    task_state_t *t = &task_state[i];
    uint32_t now = cycles();

    if ((int32_t)(now - t->last_run) < (int32_t)t->period_cycles){
      continue;
    }

    if ((int32_t)(t->est_cycles + spin_cycles) >= remaining){
      continue;
    }

    t->def->fn();
    uint32_t took = cycles() - now;
    t->last_run = now;

    if (took > t->est_cycles) {
      t->est_cycles = took;
    } else {
      t->est_cycles -= (t->est_cycles - took) >> 6;
    }

    if (took > t->max_cycles) {
      t->max_cycles = took;
    }

    return;
  }

}
