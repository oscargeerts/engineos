#include <stdint.h>
#include "memory.h"
#include "print.h"
#include "vesa.h"

static vbe_info_t* vbe_info_ptr = (void*)0x5000;
static vbe_mode_info_t* vbe_mode_info_ptr = (void*)0x5000;

void print_video_modes() {
    uint16_t* mode_ptr = (void*)(*(uint32_t*)(vbe_info_ptr->VideoModePtr));
    for (int i = 0; mode_ptr[i]; i++) {
        tprint_hex(mode_ptr[i]);
        tnewline();
    }
}

void print_mode_info() {
    tprint_hex(vbe_mode_info_ptr->width);
    tnewline();
    tprint_hex(vbe_mode_info_ptr->height);
    tnewline();
    tprint_hex(vbe_mode_info_ptr->bpp);
    tnewline();
    tprint_hex(vbe_mode_info_ptr->framebuffer);
    tnewline();
}

// TODO: correctly page framebuffer so this actually works
void fill_screen_white() {
    size_t framebuffer_size = vbe_mode_info_ptr->width*vbe_mode_info_ptr->height*vbe_mode_info_ptr->bpp;
    memset((void*)vbe_mode_info_ptr->framebuffer, 0xff, framebuffer_size);
}
