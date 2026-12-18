#pragma once
#include <stdint.h>

#define SCHED_LOOP_HZ 1000U
#define TASK_PERIOD_HZ(hz) (1000000U / (hz))

typedef struct {
  const char* name;
  void (*fn)(void);
  uint32_t period_us;
} task_def_t;


void scheduler_init(const task_def_t *defs, uint32_t count);
void scheduler(void);
