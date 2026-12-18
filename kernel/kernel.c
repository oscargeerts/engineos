#include <stdint.h>

#include "kernel.h"
#include "boot_info.h"
#include "config.h"
#include "debug.h"
#include "display.h"
#include "memory.h"
#include "panic.h"
#include "proc.h"
#include "sched.h"
#include "tty.h"

#include "../arch/x86/acpi.h"
#include "../arch/x86/apic.h"
#include "../arch/x86/asm.h"
#include "../arch/x86/gdt.h"
#include "../arch/x86/idt.h"
#include "../arch/x86/ioapic.h"
#include "../arch/x86/iommu.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

#include "../drivers/pci.h"
#include "../drivers/ps2.h"

#include "../fs/ext4.h"

#include "../shell/shell.h"

boot_info_t* boot_info;
EFI_SYSTEM_TABLE* efi_system_table;

__attribute__ ((noreturn)) void die() {
    kernel_log("SYSTEM: Dead.");
    for (;;) __asm__ volatile("cli; hlt");
    unreachable();
}

__attribute__ ((noreturn)) void reboot() {
    kernel_log("SYSTEM: Rebooting.");

    // Triple fault
    idtr_t null_idt = (idtr_t){.limit = 0};
    lidt(null_idt);
    __asm__ volatile("int 0x8");

    die();
}

__attribute__ ((noreturn)) void shutdown() {
    kernel_log("SYSTEM: Shutting down.");

    if (DEFERED_LOGGING) debug_log_flush();

    if (QEMU) outw(QEMU_POWER_PORT, QEMU_SHUTDOWN);
    else efi_system_table->RuntimeServices->ResetSystem(EfiResetShutdown, EFI_SUCCESS, 0, NULL);

    die();
}

int kernel_main(boot_info_t* boot_info_ptr) {
    static __attribute__((noinit)) uint8_t init_stack[PAGE_SIZE_4KB];
    set_stack(init_stack + PAGE_SIZE_4KB);

    panicif(boot_info_ptr == NULL, "Kernel: Invalid boot info.");
    boot_info = get_vaddr_kernel((paddr_t)boot_info_ptr);
    boot_info->kernel = get_vaddr_kernel((paddr_t)boot_info->kernel);

    cpu_info = (cpu_info_t){.is_bsp = true, .lapic_id = cpuid(1, 0, ebx) >> 24};

    display_initialise();
    tty_initialise();

    kernel_log("Kernel: Initialising with initial stack at %x.", init_stack + PAGE_SIZE_4KB);

    GDT_initialise();
    IDT_initialise();

    PMM_initialise();
    VMM_initialise();

    panicif(boot_info->system_table == NULL, "Kernel: Invalid EFI system table.");
    efi_system_table = get_vaddr((paddr_t)boot_info->system_table);

    ACPI_initialise();

    proc_initialise();

    sched_queue_kernel_task(PCI_probe_devices, NULL, 0);

    sched_queue_kernel_task(ioapic_initialise, NULL, 0);

#if PS2
    sched_queue_kernel_task(PS2_initialise, NULL, 0);
#endif

    x2apic_write(tcdr, DIVIDE_BY_1);
    x2apic_write(lvt_timer, ((lapic_lvt_timer_t){.vector = TIMER_VECTOR, .timer_mode = ONE_SHOT}.raw));
    x2apic_write(icnt, 1000000000);
    kernel_log("timer start");

    sched_queue_kernel_task(sh_main, NULL, 0);

    sched_wait();
}
