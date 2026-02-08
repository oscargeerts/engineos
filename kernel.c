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

    PCI_probe_devices();

    idpage_map_4gb();

    nvme_initialise();
    ef_set_partition(ROOTFS_PARTITION_LBA);
    PS2_initialise();
    BGA_initialise();
    //kp_load_font("/font/font.bin");

    kernel_log("Kernel: Initialised.");

    //ef_print_headers();
    //ef_list_directory_contents(5);

    uint8_t file_buf[0x1000] = {};
    ef_read_file(file_buf, "/source/kernel.c");
    sh_printf("%x\n", file_buf);

    sh_main();

    hang();
    die();
}
