#include <stdint.h>

#include "kernel.h"
#include "memory.h"
#include "pci.h"
#include "print.h"

#include "../arch/x86/io.h"
#include "../arch/x86/interrupts.h"
#include "../arch/x86/msr.h"
#include "../arch/x86/syscall.h"
#include "../arch/x86/time.h"

#include "../drivers/bga.h"
#include "../drivers/nvme.h"
#include "../drivers/ps2.h"

#include "../fs/exfat.h"

#include "../shell/shell.h"
#include "../shell/shutils.h"

__attribute__ ((noreturn)) void die() {
    kernel_log("Kernel: Dead.");
    __asm__ volatile("cli; hlt");
    __builtin_unreachable();
}

__attribute__ ((noreturn)) void hang() {
    kernel_log("Kernel: Hanging.");
    hang: __asm__ volatile("hlt");
    goto hang;
}

int main() {
    kernel_log("Kernel: Initialising.");
    
    IDT_initialise();
    PIT_initialise();

    construct_page_tables();

    syscalls_initialise();

    PCI_probe_devices();

    PS2_initialise();

    ef_set_partition(ROOTFS_PARTITION_LBA);
    kp_load_font("/font/font.bin");

    kernel_log("Kernel: Initialised.");

    sh_main();

    hang();
    die();
}
