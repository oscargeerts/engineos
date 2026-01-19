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

typedef struct VbeInfoBlock vbe_info_t;
struct VbeInfoBlock {
   char     VbeSignature[4];
   uint16_t VbeVersion;
   uint16_t OemStringPtr[2];
   uint8_t  Capabilities[4];
   uint16_t VideoModePtr[2];
   uint16_t TotalMemory;
   uint8_t  Reserved[492];
} __attribute__((packed));

typedef struct vbe_mode_info_structure vbe_mode_info_t;
struct vbe_mode_info_structure {
	uint16_t attributes;
	uint8_t window_a;
	uint8_t window_b;
	uint16_t granularity;
	uint16_t window_size;
	uint16_t segment_a;
	uint16_t segment_b;
	uint32_t win_func_ptr;
	uint16_t pitch;
	uint16_t width;
	uint16_t height;
	uint8_t w_char;
	uint8_t y_char;
	uint8_t planes;
	uint8_t bpp;
	uint8_t banks;
	uint8_t memory_model;
	uint8_t bank_size;
	uint8_t image_pages;
	uint8_t reserved0;

	uint8_t red_mask;
	uint8_t red_position;
	uint8_t green_mask;
	uint8_t green_position;
	uint8_t blue_mask;
	uint8_t blue_position;
	uint8_t reserved_mask;
	uint8_t reserved_position;
	uint8_t direct_color_attributes;

	uint32_t framebuffer;
	uint32_t off_screen_mem_off;
	uint16_t off_screen_mem_size;
	uint8_t reserved1[206];
} __attribute__ ((packed));

void print_video_modes();
void print_mode_info();
void fill_screen_white();
uint16_t read_BGA_register(uint8_t idx);
void set_BGA_register(uint8_t idx, uint16_t value);
void BGA_set_res(uint64_t width, uint64_t height, uint8_t bpp);
void* BGA_get_framebuffer();
void BGA_set_framebuffer(uint32_t* new_fb);
