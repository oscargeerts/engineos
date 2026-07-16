#include <stddef.h>
#include <stdint.h>

#include <stdio.h>
#include <engineos/keyboard.h>

int main() {
    puts("Press keys (ESC to quit):");

    keyboard_t* kb = map_keyboard();

    for (;;) {
        uint8_t key = kb->keyboard_dequeue(kb);
        if (key == KEY_ESC) break;

        if (key != KEY_NONE && !(key & KEY_RELEASED)) {
            char* str = "_";
            str[0] = kb->key_get_char(kb, key);
            puts((const char*)str);
        }
    }

    unmap_keyboard(kb);
}
