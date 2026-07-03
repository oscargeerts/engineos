#pragma once

#include <stddef.h>
#include <stdint.h>

#include <efi.h>

#include "../root/include/engineos/display.h"

#define DISPLAY_NUM_DEVICE_SECTIONS 2

extern uint32_t* framebuffer;
extern video_mode_t video_mode;
extern display_t display;

void framebuffer_initialise(EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* gop_mode);

display_t* map_display();
void unmap_display(display_t* display);

void __attribute__((naked)) fb_memset_non_temporal(void*, uint8_t, size_t);
void __attribute__((naked)) fb_memcpy_non_temporal(void*, void*, size_t);
