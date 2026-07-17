#include <engineos/display.h>
#include <engineos/syscalls.h>

void unmap_display(display_t* display) {
    sc_unmap_device(DEVICE_ID_DISPLAY, display);
}
