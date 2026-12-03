#include <stddef.h>
#include <stdint.h>

#include <stdio.h>
#include <engineos/keyboard.h>

int main() {
    puts("Press keys (ESC to quit):");

    keyboard_t* kb = map_keyboard();

    for (;;) {
        usb_keyboard_boot_report_t event = kb->keyboard_dequeue(kb);
        if (!event.rsvd) continue;

        char keys[USB_HID_BOOT_NUM_KEYS + 1] = {};
        for (int i = 0; i < USB_HID_BOOT_NUM_KEYS; i++) {
            if (event.keys[i] == KEY_ESC) goto done;
            keys[i] = kb->key_get_char(kb, event.keys[i]);
        }
        puts((const char*)keys);
    }

done:
    unmap_keyboard(kb);
}
