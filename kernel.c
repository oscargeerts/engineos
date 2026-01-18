#include <stdint.h>
#include "io.h"
#include "memory.h"
#include "interupts.h"
#include "print.h"
#include "vesa.h"
#include "keyboard.h"

__attribute((noreturn)) void die() {
    __asm__ volatile("cli; hlt");
    __builtin_unreachable();
}

int main() {
    idt_init();
    
    idpage_map_4gb();
    
    BGA_set_res(XRES, YRES, VBE_DISPI_BPP_32);
    set_BGA_register(VBE_DISPI_INDEX_ENABLE, 1 | VBE_DISPI_LFB_ENABLED);
    BGA_set_framebuffer(BGA_get_framebuffer());

    PS2_initialise();
 
    die();
}
