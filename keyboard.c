#include <stdint.h>

#include "print.h"
#include "io.h"
#include "memory.h"
#include "interupts.h"

#include "keyboard.h"

void PS2_initialise() {
    PIC_unmask(KEYBOARD_IRQ_LINE);
    
    kp_printf("%x %x %x\n", 
        PS2_send_command(PS2_READ_CONFIGURATION),
        PS2_send_command(PS2_TEST_CONTROLLER),
        PS2_send_command(PS2_TEST_FIRST_PORT)
    );
}

uint8_t PS2_send_command(uint8_t command) {
    outb(PS2_COMMAND, command);
    while (!(inb(PS2_COMMAND)&1));
    return inb(PS2_DATA);
}
