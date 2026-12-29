#include <stddef.h>

#include "syscall.h"

#include "asm.h"
#include "cpu_info.h"
#include "ctx.h"
#include "gdt.h"
#include "locks.h"
#include "time.h"
#include "vmm.h"

#include "../../kernel/kernel.h"
#include "../../kernel/debug.h"
#include "../../kernel/device.h"
#include "../../kernel/display.h"
#include "../../kernel/macros.h"
#include "../../kernel/memory.h"
#include "../../kernel/print.h"
#include "../../kernel/proc.h"

#include "../../drivers/ps2.h"
#include "../../drivers/usb/hid.h"

#include "../../fs/ext4.h"

#include "../../shell/shell.h"

void __attribute__((naked)) syscall_entry() {
    __asm__ volatile(
        "swapgs;"
        "mov [gs:0x8], rsp;"
        "mov rsp, [gs:0x0];"

        "push rbp;"
        "mov rbp, rsp;"

        "push rbx;"
        "push rcx;"
        "push rdx;"
        "push rsi;"
        "push rdi;"
        "push r8;"
        "push r9;"
        "push r10;"
        "push r11;"
        "push r12;"
        "push r13;"
        "push r14;"
        "push r15;"
        "pushf;"

        "mov rcx, r10;"
        "call syscall;"

        "popf;"
        "pop r15;"
        "pop r14;"
        "pop r13;"
        "pop r12;"
        "pop r11;"
        "pop r10;"
        "pop r9;"
        "pop r8;"
        "pop rdi;"
        "pop rsi;"
        "pop rdx;"
        "pop rcx;"
        "pop rbx;"

        "leave;"

        "mov rsp, [gs:0x8];"
        "swapgs;"

        "sysretq;"
    );
}

size_t __attribute__((used)) syscall(size_t rdi, size_t rsi, size_t rdx, size_t r10, size_t r8, size_t r9) {
    volatile size_t vector = get_reg(rax);

    switch (vector) {
        case SYS_EXEC: return sys_exec((const char*)rdi, (int)rsi, (char**)rdx);
        case SYS_EXIT: return sys_exit(rdi);
        case SYS_PRINT: return sys_print(rdi, (char*)rsi);
        case SYS_REBOOT: return sys_reboot();
        case SYS_MAP_DEVICE: return sys_map_device(rdi, (void*)rsi);
        case SYS_UNMAP_DEVICE: return sys_unmap_device(rdi, (void**)rsi);
        case SYS_FOPEN: return sys_fopen((const char*)rdi);
        case SYS_FCLOSE: return sys_fclose((FILE*)rdi);
        case SYS_ALLOC_PAGES: return sys_alloc_pages(rdi);
        case SYS_FREE_PAGES: return sys_free_pages((void*)rdi, rsi);
        case SYS_RDMSR: return sys_rdmsr(rdi);

        case SYS_NOP: return 0;
        case SYS_DEBUG: return sys_debug((char*)rdi, rsi);
        case SYS_PARENT: return sys_switch_to_parent();
        case SYS_CHILD: return sys_switch_to_child();
    }

    (void)r10;
    (void)r8;
    (void)r9;

    kernel_log("SYSCALL: Invalid system call %d invoked.", vector);
    return -1ULL;
}

size_t sys_exec(const char* path, int argc, char** argv) {
    char* path_buf = VMM_alloc_pages_kernelmode(num_pages(EXT4_MAX_PATH_LEN + 1), PAGE_SIZE_4KB);
    memset(path_buf, 0, EXT4_MAX_PATH_LEN + 1);
    user_strncpy(path_buf, path, EXT4_MAX_PATH_LEN);

    size_t ret = proc_exec(path_buf, argc, argv);
    VMM_free_pages_kernelmode(path_buf, num_pages(EXT4_MAX_PATH_LEN + 1));
    return ret;
}

size_t __attribute__((naked)) sys_exit(size_t) {
    __asm__ volatile("jmp proc_exit");
}

size_t sys_print(size_t location, char* str) {
    errorif(str == NULL, return -1, "PRINT: Invalid string pointer");

    static char buf[MAX_KERNEL_PRINTF_LEN + 1];

    thread_locked {
        user_strncpy(buf, str, MAX_KERNEL_PRINTF_LEN);
        sh_printf("%s", buf);
    }

    (void)location;
    return 0;
}

size_t sys_reboot() {
    reboot();
    unreachable();
}

size_t sys_map_device(size_t device_id, void* args) {
    switch (device_id) {
        case DEVICE_ID_KEYBOARD: return (size_t)map_dev_keyboard();
        case DEVICE_ID_DISPLAY: return (size_t)map_dev_display();
    }

    (void)args;
    kernel_log("SYSCALL: Cannot map invalid device with ID %d.", device_id);
    return -1ULL;
}

size_t sys_unmap_device(size_t device_id, void** device) {
    if (device == NULL) return -1;

    switch (device_id) {
        case DEVICE_ID_KEYBOARD: unmap_dev_keyboard((keyboard_t*)device); break;
        case DEVICE_ID_DISPLAY: unmap_dev_display((display_t*)device); break;
    }

    return 0;
}

size_t sys_fopen(const char* path) {
    char* path_buf = VMM_alloc_pages_kernelmode(num_pages(EXT4_MAX_PATH_LEN + 1), PAGE_SIZE_4KB);
    memset(path_buf, 0, EXT4_MAX_PATH_LEN + 1);
    user_strncpy(path_buf, path, EXT4_MAX_PATH_LEN);

    kernel_log("SYSCALL: Attempting to open file %s", path_buf);
    FILE* kernel_file = ext4_read_file(path_buf);
    errorif(kernel_file == NULL, return (size_t)NULL, "SYSCALL: Could not open file %s.", path_buf);

    FILE* file = VMM_alloc_pages_usermode(num_pages(sizeof(FILE)));
    void* buf = VMM_alloc_pages_usermode(kernel_file->pages);
    user_memcpy(buf, kernel_file->buf, kernel_file->size);

    stac();
    *file = (FILE){.buf = buf, .pages = kernel_file->pages, .size = kernel_file->size};
    clac();

    ext4_close_file(kernel_file);
    VMM_free_pages_kernelmode(path_buf, num_pages(EXT4_MAX_PATH_LEN + 1));
    return (size_t)file;
}

size_t sys_fclose(FILE* file) {
    stac();
    void* buf = file->buf;
    size_t pages = file->pages;
    clac();

    VMM_free_pages_usermode(buf, pages);
    VMM_free_pages_usermode(file, num_pages(sizeof(FILE)));
    return 0;
}

size_t sys_alloc_pages(size_t n) {
    return (size_t)VMM_alloc_pages_usermode(n);
}

size_t sys_free_pages(void* base, size_t n) {
    VMM_free_pages_usermode(base, n);
    return 0;
}

size_t sys_rdmsr(uint32_t msr) {
    // TODO: Replace with some sort of capability mechanism
    if (msr != MSR_HV_X64_TSC_FREQUENCY) return 0;
    return rdmsr(msr);
}

size_t sys_debug(char* str, size_t n) {
    static char buf[MAX_KERNEL_PRINTF_LEN + 1];

    thread_locked {
        user_memcpy(buf, str, min(n, MAX_KERNEL_PRINTF_LEN));
        kernel_log("P%d: %s", cpu_info->curr_proc->pid, buf);
    }

    return 0;
}

size_t sys_switch_to_parent() {
    ctx_switch(cpu_info->curr_proc, cpu_info->curr_proc->parent);
    return 0;
}

size_t sys_switch_to_child() {
    ctx_switch(cpu_info->curr_proc, cpu_info->curr_proc->child);
    return 0;
}
