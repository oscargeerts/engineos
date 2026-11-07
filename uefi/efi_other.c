#include <stddef.h>

#include <efi.h>

#include "efi_other.h"
#include "efi_macros.h"
#include "efi_print.h"

#include "../kernel/proc.h"

#include "../arch/x86/apic.h"
#include "../arch/x86/asm.h"
#include "../arch/x86/vmm.h"

void efi_set_control_registers() {
    __asm__ volatile("cli");

    cr0_t cr0 = {.pe = 1, .mp = 1, .em = 0, .ts = 0, .et = 1, .ne = 1, .wp = 1, .am = 0, .nw = 0, .cd = 0, .pg = 1};
    set_reg(cr0, cr0.raw);

    cr4_t cr4 = {.vme = 0, .pvi = 0, .tsd = 0, .de = 1, .pse = 0, .pae = 1, .mce = 1, .pge = 1, .pce = 0, .osfxsr = 1, .osxmmexcpt = 1, .ump = 0, .la57 = 0, .vmxe = 0, .smxe = 0, .fsgsbase = 1, .pcide = 1, .osxsave = 1, .smep = 0, .smap = 0, .pxe = 0, .cet = 0, .pks = 0};
    set_reg(cr4, cr4.raw);

    efer_t efer = {.sce = 1, .lme = 1, .lma = 1, .nxe = 1, .svme = 0, .lmsle = 0, .ffxsr = 0, .tce = 0};
    MSR_write(MSR_IA32_EFER, efer.raw);

    pat_msr_t pat_msr = {.pat0 = PAT_WB, .pat1 = PAT_WT, .pat2 = PAT_WC, .pat3 = PAT_UC, .pat4 = PAT_WB, .pat5 = PAT_WT, .pat6 = PAT_UCM, .pat7 = PAT_UC};
    MSR_write(MSR_IA32_PAT, pat_msr.raw);

    xcr0_t xcr0 = {.x87 = 1, .sse = 1, .avx = 1, .bndreg = 0, .bndcsr = 0, .opmask = 0, .zmm_hi256 = 0, .hi16_zmm = 0, .pkru = 0};
    set_XCR(XCR0, xcr0.raw);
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
