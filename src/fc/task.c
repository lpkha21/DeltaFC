#include "task.h"
#include "led.h"
#include "scheduler.h"

static void task_led(void)
{
  led_toggle();
}

const task_def_t tasks[] = { {"LED", task_led, TASK_PERIOD_HZ(4)}};
const uint32_t task_count = sizeof(tasks) / sizeof(tasks[0]);

