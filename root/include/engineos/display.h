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

    void (*fb_memset_non_temporal)(void*, uint8_t, size_t);
    void (*fb_memcpy_non_temporal)(void*, void*, size_t);
};

display_t* map_display();
void unmap_display(display_t* display);
