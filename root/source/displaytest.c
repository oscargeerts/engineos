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
        uint8_t key = kb->keyboard_dequeue(kb);
        if (key == KEY_ESC) break;
    }

    unmap_keyboard(kb);
    unmap_display(dp);
}
