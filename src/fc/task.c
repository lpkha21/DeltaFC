#include "task.h"
#include "led.h"
#include "scheduler.h"
#include "rx.h"

static void task_led(void)
{
  led_toggle();
}


static void task_rx(void)
{
  rx_update();
}

const task_def_t tasks[] = {{"RX", task_rx, TASK_PERIOD_HZ(1000)},
                            {"LED", task_led, TASK_PERIOD_HZ(4)},
                                                                };
const uint32_t task_count = sizeof(tasks) / sizeof(tasks[0]);

