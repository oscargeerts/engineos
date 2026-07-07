#include <stddef.h>
#include <stdint.h>

#include "display.h"
#include "debug.h"
#include "device.h"
#include "panic.h"
#include "tty.h"

#include "../arch/x86/vmm.h"

extern char __start_dev_display_text, __stop_dev_display_text;
extern char __start_dev_display_data, __stop_dev_display_data;

static dev_section_t sections[DISPLAY_NUM_DEVICE_SECTIONS];

uint32_t* framebuffer;
video_mode_t __attribute__((section("dev_display_data"))) video_mode;

display_t __attribute__((section("dev_display_data"))) display = (display_t) {
    .framebuffer = NULL,
    .video_mode = &video_mode,

    .fb_memset_non_temporal = fb_memset_non_temporal,
    .fb_memcpy_non_temporal = fb_memcpy_non_temporal
};

void framebuffer_initialise(EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* gop_mode) {
    panicif(gop_mode == NULL, "Framebuffer: Video mode information not found.");
    panicif(gop_mode->FrameBufferBase == 0, "Framebuffer: Framebuffer not found.");
    panicif(gop_mode->FrameBufferSize == 0 ||
            gop_mode->Info == NULL ||
            gop_mode->SizeOfInfo == 0 ||
            gop_mode->Info->HorizontalResolution == 0 ||
            gop_mode->Info->VerticalResolution == 0,
            "Framebuffer: Invalid video mode.");

    framebuffer = VMM_map_framebuffer(gop_mode->FrameBufferBase);

    video_mode = (video_mode_t){
        .xres = gop_mode->Info->HorizontalResolution,
        .yres = gop_mode->Info->VerticalResolution,
        .stride = gop_mode->Info->PixelsPerScanLine,
    };

    kernel_log("Framebuffer: Set video mode to %dx%d (Framebuffer: %x, Stride: %d)", 
            video_mode.xres, video_mode.yres, framebuffer, video_mode.stride);
}

display_t* map_display() {
    sections[0] = (dev_section_t){
        .base = get_paddr_kernel(&__start_dev_display_text),
        .num_pages = (&__stop_dev_display_text - &__start_dev_display_text) / PAGE_SIZE_4KB,
        .flags = (pt_entry_t){.present = 1, .usermode = 1},
    };
    sections[1] = (dev_section_t){
        .base = get_paddr_kernel(&__start_dev_display_data),
        .num_pages = (&__stop_dev_display_data - &__start_dev_display_data) / PAGE_SIZE_4KB,
        .flags = (pt_entry_t){.present = 1, .writable = 1, .usermode = 1},
    };

    size_t num_fb_pages = video_mode.stride*video_mode.yres*sizeof(uint32_t) / PAGE_SIZE_2MB + 1;
    for (size_t i = 0; i < num_fb_pages; i++) {
        paddr_t curr_paddr = get_paddr(framebuffer) + i*PAGE_SIZE_2MB;
        vaddr_t curr_vaddr = {.raw = curr_paddr + DEVICE_MAP_BASE_VADDR};
        VMM_map_page(curr_paddr, curr_vaddr, (pt_entry_t){.present = 1, .writable = 1, .usermode = 1}, PAGE_SIZE_2MB);
    }

    return (display_t*)map_device(sections, DISPLAY_NUM_DEVICE_SECTIONS, (void**)&display, sizeof(display_t));
}

void unmap_display(display_t* dp) {
    tty_clear();

    unmap_device((void**)dp, sections, DISPLAY_NUM_DEVICE_SECTIONS);
}

void __attribute__((section("dev_display_text"), naked)) fb_memset_non_temporal(void*, uint8_t, size_t){
    __asm__ volatile(
        "mov eax, esi;"
        "vmovd xmm0, eax;"
        "vpbroadcastb ymm0, xmm0;"

        "1:;"
        "vmovntdq [rdi], ymm0;"
        "add rdi, 32;"
        "sub rdx, 32;"
        "jnz 1b;"

        "sfence;"
        "ret;"
    );
}

void __attribute__((section("dev_display_text"), naked)) fb_memcpy_non_temporal(void*, void*, size_t){
    __asm__ volatile(
        "1:;"
        "vmovdqu ymm0, [rsi];"
        "vmovntdq [rdi], ymm0;"
        "add rdi, 32;"
        "add rsi, 32;"
        "sub rdx, 32;"
        "jnz 1b;"

        "sfence;"
        "ret;"
    );
}
