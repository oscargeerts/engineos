#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct {
    size_t xres;
    size_t yres;
    size_t stride;
} video_mode_t;

typedef struct display display_t;
struct display {
    uint32_t* framebuffer;
    size_t* framebuffer_size;
    video_mode_t* video_mode;
};

display_t* map_display();
void unmap_display(display_t* display);

void __attribute__((naked)) memset_non_temporal(void*, int, size_t);
void __attribute__((naked)) memcpy_non_temporal(void*, void*, size_t);
