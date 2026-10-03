#include <stddef.h>

#include "apic.h"
#include "acpi.h"
#include "asm.h"
#include "gdt.h"
#include "idt.h"
#include "syscall.h"
#include "time.h"
#include "vmm.h"

#include "../../kernel/sched.h"

extern void ap_trampoline();
static void ap_load_info(size_t num_lapics);

static volatile lapic_regs_t* lapic_regs = NULL;

static void* ap_stacks = NULL;
static paddr_t cr3;
static gdtr_t gdtr;
static idtr_t idtr;

void __attribute__((noreturn)) ap_start() {
    __asm__ volatile(
        "mov cr3, rax;"
        "lidt %1;"

        "mov rsp, %2;"
        "mov rbp, %2;"

        "sti;"
        :: "a"(cr3), "g"(idtr), "g"(ap_stacks + lapic_id() * PAGE_SIZE_4KB)
        : "memory"
    );

    GDT_initialise();

    MSR_write(MSR_IA32_STAR, (GDT_USER_DS_SEGMENT-0x8)<<48 | GDT_KERNEL_CS_SEGMENT<<32);
    MSR_write(MSR_IA32_LSTAR, (size_t)syscall_entry);
    MSR_write(MSR_IA32_SFMASK, (rflags_t){.tf = 1, .ie = 1, .df = 1}.raw);

    MSR_write(MSR_LAPIC_BASE, MSR_read(MSR_LAPIC_BASE) | X2APIC_ENABLED);
    x2apic_write(sivr, ((lapic_sivr_t){.spurious_vector = SPURIOUS_VECTOR, .apic_enable = 1}.raw));
    x2apic_write(tpr, 0);

    sched_wait();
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

int lapics_initialise(void* base, size_t num_lapics) {
    kernel_log("APIC: Initialising %d Local APICs...", num_lapics);

    lapic_regs = base;
    ap_load_info(num_lapics);

    MSR_write(MSR_LAPIC_BASE, MSR_read(MSR_LAPIC_BASE) | X2APIC_ENABLED);

    x2apic_write(sivr, ((lapic_sivr_t){.spurious_vector = SPURIOUS_VECTOR, .apic_enable = 1}.raw));
    x2apic_write(tpr, 0);
    x2apic_write(lvt_lint0, ((lapic_lvt_lint_t){.mask = 1}.raw));
    x2apic_write(lvt_lint1, ((lapic_lvt_lint_t){.mask = 1}.raw));
    x2apic_write(lvt_timer, ((lapic_lvt_timer_t){.mask = 1}.raw));

    lapic_icr_t init_ipi = {.dest_type = DEST_ALL_NON_SELF, .delivery_mode = DELIVERY_INIT, .init_deassert = NO_DEASSERT};
    x2apic_write(icr, init_ipi.raw);

    paddr_t vector = get_paddr_kernel((void*)ap_trampoline) >> 12;
    lapic_icr_t sipi = {.vector = vector, .dest_type = DEST_ALL_NON_SELF, .delivery_mode = DELIVERY_SIPI, .init_deassert = NO_DEASSERT};
    x2apic_write(icr, sipi.raw);

    kernel_log("APIC: Initialised all %d Local APICs.", num_lapics);
    return 0;
}

void lapic_send_ipi(size_t lapic_id, uint8_t vector) {
    lapic_icr_t ipi = {.vector = vector, .init_deassert = NO_DEASSERT, .ap_id = lapic_id};
    x2apic_write(icr, ipi.raw);
}

void lapic_broadcast_ipi(uint8_t vector, lapic_dest_t dest) {
    lapic_icr_t ipi = {.vector = vector, .dest_type = dest, .init_deassert = NO_DEASSERT};
    x2apic_write(icr, ipi.raw);
}

void lapic_send_eoi() {
    x2apic_write(eoi, 0);
}
