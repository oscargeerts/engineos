#include <stdint.h>

#include "../uefi/efi_main.h"

#include "kernel.h"
#include "debug.h"
#include "elf.h"
#include "device.h"
#include "display.h"
#include "memory.h"
#include "panic.h"
#include "pci.h"
#include "print.h"
#include "proc.h"
#include "tty.h"

#include "../arch/x86/acpi.h"
#include "../arch/x86/asm.h"
#include "../arch/x86/gdt.h"
#include "../arch/x86/interrupts.h"
#include "../arch/x86/syscall.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

#include "../drivers/nvme.h"
#include "../drivers/ps2.h"

#include "../fs/ext4.h"

#include "../shell/shell.h"
#include "../shell/shutils.h"

static boot_info_t boot_info;
EFI_SYSTEM_TABLE* efi_system_table;

__attribute__ ((noreturn)) void die() {
    kernel_log("SYSTEM: Dead.");
    for (;;) __asm__ volatile("cli; hlt");
}

__attribute__ ((noreturn)) void reboot() {
    kernel_log("SYSTEM: Rebooting.");

    efi_system_table->RuntimeServices->ResetSystem(EfiResetCold, EFI_SUCCESS, 0, NULL);

    die();
}

__attribute__ ((noreturn)) void shutdown() {
    kernel_log("SYSTEM: Shutting down.");
#if QEMU
    outw(QEMU_POWER_PORT, QEMU_SHUTDOWN);
#else
    efi_system_table->RuntimeServices->ResetSystem(EfiResetShutdown, EFI_SUCCESS, 0, NULL);
#endif
    die();
}

int kernel_main(boot_info_t* boot_info_ptr) {
    static __attribute__((aligned(PAGE_SIZE_2MB))) uint8_t init_stack[PAGE_SIZE_2MB];
    __asm__ volatile("mov rsp, %0; mov rbp, %0" :: "r"(init_stack + PAGE_SIZE_2MB));

    panicif(boot_info_ptr == NULL, "Kernel: Invalid boot info.");
    memcpy(&boot_info, boot_info_ptr, sizeof(boot_info_t));

    TSC_base = boot_info.TSC_base;
    TSC_frequency = boot_info.TSC_freqneucy;

    framebuffer_initialise(boot_info.gop_mode);
    tty_initialise(&boot_info);
    panicif(boot_info.system_table == NULL, "Kernel: Invalid EFI system table.");
    efi_system_table = boot_info.system_table;

    kernel_log("Kernel: Initialising with initial stack at %x.", init_stack + PAGE_SIZE_2MB);

    GDT_initialise();
    IDT_initialise();

    PMM_initialise(&boot_info);
    VMM_initialise();

    efi_system_table = get_vaddr((paddr_t)efi_system_table);

    ACPI_initialise();

    syscalls_initialise();

    PCI_probe_devices();

#if QEMU
    PS2_initialise();
    ext4_set_partition(ROOTFS_PARTITION_LBA);
#endif

    kernel_log("Kernel: Initialised.");

    sh_main();

    die();
}
