#include <stddef.h>

#include "apic.h"
#include "acpi.h"
#include "asm.h"
#include "gdt.h"
#include "idt.h"
#include "syscall.h"
#include "time.h"
#include "vmm.h"

#include "../../kernel/debug.h"

extern void ap_trampoline();
static void ap_load_info(size_t num_lapics);

static volatile lapic_regs_t* lapic_regs = NULL;

static void* ap_stacks = NULL;
static paddr_t cr3;
static gdtr_t gdtr;
static idtr_t idtr;

static kernel_task_t kernel_task;

void ap_start() {
    __asm__ volatile(
        "mov cr3, rax;"
        "lgdt %1;"
        "lidt %2;"

        "mov rsp, %3;"
        "mov rbp, %3;"

        "sti;"
        :: "a"(cr3), "g"(gdtr), "g"(idtr), "g"(ap_stacks + lapic_id() * PAGE_SIZE_4KB)
        : "memory"
    );

    MSR_write(MSR_IA32_STAR, (GDT_USER_DS_SEGMENT-0x8)<<48 | GDT_KERNEL_CS_SEGMENT<<32);
    MSR_write(MSR_IA32_LSTAR, (size_t)syscall_entry);
    MSR_write(MSR_IA32_SFMASK, (rflags_t){.tf = 1, .ie = 1, .df = 1}.raw);

    ap_wait();
}

void __attribute__((noreturn)) ap_wait() {
    kernel_task_sig_t function;
    void* args;

    for (;;) {
        thread_locked (__ATOMIC_RELAXED) {
            spin_while (!kernel_task.task_ready);

            function = kernel_task.function;
            kernel_task.function = NULL;

            args = kernel_task.args;
            kernel_task.args = NULL;

            kernel_task.task_ready = 0;
        }

        function(args);
    }
}

int ap_queue_kernel_task(kernel_task_sig_t task, void* args) {
    spin_while (kernel_task.task_ready);

    kernel_task.function = task;
    kernel_task.args = args;
    kernel_task.task_ready = 1;

    return 0;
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

int lapics_initialise(void* base, uint8_t* lapic_ids, size_t num_lapics) {
    kernel_log("APIC: Initialising %d Local APICs...", num_lapics);

    lapic_regs = base;
    ap_load_info(num_lapics);

    MSR_write(MSR_LAPIC_BASE, MSR_read(MSR_LAPIC_BASE) | X2APIC_ENABLED);

    x2apic_write(sivr, ((lapic_sivr_t){.spurious_int_vector = 0xff, .apic_enable = 1}.raw));
    x2apic_write(tpr, 0);

    size_t bsp_lapic_id = lapic_id();
    for (size_t i = 0; i < num_lapics; i++) {
        if (unlikely(lapic_ids[i] == bsp_lapic_id)) continue;

        lapic_icr_t init_ipi = {.delivery_mode = DELIVERY_INIT, .init_deassert = NO_DEASSERT, .ap_id = lapic_ids[i]};
        x2apic_write(icr, init_ipi.raw);
    }

    paddr_t vector = get_paddr_kernel((void*)ap_trampoline) >> 12;
    lapic_icr_t sipi = {.vector = vector, .dest_type = DEST_NON_BSP, .delivery_mode = DELIVERY_SIPI, .init_deassert = NO_DEASSERT};
    x2apic_write(icr, sipi.raw);

    kernel_log("APIC: Initialised all %d Local APICs.", num_lapics);
    return 0;
}

void lapic_send_eoi() {
    x2apic_write(eoi, 0);
}
