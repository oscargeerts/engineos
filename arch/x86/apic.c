#include <stddef.h>

#include "apic.h"
#include "acpi.h"
#include "asm.h"
#include "cpu_info.h"
#include "gdt.h"
#include "idt.h"
#include "locks.h"
#include "syscall.h"
#include "time.h"
#include "vmm.h"

#include "../../kernel/config.h"
#include "../../kernel/elf.h"
#include "../../kernel/kernel.h"
#include "../../kernel/memory.h"
#include "../../kernel/sched.h"

extern void ap_trampoline();
static void ap_load_info(uint8_t lapics[], size_t num_lapics);

static void x2apic_enable();

static void x2apic_broadcast_init_ipi();
static void x2apic_broadcast_sipi();

static size_t bsp_lapic_id;

static size_t ap_bitfield;
static size_t ap_initialised_bitfield;

static paddr_t kernel_cr3;
static idtr_t kernel_idtr;

static uint8_t (*ap_stacks)[PAGE_SIZE_4KB];
static cpu_info_t* ap_cpu_infos;

bool all_aps_initialised() {
    return ap_bitfield == ap_initialised_bitfield;
}

bool no_aps_initialised() {
    return ap_initialised_bitfield == (1ull << bsp_lapic_id);
}

void __attribute__((noreturn)) ap_start() {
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

    set_reg(cr3, kernel_cr3);
    lidt(kernel_idtr);

    size_t lapic_id = cpuid(1, 0, ebx) >> 24;
    set_stack(ap_stacks + (lapic_id + 1) * PAGE_SIZE_4KB);

    cpu_info_t* cpu_info_ptr = (void*)ap_cpu_infos + lapic_id * PAGE_SIZE_4KB * num_pages(sizeof(cpu_info_t));
    wrgsbase_kernel(0);
    wrgsbase(cpu_info_ptr);

    cpu_info->is_bsp = false;
    cpu_info->lapic_id = lapic_id;
    cpu_info->kernel_rsp = ap_stacks + (lapic_id + 1) * PAGE_SIZE_4KB;
    cpu_info->curr_proc = &kernel_proc;

    GDT_initialise();

    wrmsr(MSR_IA32_STAR, (GDT_USER_DS_SEGMENT-0x8)<<48 | GDT_KERNEL_CS_SEGMENT<<32);
    wrmsr(MSR_IA32_LSTAR, (size_t)syscall_entry);
    wrmsr(MSR_IA32_SFMASK, (rflags_t){.tf = 1, .ie = 1, .df = 1, .ac = 1}.raw);

    wrmsr(MSR_LAPIC_BASE, rdmsr(MSR_LAPIC_BASE) | X2APIC_ENABLED);
    wrmsr(MSR_LAPIC_BASE, rdmsr(MSR_LAPIC_BASE) | XAPIC_ENABLED);
    x2apic_write(sivr, ((lapic_sivr_t){.spurious_vector = SPURIOUS_VECTOR, .apic_enable = 1}.raw));
    x2apic_write(tpr, 0);

    thread_locked ap_initialised_bitfield |= (1 << lapic_id);
    sched_wait();
}

static void ap_load_info(uint8_t lapics[], size_t num_lapics) {
    for (size_t i = 0; i < num_lapics; i++) {
        ap_bitfield |= 1 << lapics[i];
    }

    ap_initialised_bitfield |= (1 << cpu_info->lapic_id);

    kernel_cr3 = get_reg(cr3);
    kernel_idtr = sidt();

    ap_stacks = VMM_alloc_pages_kernelmode(num_lapics, PAGE_SIZE_4KB);
    ap_cpu_infos = VMM_alloc_pages_kernelmode(num_lapics * num_pages(sizeof(cpu_info_t)), PAGE_SIZE_4KB);
}

static void x2apic_broadcast_init_ipi() {
#if KVM
    lapic_icr_t init_ipi = {.delivery_mode = DELIVERY_INIT, .init_deassert = NO_DEASSERT};
    vmcall(KVM_HC_SEND_IPI, ap_bitfield ^ (1 << cpu_info->lapic_id), 0, 0, init_ipi.raw);
#else
    lapic_icr_t init_ipi = {.dest_type = DEST_ALL_NON_SELF, .delivery_mode = DELIVERY_INIT, .init_deassert = NO_DEASSERT};
    x2apic_write(icr, init_ipi.raw);
#endif
}

static void x2apic_broadcast_sipi() {
    paddr_t vector = get_paddr_kernel((void*)ap_trampoline) >> 12;
#if KVM
    lapic_icr_t sipi = {.vector = vector, .delivery_mode = DELIVERY_SIPI, .init_deassert = NO_DEASSERT};
    vmcall(KVM_HC_SEND_IPI, ap_bitfield ^ (1 << cpu_info->lapic_id), 0, 0, sipi.raw);
#else
    lapic_icr_t sipi = {.vector = vector, .dest_type = DEST_ALL_NON_SELF, .delivery_mode = DELIVERY_SIPI, .init_deassert = NO_DEASSERT};
    x2apic_write(icr, sipi.raw);
#endif
}

int lapics_initialise(uint8_t lapics[], size_t num_lapics) {
    kernel_log("APIC: Initialising %d Local APICs...", num_lapics);

    ap_load_info(lapics, num_lapics);

    wrmsr(MSR_LAPIC_BASE, rdmsr(MSR_LAPIC_BASE) | X2APIC_ENABLED);

    x2apic_write(tpr, 0);
    x2apic_write(sivr, ((lapic_sivr_t){.spurious_vector = SPURIOUS_VECTOR, .apic_enable = 1}.raw));
    x2apic_write(lvt_lint0, ((lapic_lvt_lint_t){.mask = 1}.raw));
    x2apic_write(lvt_lint1, ((lapic_lvt_lint_t){.mask = 1}.raw));
    x2apic_write(lvt_timer, ((lapic_lvt_timer_t){.mask = 1}.raw));

#if ENABLE_SMP
    x2apic_broadcast_init_ipi();
    x2apic_broadcast_sipi();

    if (QEMU) spin_while(no_aps_initialised());
    else spin_while(!all_aps_initialised());
#endif

    kernel_log("APIC: Initialised all %d Local APICs.", num_lapics);
    return 0;
}

void x2apic_send_ipi(size_t lapic_id, uint8_t vector) {
#if KVM
    lapic_icr_t icr = {.vector = vector, .init_deassert = NO_DEASSERT};
    vmcall(KVM_HC_SEND_IPI, 1 << lapic_id, 0, 0, icr.raw);
#else
    lapic_icr_t ipi = {.vector = vector, .init_deassert = NO_DEASSERT, .ap_id = lapic_id};
    x2apic_write(icr, ipi.raw);
#endif
}

void x2apic_broadcast_ipi(uint8_t vector, lapic_dest_t dest) {
    lapic_icr_t ipi = {.vector = vector, .dest_type = dest, .init_deassert = NO_DEASSERT};
    x2apic_write(icr, ipi.raw);
}

void x2apic_install_msi_x_interrupt(volatile msi_x_table_entry_t* entry, size_t vector) {
    uint64_t lapic_base = rdmsr(MSR_LAPIC_BASE) & ~0xfff;
    entry->msg_addr = (void*)(lapic_base | cpu_info->lapic_id << 12);
    entry->msg_data = vector;
    entry->vector_ctrl.raw = 0;
}

void x2apic_send_eoi() {
    x2apic_write(eoi, 0);
}

void timer_interrupt_handler(isr_stack_frame_t* stack_frame) {
    kernel_log("timer");

    (void)stack_frame;
    x2apic_send_eoi();
}

void x2apic_set_timer(size_t cycles) {
    x2apic_write(lvt_timer, ((lapic_lvt_timer_t){.vector = TIMER_VECTOR, .timer_mode = TSC_DEADLINE}.raw));
    wrmsr(MSR_IA32_TSC_DEADLINE, rdtsc() + cycles);

    kernel_log("APIC: Set timer for %d cycles.", cycles);
}
