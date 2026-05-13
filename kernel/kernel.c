#include <stdint.h>

#include "../uefi/efi_main.h"

#include "kernel.h"
#include "debug.h"
#include "elf.h"
#include "memory.h"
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

static EFI_SYSTEM_TABLE* system_table;

__attribute__ ((noreturn)) void die() {
    kernel_log("SYSTEM: Dead.");
    __asm__ volatile("cli; hlt");
    __builtin_unreachable();
}

__attribute__ ((noreturn)) void reboot() {
    kernel_log("SYSTEM: Rebooting.");

    system_table->RuntimeServices->ResetSystem(EfiResetCold, EFI_SUCCESS, 0, NULL);

    die();
}

__attribute__ ((noreturn)) void shutdown() {
    kernel_log("SYSTEM: Shutting down.");
#if QEMU
    outw(QEMU_POWER_PORT, QEMU_SHUTDOWN);
#endif
    die();
}

int kernel_main(boot_info_t* boot_info) {
    static __attribute__((aligned(PAGE_SIZE_2MB))) uint8_t init_stack[PAGE_SIZE_2MB];
    __asm__ volatile("mov rsp, %0; mov rbp, %0" :: "r"(init_stack + PAGE_SIZE_2MB));

    tty_initialise(boot_info->gop_mode, boot_info->font);

    kernel_log("Kernel: Initialising with initial stack at %x.", init_stack + PAGE_SIZE_2MB);

    GDT_initialise();

    IDT_initialise();

    PIT_initialise();

    VMM_initialise(boot_info->memory_map);

    boot_info->gop_mode->FrameBufferBase = (uint64_t)get_vaddr((paddr_t)boot_info->gop_mode->FrameBufferBase);
    tty_initialise(get_vaddr((paddr_t)boot_info->gop_mode), get_vaddr((paddr_t)boot_info->font));

    system_table = get_vaddr((paddr_t)boot_info->system_table);

    ACPI_initialise(system_table);

    syscalls_initialise();

    PCI_probe_devices();

    PS2_initialise();

#if QEMU
    ext4_set_partition(ROOTFS_PARTITION_LBA);
#endif

    kernel_log("Kernel: Initialised.");

    sh_main();

    die();
}
