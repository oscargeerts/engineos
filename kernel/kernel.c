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

    //ef_set_partition(ROOTFS_PARTITION_LBA);
    ext4_set_partition(ROOTFS_PARTITION_LBA);
    //kp_load_font("/font/inconsolata.bin");

    uint8_t __attribute__((aligned(0x1000))) buf[0x1000];
    nvme_read(buf, ext4_lba_from_inode(2), 8);
    ext4_list_directory_contents((void*)buf);

    sh_printf("%d\n", ext4_inode_from_path("/font/inconsolata.bin"));

    kernel_log("Kernel: Initialised.");

    sh_main();

    hang();
    die();
}
