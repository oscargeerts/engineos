#include <stdint.h>

#include "io.h"
#include "memory.h"
#include "interrupts.h"
#include "print.h"
#include "bga.h"
#include "nvme.h"
#include "time.h"
#include "keyboard.h"
#include "shell.h"
#include "shutils.h"

__attribute__ ((noreturn)) void die() {
    __asm__ volatile("cli; hlt");
    __builtin_unreachable();
}

__attribute__ ((noreturn)) void hang() {
    hang: __asm__ volatile("hlt");
    goto hang;
}

int main() {
    idt_init();
    
    idpage_map_4gb();

    BGA_set_res(XRES, YRES, VBE_DISPI_BPP_32);
    BGA_set_register(VBE_DISPI_INDEX_ENABLE, 1 | VBE_DISPI_LFB_ENABLED);
    BGA_set_framebuffer(BGA_get_framebuffer());

    nvme_initialise();
    PS2_initialise();
    PIT_initialise();

    //sh_main();

    hang();
    die();
}
