#include <stdint.h>

#include "kernel.h"
#include "debug.h"
#include "memory.h"
#include "pci.h"
#include "print.h"

#include "../arch/x86/gdt.h"
#include "../arch/x86/io.h"
#include "../arch/x86/interrupts.h"
#include "../arch/x86/msr.h"
#include "../arch/x86/syscall.h"
#include "../arch/x86/time.h"

#include "../drivers/bga.h"
#include "../drivers/nvme.h"
#include "../drivers/ps2.h"

#include "../fs/elf.h"
#include "../fs/exfat.h"

#include "../shell/shell.h"
#include "../shell/shutils.h"

__attribute__ ((noreturn)) void die() {
    kernel_log("SYSTEM: Dead.");
    __asm__ volatile("cli; hlt");
    __builtin_unreachable();
}

__attribute__ ((noreturn)) void hang() {
    kernel_log("SYSTEM: Hanging.");
    hang: __asm__ volatile("hlt");
    goto hang;
}

__attribute__ ((noreturn)) void shutdown() {
    kernel_log("SYSTEM: Shutting down.");
#if QEMU
    outw(QEMU_POWER_PORT, QEMU_SHUTDOWN);
#endif
    die();
}

int main() {
    kernel_log("Kernel: Initialising.");

    IDT_load();

    PIT_initialise();

    GDT_load();

    construct_page_tables();

    syscalls_initialise();

    PCI_probe_devices();

    PS2_initialise();

    ef_set_partition(ROOTFS_PARTITION_LBA);
    kp_load_font("/font/font.bin");

    kernel_log("Kernel: Initialised.");

    uint8_t __attribute__ ((aligned(PAGE_SIZE))) progbuf[PAGE_SIZE];
    uint8_t __attribute__ ((aligned(PAGE_SIZE))) filebuf[PAGE_SIZE];
    elf_load_file(progbuf, filebuf, "/bin/test");
    void* entry = progbuf + 0x80;
    __asm__ volatile("mov rcx, %0; mov rdi, %1; mov r11, 0x202; sysretq" :: "m"(entry), "m"(framebuffer));

    sh_main();

    hang();
    die();
}
