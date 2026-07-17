#include <engineos/syscalls.h>

void sc_unmap_device(size_t device_id, void* device) {
    __asm__ volatile (
        "mov rax, %2;"
        "syscall;"
        :
        : "D"(device_id), "S"(device), "i"(SYS_UNMAP_DEVICE)
    );
}
