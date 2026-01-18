#include <stdint.h>
#include "memory.h"
#include "print.h"
#include "vesa.h"
#include "io.h"

static vbe_info_t* vbe_info_ptr = (void*)0x5000;
static vbe_mode_info_t* vbe_mode_info_ptr = (void*)0x6000;

void print_video_modes() {
    uint16_t* mode_ptr = (void*)(uint64_t)(*(uint32_t*)(vbe_info_ptr->VideoModePtr));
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
    tprint_hex(vbe_mode_info_ptr->pitch);
    tnewline();
    tprint_hex(vbe_mode_info_ptr->bpp);
    tnewline();
    tprint_hex(vbe_mode_info_ptr->framebuffer);
    tnewline();
}

// TODO: correctly page framebuffer so this actually works
void fill_screen_white() {
    size_t framebuffer_size = vbe_mode_info_ptr->width*vbe_mode_info_ptr->height*vbe_mode_info_ptr->bpp;
    //*(uint64_t*)vbe_mode_info_ptr->framebuffer = 0xffffffffffffffff;
    memset((void*)(uint64_t)vbe_mode_info_ptr->framebuffer, 0xff, 0x4000);//framebuffer_size);
}

uint16_t read_BGA_register(uint8_t idx) {
    outw(BOCHS_INDEX_PORT, idx);
    return inw(BOCHS_DATA_PORT);
}

void set_BGA_register(uint8_t idx, uint16_t value) {
    outw(BOCHS_INDEX_PORT, idx);
    outw(BOCHS_DATA_PORT, value);
}

void BGA_set_res(uint64_t width, uint64_t height, uint8_t bpp) {
    set_BGA_register(VBE_DISPI_INDEX_ENABLE, 0);
    set_BGA_register(VBE_DISPI_INDEX_XRES, width);
    set_BGA_register(VBE_DISPI_INDEX_YRES, height);
    set_BGA_register(VBE_DISPI_INDEX_BPP, bpp);
}

void* BGA_get_framebuffer() {
    uint32_t bus, dev;
    for (uint32_t bus_dev = 0; bus_dev < (1<<8)*(1<<5); bus_dev++) {
        bus = bus_dev >> 5;
        dev = bus_dev & 0x1f;
        if (PCI_get_vendor_device_info(bus, dev) == BGA_PCI_ID) break;
    }

    return (void*)((uint64_t)PCI_read_at_offset(bus, dev, PCI_BAR0_OFFSET) & 0xfffffffffffffff0);
}

void BGA_set_framebuffer(uint32_t* new_fb) {
    framebuffer = new_fb;
}
