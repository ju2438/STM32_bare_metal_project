#ifndef MATRIX_H
#define MATRIX_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "matrix.h"
#include "stm32l4xx.h"

typedef struct {
  uint8_t r;
  uint8_t g;
  uint8_t b;
} rgb_color;

void test_pixels();

void affiche_image();

void affiche_rien();

void send_pixel(const rgb_color pixel);

void matrix_init();

void pulse_SCK();

void pulse_LAT();

void deactivate_rows();

void activate_row(int row);

uint8_t get_bit(uint8_t byte, int bit);

void send_byte(uint8_t val);

void mat_set_row(int row, const rgb_color *val);

void init_bank0();

#endif










