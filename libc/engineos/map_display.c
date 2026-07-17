#include <engineos/display.h>
#include <engineos/syscalls.h>

display_t* map_display() {
    return sc_map_device(DEVICE_ID_DISPLAY, NULL);
}
