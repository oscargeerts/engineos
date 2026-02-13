#include <stdint.h>

#include "io.h"
#include "memory.h"
#include "interrupts.h"
#include "print.h"
#include "bga.h"
#include "nvme.h"
#include "time.h"
#include "keyboard.h"
#include "exfat.h"
#include "shell.h"
#include "shutils.h"

#include "kernel.h"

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

    idpage_map_4gb();

    PCI_probe_devices();

    PS2_initialise();

    ef_set_partition(ROOTFS_PARTITION_LBA);
    kp_load_font("/font/font.bin");

    kernel_log("Kernel: Initialised.");

    uint8_t __attribute__((aligned(NVME_PAGE_SIZE))) buf[0x1000000];
    ef_read_file(buf, "/test/strs.txt");
    sh_printf("%x\n", buf);

    sh_main();

    hang();
    die();
}
