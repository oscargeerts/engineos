#include <stdint.h>

#include "apic.h"
#include "acpi.h"
#include "asm.h"
#include "time.h"
#include "vmm.h"

#include "../../kernel/debug.h"
#include "../../kernel/memory.h"

void __attribute__((naked, section(".ap_trampoline"))) ap_trampoline() {
    __asm__ volatile(
        "mov eax, 0x12345678;"
        "1:jmp 1b;"
    );
}

int lapic_initialise(volatile lapic_regs_t* lapic_regs, volatile acpi_madt_lapic_t* lapic) {
    kernel_log("APIC: Initialising Local APIC %d", lapic->apic_id);

    if (lapic->apic_id == lapic_regs->id.reg) {
        lapic_regs->sivr.reg = (lapic_sivr_t){.reg.spurious_int_vector = 0xff, .reg.apic_enable = 1}.reg;
        lapic_regs->tpr.reg = 0;
        return 0;
    }

    paddr_t trampoline_vector = get_paddr_kernel(ap_trampoline) >> 12;

    lapic_regs->icr.reg2.ap_id = lapic->apic_id;
    lapic_regs->icr.reg1 = (lapic_icr_t){
        .reg1.delivery_mode = LAPIC_DELIVERY_INIT,
        .reg1.clear_for_init_deassert = 1,
        .reg1.set_for_init_deassert = 0,
    }.reg1;
    spin_while(lapic_regs->rrd.reg >> 12 & 1);

    lapic_regs->icr.reg2.ap_id = lapic->apic_id;
    lapic_regs->icr.reg1 = (lapic_icr_t){
        .reg1.vector = trampoline_vector,
        .reg1.delivery_mode = LAPIC_DELIVERY_SIPI,
        .reg1.clear_for_init_deassert = 1,
        .reg1.set_for_init_deassert = 0,
    }.reg1;
    spin_while(lapic_regs->rrd.reg >> 12 & 1);

    return 0;
}
