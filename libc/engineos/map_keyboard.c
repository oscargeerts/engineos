#include <engineos/keyboard.h>
#include <engineos/syscalls.h>

keyboard_t* map_keyboard() {
    return sc_map_device(DEVICE_ID_KEYBOARD, NULL);
}
