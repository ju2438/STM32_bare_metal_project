#ifndef BUTTONS_H
#define BUTTONS_H
#include "buttons.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include "CMSIS/Device/ST/STM32L4xx/Include/stm32l4xx.h"
#include "led.h"

void EXTI15_10_IRQHandler(void);
void button_init(void);

#endif