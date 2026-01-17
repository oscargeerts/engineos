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
    //tclear();
    idt_init();
    
    idpage_map_4gb();
    
    BGA_set_res(3440, 1440, 32);
    set_BGA_register(VBE_DISPI_INDEX_ENABLE, 1 | VBE_DISPI_LFB_ENABLED);

    uint32_t* framebuffer = BGA_get_framebuffer();
    draw_font_image(framebuffer);
    /*
    for (uint64_t i = 0; i <= 0xffffffff; i++) {
        framebuffer[i % (3440*1440)] = i;
    }
    */
 
    die();
}
