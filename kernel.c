#include <stdint.h>

#include "io.h"
#include "memory.h"
#include "interrupts.h"
#include "print.h"
#include "bga.h"
#include "time.h"
#include "keyboard.h"

__attribute((noreturn)) void die() {
    __asm__ volatile("cli; hlt");
    __builtin_unreachable();
}

__attribute((noreturn)) void hang() {
    hang: __asm__ volatile("hlt");
    goto hang;
}

int main() {
    idt_init();
    
    idpage_map_4gb();
    
    BGA_set_res(XRES, YRES, VBE_DISPI_BPP_32);
    set_BGA_register(VBE_DISPI_INDEX_ENABLE, 1 | VBE_DISPI_LFB_ENABLED);
    BGA_set_framebuffer(BGA_get_framebuffer());

    PS2_initialise();
    PIT_initialise();

    //uint64_t times[2] = {system_clock_ms, 0};


    //times[1] = system_clock_ms;

    //kp_printf("%x\n%x\n", times[0], times[1]);

    for (;;) {
        print_keyboard_state();
    }
 
    hang();
    die();
}
