#include <stddef.h>

#include <efi.h>

#include "efi_other.h"
#include "efi_macros.h"
#include "efi_print.h"

#include "../kernel/config.h"

#include "../arch/x86/apic.h"
#include "../arch/x86/asm.h"
#include "../arch/x86/vmm.h"

#undef x2apic_write
#define x2apic_write(reg, val) wrmsr(X2APIC_REG_MSR(reg), val)

void efi_set_control_registers() {
    cli();
    clac();

    cr0_t cr0 = {.pe = 1, .mp = 1, .et = 1, .ne = 1, .wp = 1, .pg = 1};
    set_reg(cr0, cr0.raw);

    cr4_t cr4 = {.de = 1, .pae = 1, .mce = 1, .pge = 1, .osfxsr = 1, .osxmmexcpt = 1, .fsgsbase = 1, .pcide = 1, .osxsave = 1, .smep = 1, .smap = 1};
    set_reg(cr4, cr4.raw);

    efer_t efer = {.sce = 1, .lme = 1, .lma = 1, .nxe = 1};
    wrmsr(MSR_IA32_EFER, efer.raw);

    pat_msr_t pat_msr = {.pat0 = PAT_WB, .pat1 = PAT_WT, .pat2 = PAT_WC, .pat3 = PAT_UC, .pat4 = PAT_WB, .pat5 = PAT_WT, .pat6 = PAT_UCM, .pat7 = PAT_UC};
    wrmsr(MSR_IA32_PAT, pat_msr.raw);

    xcr0_t xcr0 = {.x87 = 1, .sse = 1, .avx = 1};
    xsetbv(0, xcr0.raw);

#if HWP_ENABLED
    wrmsr(MSR_IA32_PM_ENABLE, 1);
    msr_ia32_hwp_capabilities_t hwp_cap = {.raw = rdmsr(MSR_IA32_HWP_CAPABILITIES)};
    msr_ia32_hwp_request_t hwp_req = {.raw = rdmsr(MSR_IA32_HWP_REQUEST)};
    hwp_req.maximum_performance = hwp_cap.highest_performance;
    hwp_req.minimum_performance = hwp_cap.highest_performance;
    wrmsr(MSR_IA32_HWP_REQUEST, hwp_req.raw);
#endif
}

size_t TSC_get_frequency() {
#if KVM
    size_t freq = rdmsr(MSR_HV_X64_TSC_FREQUENCY);
#else
    size_t freq = cpuid(CPUID_CLOCK_FREQUENCY, 0, eax) * 1000000;
#endif
    return freq ? freq : 1;
}

#if !ENABLE_EXITBOOTSERVICES
void efi_disable_lapic_interrupts() {
    wrmsr(MSR_LAPIC_BASE, rdmsr(MSR_LAPIC_BASE) | X2APIC_ENABLED);

    x2apic_write(tpr, 0);
    x2apic_write(sivr, ((lapic_sivr_t){.spurious_vector = SPURIOUS_VECTOR, .apic_enable = 1}.raw));
    x2apic_write(lvt_lint0, ((lapic_lvt_lint_t){.mask = 1}.raw));
    x2apic_write(lvt_lint1, ((lapic_lvt_lint_t){.mask = 1}.raw));
    x2apic_write(lvt_timer, ((lapic_lvt_timer_t){.mask = 1}.raw));

    uefi_log("UEFI: Disabled local APIC interrupts.");
}
#endif
