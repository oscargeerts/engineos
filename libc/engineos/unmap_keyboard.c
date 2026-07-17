#include <engineos/keyboard.h>
#include <engineos/syscalls.h>

void unmap_keyboard(keyboard_t* keyboard) {
    sc_unmap_device(DEVICE_ID_KEYBOARD, keyboard);
}
