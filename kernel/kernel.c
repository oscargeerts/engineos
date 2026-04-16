#include <stdint.h>

#include "kernel.h"
#include "debug.h"
#include "elf.h"
#include "memory.h"
#include "pci.h"
#include "print.h"

#include "../arch/x86/acpi.h"
#include "../arch/x86/gdt.h"
#include "../arch/x86/io.h"
#include "../arch/x86/interrupts.h"
#include "../arch/x86/msr.h"
#include "../arch/x86/syscall.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

#include "../drivers/bga.h"
#include "../drivers/nvme.h"
#include "../drivers/ps2.h"

#include "../fs/ext4.h"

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

__attribute__ ((noreturn)) void reboot() {
    kernel_log("SYSTEM: Rebooting.");

    ACPI_reset();

    die();
}

__attribute__ ((noreturn)) void shutdown() {
    kernel_log("SYSTEM: Shutting down.");
#if QEMU
    outw(QEMU_POWER_PORT, QEMU_SHUTDOWN);
#endif
    die();
}

int main() {
    static __attribute__((aligned(PAGE_SIZE_2MB))) uint8_t init_stack[PAGE_SIZE_2MB];
    __asm__ volatile("mov rsp, %0; mov rbp, %0" :: "r"(init_stack + PAGE_SIZE_2MB));

    kernel_log("Kernel: Initialising with initial stack at %x.", init_stack + PAGE_SIZE_2MB);

    IDT_load();

    PIT_initialise();

    GDT_load();

    VMM_initialise();

    ACPI_initialise();

    syscalls_initialise();

    PCI_probe_devices();

    PS2_initialise();

#if QEMU
    ext4_set_partition(ROOTFS_PARTITION_LBA);
    kp_load_font("/font/inconsolata.bin");
#endif

    kernel_log("Kernel: Initialised.");

    sh_main();

    die();
}
