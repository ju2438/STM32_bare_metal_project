#ifndef UART_H
#define UART_H

#include "CMSIS/Device/ST/STM32L4xx/Include/stm32l4xx.h"
#include <string.h>
#include <stdbool.h>
#include "matrix.h"

#define APB_CLOCK_HZ 80000000 //hertz
#define BAUDRATE 115200 //Bauds

extern volatile rgb_color trame_desiree[64];

void USART1_IRQHandler(void);

void uart_init();

void uart_putchar(uint8_t c);

uint8_t uart_getchar();

uint32_t read_bite(uint32_t registre, int position);

void uart_puts(const char *s);

void uart_gets(char *s, size_t size);

#endif