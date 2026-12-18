#pragma once
#include <stdint.h>

#define SCHED_LOOP_HZ 1000U

void scheduler_init(void);
void scheduler(void);
