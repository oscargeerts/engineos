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

#include "kernel.h"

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

    PIT_initialise();
    PS2_initialise();
    nvme_initialise();
    BGA_initialise();

    sh_main();

    hang();
    die();
}
