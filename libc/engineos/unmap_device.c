#include <engineos/syscalls.h>

void sc_unmap_device(size_t device_id, void* device) {
    __asm__ volatile("syscall" :: "a"(SYS_UNMAP_DEVICE), "D"(device_id), "S"(device));
}
