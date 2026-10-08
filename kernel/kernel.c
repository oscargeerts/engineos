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
#include "sched.h"
#include "tty.h"

#include "../arch/x86/acpi.h"
#include "../arch/x86/apic.h"
#include "../arch/x86/asm.h"
#include "../arch/x86/gdt.h"
#include "../arch/x86/idt.h"
#include "../arch/x86/syscall.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

#include "../drivers/nvme.h"
#include "../drivers/ps2.h"
#include "../drivers/usb.h"

#include "../fs/ext4.h"

#include "../shell/shell.h"
#include "../shell/shutils.h"

extern volatile void* __tls_end;

boot_info_t boot_info;
EFI_SYSTEM_TABLE* efi_system_table;

__attribute__ ((noreturn)) void die() {
    kernel_log("SYSTEM: Dead.");
    for (;;) __asm__ volatile("cli; hlt");
    unreachable();
}

__attribute__ ((noreturn)) void reboot() {
    kernel_log("SYSTEM: Rebooting.");

    efi_system_table->RuntimeServices->ResetSystem(EfiResetCold, EFI_SUCCESS, 0, NULL);

    die();
}

__attribute__ ((noreturn)) void shutdown() {
    kernel_log("SYSTEM: Shutting down.");
    debug_log_flush();
#if QEMU
    outw(QEMU_POWER_PORT, QEMU_SHUTDOWN);
#else
    efi_system_table->RuntimeServices->ResetSystem(EfiResetShutdown, EFI_SUCCESS, 0, NULL);
#endif
    die();
}

int kernel_main(boot_info_t* boot_info_ptr) {
    static __attribute__((noinit)) uint8_t init_stack[PAGE_SIZE_4KB];
    set_stack(init_stack + PAGE_SIZE_4KB);

    __tls_end = (void*)&__tls_end;
    write_fs_base(&__tls_end);

    panicif(boot_info_ptr == NULL, "Kernel: Invalid boot info.");
    boot_info = *boot_info_ptr;

    TSC_base = boot_info.TSC_base;
    TSC_frequency = boot_info.TSC_freqneucy;

    display_initialise(boot_info.gop_mode);
    tty_initialise(&boot_info);

    kernel_log("Kernel: Initialising with initial stack at %x.", init_stack + PAGE_SIZE_4KB);

    GDT_initialise();
    IDT_initialise();

    PMM_initialise(&boot_info);
    VMM_initialise(&boot_info);

    VMM_map_page(get_paddr_kernel(init_stack), PROC_KERNEL_STACK_BASE, (pt_entry_t){.p = 1, .rw = 1}, PAGE_SIZE_4KB);
    set_stack(PROC_KERNEL_STACK_BASE + PAGE_SIZE_4KB);

    panicif(boot_info.system_table == NULL, "Kernel: Invalid EFI system table.");
    efi_system_table = get_vaddr((paddr_t)boot_info.system_table);

    ACPI_initialise();

    sched_queue_kernel_task(PCI_probe_devices, NULL, 0);

    proc_initialise();

    static uint8_t not_tls_array[PAGE_SIZE_4KB];
    thread_local static uint8_t __attribute__((noinit)) tls_array1[PAGE_SIZE_4KB];
    thread_local static uint8_t tls_array2[PAGE_SIZE_4KB];
    kernel_log("%x %x %x %x %x", &__tls_end, __tls_end, not_tls_array, tls_array1, tls_array2);

#if QEMU
    sched_queue_kernel_task(PS2_initialise, NULL, 0);
#endif

    sched_queue_kernel_task(sh_main, NULL, 0);

    sched_wait();
}
