#include <stdint.h>

#include "gdt.h"
#include "apic.h"
#include "time.h"
#include "vmm.h"

#include "../../kernel/macros.h"
#include "../../kernel/memory.h"

static void GDT_load_entry(gdt_entry_t* entry, gdt_access_t access, gdt_flags_t flags);
static void GDT_load_system_entry(gdt_system_entry_t* entry, void* base_raw, uint32_t limit, gdt_access_t access, gdt_flags_t flags);
static inline void GDT_load_segment_selectors();

static thread_local __attribute__((aligned(GDT_ALIGNMENT))) gdt_entry_t gdt[GDT_NUM_ENTRIES];
static thread_local __attribute__((aligned(TSS_ALIGNMENT))) tss_t tss;
static thread_local __attribute__((aligned(PAGE_SIZE_4KB), noinit)) uint8_t interrupt_stack[PAGE_SIZE_4KB];

static void GDT_load_entry(gdt_entry_t* entry, gdt_access_t access, gdt_flags_t flags) {
    *entry = (gdt_entry_t){
        .limit_low = 0xffff,
        .access = access,
        .limit_high = 0xf,
        .flags = flags.raw
    };
}

static void GDT_load_system_entry(gdt_system_entry_t* entry, void* base_raw, uint32_t limit, gdt_access_t access, gdt_flags_t flags) {
    gdt_base_t base = {.raw = (uint64_t)base_raw};

    entry->entry = (gdt_entry_t){
        .limit_low = limit & 0xffff,
        .base_low = base.low,
        .base_mid = base.mid,
        .access = access,
        .limit_high = limit >> 16,
        .flags = flags.raw,
        .base_high = base.high
    };

    entry->base_upper = base.upper;
}

static void GDT_load_segment_selectors() {
    __asm__ volatile(
        "lea rax, [reload_cs];"
        "push %0;"
        "push rax;"

        // Far return to new code segment
        "retfq;"

"reload_cs:;"
        "mov ax, %1;"
        "mov ss, ax;"
        "mov ds, ax;"
        "mov es, ax;"
        :: "i"(GDT_KERNEL_CS_SEGMENT), "i"(GDT_KERNEL_DS_SEGMENT)
    );
}

void GDT_initialise() {
    bsp_log("GDT: Initialising...");

    GDT_load_entry(gdt, (gdt_access_t){}, (gdt_flags_t){}); // Null segment
    GDT_load_entry(gdt + 1, GDT_ACCESS_KERNEL_CS, GDT_FLAGS_KERNEL_CS); // Kernel code segment
    GDT_load_entry(gdt + 2, GDT_ACCESS_KERNEL_DS, GDT_FLAGS_KERNEL_DS); // Kernel data segment
    GDT_load_entry(gdt + 3, GDT_ACCESS_USER_DS, GDT_FLAGS_USER_DS); // User data segment
    GDT_load_entry(gdt + 4, GDT_ACCESS_USER_CS, GDT_FLAGS_USER_CS); // User code segment

    // Task state segment
    GDT_load_system_entry((gdt_system_entry_t*)(gdt + 5), &tss, sizeof(tss_t) - 1, GDT_ACCESS_TSS, GDT_FLAGS_TSS);

    gdtr_t gdtr = {GDT_NUM_ENTRIES * sizeof(gdt_entry_t) - 1, gdt};
    tss.rsp0 = interrupt_stack + PAGE_SIZE_4KB;

    lgdt(gdtr);
    ltr(GDT_TSS_SEGMENT);

    GDT_load_segment_selectors();

    bsp_log("GDT: Initialised.");
}
