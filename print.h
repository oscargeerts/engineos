#pragma once
#include <stddef.h>
#include <stdint.h>
#include "kernel.h"

#define COLS 80
#define ROWS 25

int set_position(uint8_t x, uint8_t y);
int set_colour(uint8_t colour);
int tputs(char* str);
