#ifndef TIMERS_H
#define TIMERS_H

#include <stdint.h>
#include "stm32l475xx.h"
#include "led.h"

extern volatile rgb_color trame_desiree[64];
extern volatile int ligne;

void TIM2_IRQHandler(void);

void timer_init(int max_us);

#endif