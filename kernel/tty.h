#pragma once

#include <stddef.h>

#include <efi.h>

#include "../uefi/efi_main.h"

#include <engineos/tty.h>

#define NUM_PRINT_CHARS 95

#define TTY_MAX_FONT_DATA_SIZE 0x100000

#define TTY_MAX_COLS 256
#define TTY_MAX_ROWS 64

#define TTY_NUM_DEVICE_SECTIONS 4

extern tty_t tty;

void tty_initialise(boot_info_t* boot_info);

tty_t* map_dev_tty(display_t* dp);
void unmap_dev_tty(tty_t* t);

void tty_clear(tty_t* this, uint32_t* fb);

void tty_scroll(tty_t* this, uint32_t* fb);

size_t tty_get_pos_fb_offset(tty_t* this, size_t x, size_t y);

void tty_putc_at_pos(tty_t* this, uint32_t* fb, char chr, size_t x, size_t y);

void tty_set_cursor_draw_pos(tty_t* this, size_t x, size_t y);
void tty_toggle_cursor(tty_t* this, uint32_t* fb);
void tty_enable_cursor(tty_t* this, uint32_t* fb);
void tty_disable_cursor(tty_t* this, uint32_t* fb);
