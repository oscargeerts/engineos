#include <stddef.h>
#include <stdint.h>

#include <engineos/display.h>
#include <engineos/keyboard.h>

int main() {
    keyboard_t* kb = map_keyboard();
    display_t* dp = map_display();

    for (int i = 0; i < dp->video_mode->stride * dp->video_mode->yres; i++) {
        dp->framebuffer[i] = i;
    }

    for (;;) {
        usb_keyboard_boot_report_t event = kb->keyboard_dequeue(kb);
        for (int i = 0; i < USB_HID_BOOT_NUM_KEYS; i++) {
            if (event.keys[i] == KEY_ESC) goto done;
        }
    }

done:
    unmap_keyboard(kb);
    unmap_display(dp);
}
