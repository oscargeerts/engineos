#include <stddef.h>

#include <efi.h>

#include "efi_other.h"
#include "efi_macros.h"
#include "efi_print.h"

#include "../kernel/proc.h"

#include "../arch/x86/apic.h"
#include "../arch/x86/asm.h"

void efi_set_control_registers() {
    __asm__ volatile("cli");

    // Enable PGE, FSGSBASE, PCID, and SSE/AVX exceptions
    set_reg(cr4, get_reg(cr4) | 0x70080);

    // Enable System Call Extensions
    MSR_write(MSR_IA32_EFER, MSR_read(MSR_IA32_EFER) | 0x1);

    // Set PAT[6] to specify write combining
    MSR_write(MSR_IA32_PAT, (MSR_read(MSR_IA32_PAT) & 0xff00ffff) | 0x00010000);

    // Enable SSE and AVX
    set_XCR(XCR0, get_XCR(XCR0) | 0x6);
}

size_t TSC_get_frequency() {
#if QEMU
    size_t freq = MSR_read(HV_X64_MSR_TSC_FREQUENCY);
#else
    size_t freq = cpuid(CPUID_CLOCK_FREQUENCY, 0, eax) * 1000000;
#endif
    return freq ? freq : 1;
}

void efi_disable_lapic_interrupts() {
    MSR_write(MSR_LAPIC_BASE, MSR_read(MSR_LAPIC_BASE) | X2APIC_ENABLED);

    x2apic_write(tpr, 0);
    x2apic_write(sivr, ((lapic_sivr_t){.spurious_vector = SPURIOUS_VECTOR, .apic_enable = 1}.raw));
    x2apic_write(lvt_lint0, ((lapic_lvt_lint_t){.mask = 1}.raw));
    x2apic_write(lvt_lint1, ((lapic_lvt_lint_t){.mask = 1}.raw));
    x2apic_write(lvt_timer, ((lapic_lvt_timer_t){.mask = 1}.raw));

    uefi_log("UEFI: Disabled local APIC interrupts.");
}
