#include <engineos/syscalls.h>

void* sc_map_device(size_t device_id, void* args) {
    void* ret;
    __asm__ volatile("syscall" : "=a"(ret) : "a"(SYS_MAP_DEVICE), "D"(device_id), "S"(args));
    return ret;
}
