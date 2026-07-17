#include <engineos/tty.h>
#include <engineos/syscalls.h>

void unmap_tty(tty_t* tty) {
    sc_unmap_device(DEVICE_ID_TTY, tty);
}
