#include <stdint.h>

#include "../uefi/efi_main.h"

#include "kernel.h"
#include "debug.h"
#include "elf.h"
#include "memory.h"
#include "panic.h"
#include "pci.h"
#include "print.h"
#include "tty.h"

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

static boot_info_t boot_info;
EFI_SYSTEM_TABLE* efi_system_table;

__attribute__ ((noreturn)) void die() {
    kernel_log("SYSTEM: Dead.");
    for (;;) __asm__ volatile("cli; hlt");
}

__attribute__ ((noreturn)) void reboot() {
    kernel_log("SYSTEM: Rebooting.");

    // TODO: This doesn't work after VMM initialisation; need to
    // pass new memory map to UEFI and call SetVirtualAddressMap
    efi_system_table->RuntimeServices->ResetSystem(EfiResetCold, EFI_SUCCESS, 0, NULL);

    die();
}

__attribute__ ((noreturn)) void shutdown() {
    kernel_log("SYSTEM: Shutting down.");
#if QEMU
    outw(QEMU_POWER_PORT, QEMU_SHUTDOWN);
#endif
    // TODO: This doesn't work after VMM initialisation; need to
    // pass new memory map to UEFI and call SetVirtualAddressMap
    efi_system_table->RuntimeServices->ResetSystem(EfiResetShutdown, EFI_SUCCESS, 0, NULL);

    die();
}

int kernel_main(boot_info_t* boot_info_ptr) {
    static __attribute__((aligned(PAGE_SIZE_2MB))) uint8_t init_stack[PAGE_SIZE_2MB];
    __asm__ volatile("mov rsp, %0; mov rbp, %0" :: "r"(init_stack + PAGE_SIZE_2MB));

    memcpy(&boot_info, boot_info_ptr, sizeof(boot_info_t));
    tty_initialise(&boot_info);
    efi_system_table = boot_info.system_table;

    kernel_log("Kernel: Initialising with initial stack at %x.", init_stack + PAGE_SIZE_2MB);

    GDT_initialise();

    IDT_initialise();

    PIT_initialise();

    PMM_initialise(&boot_info);
    VMM_initialise(&boot_info.memory_map);

    efi_system_table = get_vaddr((paddr_t)efi_system_table);

    ACPI_initialise();

    syscalls_initialise();

    PCI_probe_devices();

    PS2_initialise();

#if QEMU
    ext4_set_partition(ROOTFS_PARTITION_LBA);
#endif

    kernel_log("%x", VMM_alloc_page(PAGE_SIZE_4KB));
    kernel_log("%x", VMM_alloc_page(PAGE_SIZE_2MB));
    kernel_log("%x", VMM_alloc_page(PAGE_SIZE_1GB));

    panic("Success!");

    kernel_log("Kernel: Initialised.");

    sh_main();

    die();
}
