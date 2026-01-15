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
    tclear();

    BGA_set_res(640, 480, VBE_DISPI_BPP_32);
    //set_BGA_register(VBE_DISPI_INDEX_ENABLE, 1 | VBE_DISPI_LFB_ENABLED);
    tprint_hex(read_BGA_register(VBE_DISPI_INDEX_ID));
    tnewline();

    void* framebuffer = BGA_get_framebuffer();
    tprint_hex((uint64_t)framebuffer);

    tprint_hex(*(uint64_t*)framebuffer);
    tputs("made it");

    /*
    for (size_t i = 0x30000000;; i += 0x100000) {
        tprint_hex(i);
        tputs(" ");
        tprint_hex(*(uint64_t*)i);
        tnewline();
    }
    */

    //memset(framebuffer, 0xff, 0x1000);//0x12e5800);

    die();
}
