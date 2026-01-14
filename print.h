#pragma once
#include <stddef.h>
#include <stdint.h>
#include "kernel.h"

#define COLS 80
#define ROWS 25

uint16_t get_position();
int set_position(uint8_t x, uint8_t y);
void set_colour(uint8_t colour);
void tclear();
void tscroll();
void tnewline();
int tputs(char* str);
void tprint_hex(uint64_t n);
