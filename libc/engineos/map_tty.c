#include <engineos/tty.h>
#include <engineos/syscalls.h>
#include <engineos/display.h>

tty_t* map_tty(display_t* display) {
    return sc_map_device(DEVICE_ID_TTY, display);
}
