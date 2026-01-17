#include <stdint.h>
#include "io.h"
#include "memory.h"
#include "interupts.h"
#include "print.h"
#include "vesa.h"

__attribute((noreturn)) void die() {
    __asm__ volatile("cli; hlt");
    __builtin_unreachable();
}

int main() {
    idt_init();
    
    idpage_map_4gb();
    
    BGA_set_res(XRES, YRES, VBE_DISPI_BPP_32);
    set_BGA_register(VBE_DISPI_INDEX_ENABLE, 1 | VBE_DISPI_LFB_ENABLED);

    uint32_t* framebuffer = BGA_get_framebuffer();
    kp_puts(framebuffer, "Hello from graphical terminal!\nHello from newline!\n");
    kp_printf(framebuffer, "Printf hex numbers: %x %x %x!\n", 0x123456789, 0x987654321, 0xffffffff);
    kp_newline(framebuffer);
    kp_puts(framebuffer, "Long string: AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA");
    //kp_puts(framebuffer, "\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\nHello from scrolled terminal!\n");
 
    die();
}
