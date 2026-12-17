#pragma once

#include <stddef.h>
#include <stdint.h>

#include <efi.h>
#include <engineos/display.h>

#define DISPLAY_NUM_DEVICE_SECTIONS 1

extern uint32_t* framebuffer;
extern video_mode_t video_mode;
extern display_t display;

void display_initialise();

display_t* map_dev_display();
void unmap_dev_display(display_t* dp);
