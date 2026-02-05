#include <stdint.h>
#include "print.h"

#define BOCHS_INDEX_PORT 0x01ce
#define BOCHS_DATA_PORT 0x01cf

#define VBE_DISPI_INDEX_ID 0x0
#define VBE_DISPI_INDEX_XRES 0x1
#define VBE_DISPI_INDEX_YRES 0x2
#define VBE_DISPI_INDEX_BPP 0x3
#define VBE_DISPI_INDEX_ENABLE 0x4
#define VBE_DISPI_INDEX_BANK 0x5
#define VBE_DISPI_INDEX_VIRT_WIDTH 0x6
#define VBE_DISPI_INDEX_VIRT_HEIGHT 0x7
#define VBE_DISPI_INDEX_X_OFFSET 0x8
#define VBE_DISPI_INDEX_Y_OFFSET 0x9

#define VBE_DISPI_BPP_4 0x04
#define VBE_DISPI_BPP_8 0x08
#define VBE_DISPI_BPP_15 0x0F
#define VBE_DISPI_BPP_16 0x10
#define VBE_DISPI_BPP_24 0x18
#define VBE_DISPI_BPP_32 0x20

#define VBE_DISPI_LFB_ENABLED 0x40
#define VBE_DISPI_NOCLEARMEM 0x80

#define XRES 3440
#define YRES 1440

#define BGA_PCI_ID 0x11111234

extern uint32_t* framebuffer;

void BGA_set_busdev(uint16_t busdev);

uint16_t BGA_read_register(uint8_t idx);
void BGA_set_register(uint8_t idx, uint16_t value);

void BGA_set_res(uint64_t width, uint64_t height, uint8_t bpp);

void* BGA_get_framebuffer();

uint8_t BGA_is_enabled();

void BGA_initialise();
