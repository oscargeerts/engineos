#include <stdint.h>

#include "print.h"
#include "io.h"
#include "memory.h"
#include "interupts.h"

#include "keyboard.h"

void PS2_initialise() {
    __asm__ volatile("cli");

    PS2_send_command_no_resp(PS2_DISABLE_FIRST_PORT);
    PS2_send_command_no_resp(PS2_DISABLE_SECOND_PORT);

    PS2_set_controller_configuration(0b01000111);
    
    if (PS2_send_command(PS2_TEST_CONTROLLER) != PS2_CONTROLLER_TEST_SUCCESS) {
        kp_printf("Error: PS2 controller test failed.");
        return;
    }

    if (PS2_send_command(PS2_TEST_FIRST_PORT) != 0) {
        kp_printf("Error: PS2 port 1 test failed.");
        return;
    }
    
    if (PS2_send_command(PS2_TEST_SECOND_PORT) != 0) {
        kp_printf("Error: PS2 port 2 failed.");
        return;
    }

    PS2_send_command_no_resp(PS2_ENABLE_FIRST_PORT);
    PS2_send_command_no_resp(PS2_ENABLE_SECOND_PORT);

    PS2_send_device_command(1, PS2_RESET_DEVICE, 2);
    PS2_send_device_command(2, PS2_RESET_DEVICE, 2);

    PS2_send_device_command(1, KEYBOARD_ENABLE_SCANNING, 1);

    outb(PIC1_DATA, 0xfd);
    outb(PIC2_DATA, 0xff);

    //PIC_unmask(KEYBOARD_IRQ_LINE);
    //PIC_unmask(MOUSE_IRQ_LINE);
    
    __asm__ volatile("sti");
}

uint8_t PS2_send_command(uint8_t command) {
    outb(PS2_COMMAND, command);
    while (!(inb(PS2_COMMAND)&1));
    return inb(PS2_DATA);
}

void PS2_send_command_no_resp(uint8_t command) {
    outb(PS2_COMMAND, command);
}

void PS2_set_controller_configuration(uint8_t new_config) {
    PS2_send_command_no_resp(PS2_WRITE_CONFIGURATION);
    PS2_send_command_no_resp(new_config);
}

void PS2_send_device_command(uint8_t dev, uint8_t command, uint8_t resp_length) {
    if (dev == 2) PS2_send_command_no_resp(PS2_WRITE_SECOND_PORT);

    outb(PS2_DATA, command);
    for (uint8_t i = 0; i < resp_length; i++) {
        while (!(inb(PS2_COMMAND)&1));
        kp_printf("%x\n", inb(PS2_DATA));
    }
}

void keyboard_isr_handler() {
    kp_printf("keyboard (scan code %x)\n", inb(PS2_DATA));
    send_PIC_EOI(KEYBOARD_IRQ_LINE);
    return;
}
