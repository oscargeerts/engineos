#include <engineos/syscalls.h>

void* sc_map_device(size_t device_id, void* args) {
    void* ret;
    __asm__ volatile (
        "mov rax, %3;"
        "syscall;"
        : "=a"(ret)
        : "D"(device_id), "S"(args), "i"(SYS_MAP_DEVICE)
    );
    return ret;
}
