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

    ext4_set_partition(ROOTFS_PARTITION_LBA);
    kp_load_font("/font/inconsolata.bin");

    kernel_log("Kernel: Initialised.");

    BGA_set_register(VBE_DISPI_INDEX_ENABLE, 1 | VBE_DISPI_LFB_ENABLED);
    memset((void*)0xffffffffc0000000, 0xff, 3440*1440*4);

    //sh_main();

    //shutdown();
}
