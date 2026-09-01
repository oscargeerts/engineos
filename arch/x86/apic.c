#include <stddef.h>

#include "apic.h"
#include "acpi.h"
#include "asm.h"
#include "gdt.h"
#include "interrupts.h"
#include "time.h"
#include "vmm.h"

#include "../../kernel/debug.h"

extern void ap_trampoline();
static void ap_load_info(size_t num_lapics);

static void* ap_stacks = NULL;

static paddr_t cr3;
static gdtr_t gdtr;
static idtr_t idtr;

void ap_start() {
    __asm__ volatile(
        "mov cr3, rax;"
        "lgdt %1;"
        "lidt %2;"
        "mov rsp, %3;"
        "mov rbp, %3;"
        :: "a"(cr3), "g"(gdtr), "g"(idtr), "g"(ap_stacks + lapic_id() * PAGE_SIZE_4KB)
    );

    for(;;) __asm__ volatile("hlt");
}

static void ap_load_info(size_t num_lapics) {
    __asm__ volatile(
        "mov rax, cr3;"
        "sgdt %1;"
        "sidt %2"
        : "=a"(cr3), "=m"(gdtr), "=m"(idtr)
    );

    ap_stacks = VMM_alloc_pages(num_lapics, PAGE_SIZE_4KB);
}

int lapics_initialise(volatile lapic_regs_t* lapic_regs, uint8_t* lapic_ids, size_t num_lapics) {
    kernel_log("APIC: Initialising %d Local APICs...", num_lapics);

    ap_load_info(num_lapics);

    //lapic_regs->sivr = (lapic_sivr_t){.spurious_int_vector = 0xff, .apic_enable = 1};
    lapic_regs->tpr = 0;

    size_t bsp_lapic_id = lapic_id();
    for (size_t i = 0; i < num_lapics; i++) {
        if (lapic_ids[i] == bsp_lapic_id) continue;

        lapic_regs->icr2.ap_id = lapic_ids[i];
        lapic_regs->icr1 = (lapic_icr1_t){.delivery_mode = LAPIC_DELIVERY_INIT, .init_deassert = INIT_NO_DEASSERT};
        spin_while (lapic_regs->rrd >> 12 & 1);

        paddr_t vector = get_paddr_kernel((void*)ap_trampoline) >> 12;
        lapic_regs->icr2.ap_id = lapic_ids[i];
        lapic_regs->icr1 = (lapic_icr1_t){.vector = vector, .delivery_mode = LAPIC_DELIVERY_SIPI, .init_deassert = INIT_NO_DEASSERT};
        spin_while (lapic_regs->rrd >> 12 & 1);
    }

    kernel_log("APIC: Initialised all %d Local APICs.", num_lapics);
    return 0;
}

int ioapic_initialise(acpi_madt_ioapic_t* ioapic_info) {
    volatile uint32_t* ioregsel = get_vaddr(ioapic_info->ioapic_addr);
    volatile uint32_t* ioregwin = get_vaddr(ioapic_info->ioapic_addr + 0x10);

    kernel_log("IOAPIC: Initialising...");

    for (int i = 0; i < 64; i++) {
        *ioregsel = i;
        kernel_log("%x", *ioregwin);
    }

    return 0;
}
