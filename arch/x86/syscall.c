#include <stddef.h>

#include "syscall.h"

#include "asm.h"
#include "gdt.h"
#include "time.h"
#include "vmm.h"

#include "../../kernel/kernel.h"
#include "../../kernel/debug.h"
#include "../../kernel/device.h"
#include "../../kernel/display.h"
#include "../../kernel/memory.h"
#include "../../kernel/proc.h"

#include "../../drivers/ps2.h"

#include "../../fs/ext4.h"

#include "../../shell/shell.h"

void syscalls_initialise() {
    kernel_log("SYSCALL: Initialising System Call MSRs.");

    MSR_write(MSR_IA32_STAR, (GDT_USER_DS_SEGMENT-0x8)<<48 | GDT_KERNEL_CS_SEGMENT<<32);
    MSR_write(MSR_IA32_LSTAR, (size_t)syscall_entry);
    MSR_write(MSR_IA32_SFMASK, MSR_read(MSR_IA32_SFMASK) | 0x200);

    kernel_log("SYSCALL: Initialised.");
}

void __attribute__((naked)) syscall_entry() {
    __asm__ volatile(
        "swapgs;"
        "mov [gs:0x8], rsp;"
        "mov rsp, [gs:0x0];"
        "swapgs;"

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

        "swapgs;"
        "mov rsp, [gs:0x8];"
        "swapgs;"

        "sysretq;"
    );
}

size_t __attribute__((sysv_abi)) syscall(size_t rdi, size_t rsi, size_t rdx, size_t r10, size_t r8, size_t r9) {
    volatile size_t vector;
    __asm__ volatile("mov %0, rax" : "=m"(vector));

    switch (vector) {
        case SYS_EXEC: return sys_exec((const char*)rdi, (int)rsi, (char**)rdx);
        case SYS_EXIT: return sys_exit(rdi);
        case SYS_PRINT: return sys_print(rdi, (char*)rsi);
        case SYS_GETTIME: return sys_gettime();
        case SYS_SLEEP_NS: return sys_sleep_ns(rdi);
        case SYS_CLEAR_LINE: return sys_clear_line();
        case SYS_REBOOT: return sys_reboot();
        case SYS_MAP_DEVICE: return sys_map_device(rdi);
        case SYS_UNMAP_DEVICE: return sys_unmap_device(rdi, (void**)rsi);
        case SYS_FOPEN: return sys_fopen((const char*)rdi);
        case SYS_FCLOSE: return sys_fclose((FILE*)rdi);
        case SYS_ALLOC_PAGES: return sys_alloc_pages(rdi, rsi);
        case SYS_FREE_PAGES: return sys_free_pages((void*)rdi, rsi);
    }

    (void)rdx;
    (void)r10;
    (void)r8;
    (void)r9;

    kernel_log("SYSCALL: Invalid system call %d invoked.", vector);
    return -1ULL;
}

size_t sys_exec(const char* path, int argc, char** argv) {
    return proc_exec(path, argc, argv);
}

size_t sys_exit(size_t code) {
    return proc_exit(code);
}

size_t sys_print(size_t location, char* str) {
    errorif(str == NULL, -1, "PRINT: Invalid string pointer");

    (void)location;
    sh_printf("%s", str);

    return 0;
}

size_t sys_gettime() {
    return system_clock_ms();
}

size_t sys_sleep_ns(size_t ns) {
    sleep_ns(ns);
    return 0;
}

size_t sys_clear_line() {
    sh_clear_current_line();
    return 0;
}

size_t sys_reboot() {
    reboot();
    __builtin_unreachable();
}

size_t sys_map_device(size_t device_id) {
    switch (device_id) {
        case DEVICE_ID_KEYBOARD: return (size_t)map_keybaord();
        case DEVICE_ID_DISPLAY: return (size_t)map_display();
    }

    kernel_log("SYSCALL: Cannot map invalid device with ID %d.", device_id);
    return -1ULL;
}

size_t sys_unmap_device(size_t device_id, void** device) {
    if (device == NULL) return -1;

    switch (device_id) {
        case DEVICE_ID_KEYBOARD: unmap_keybaord((keyboard_t*)device); break;
        case DEVICE_ID_DISPLAY: unmap_display((display_t*)device); break;
    }

    return 0;
}

size_t sys_fopen(const char* path) {
    kernel_log("SYSCALL: Attempting to open file %s", path);
    FILE* file = ext4_read_file(path);
    errorif(file == NULL, (size_t)NULL, "SYSCALL: Could not open file %s.", path);

    size_t file_paddr = (size_t)file - VMM_PHYS_MEM_BASE;
    size_t file_vaddr = file_paddr + DEVICE_MAP_BASE_VADDR;
    VMM_map_page(file_paddr, (vaddr_t)file_vaddr, (pt_entry_t){.present = 1, .writable = 1, .usermode = 1}, PAGE_SIZE_4KB);

    size_t file_buf_paddr = (size_t)file->buf - VMM_PHYS_MEM_BASE;
    size_t file_buf_vaddr = file_buf_paddr + DEVICE_MAP_BASE_VADDR;
    for (size_t i = 0; i < file->frames; i++) {
        VMM_map_page(
            file_buf_paddr + i*PAGE_SIZE_4KB,
            (vaddr_t)(file_buf_vaddr + i*PAGE_SIZE_4KB),
            (pt_entry_t){.present = 1, .writable = 1, .usermode = 1},
            PAGE_SIZE_4KB
        );
    }
    file->buf = (void*)file_buf_vaddr;

    return file_vaddr;
}

size_t sys_fclose(FILE* file) {
    for (size_t i = 0; i < file->frames; i++) {
        VMM_unmap_page((vaddr_t)(file->buf + i*PAGE_SIZE_4KB), PAGE_SIZE_4KB);
    }

    file->buf = file->buf - DEVICE_MAP_BASE_VADDR + VMM_PHYS_MEM_BASE;
    VMM_unmap_page((vaddr_t)(size_t)file, PAGE_SIZE_4KB);
    file = (void*)file - DEVICE_MAP_BASE_VADDR + VMM_PHYS_MEM_BASE;

    ext4_close_file(file);
    return 0;
}

size_t sys_alloc_pages(size_t n, page_size_t size) {
    kernel_log("Allocating %d %x pages.", n, size);

    paddr_t base = PMM_alloc_frames_aligned(n * size / FRAME_SIZE, size);
    for (size_t i = 0; i < n; i++) {
        paddr_t paddr = base + i*size;
        vaddr_t vaddr = (vaddr_t)(paddr + DEVICE_MAP_BASE_VADDR);
        VMM_map_page(paddr, vaddr, (pt_entry_t){.present = 1, .writable = 1, .usermode = 1}, size);
    }

    return base + DEVICE_MAP_BASE_VADDR;
}

size_t sys_free_pages(void* base, size_t alloc_size) {
    kernel_log("Freeing %x bytes from %x.", alloc_size, base);

    paddr_t base_paddr = (size_t)base - DEVICE_MAP_BASE_VADDR;
    PMM_free_frames(base_paddr, alloc_size / FRAME_SIZE);

    return 0;
}
