#include <stdint.h>

#include "gdt.h"
#include "apic.h"
#include "vmm.h"

#include "../../kernel/macros.h"
#include "../../kernel/memory.h"

static void GDT_load_entry(gdt_entry_t* entry, uint32_t base, uint32_t limit, uint8_t access, uint8_t flags);
static void GDT_load_system_entry(gdt_system_entry_t* entry, void* base, uint32_t limit, uint8_t access, uint8_t flags);
static inline void GDT_load_segment_selectors();

static __attribute__((aligned(GDT_ALIGNMENT))) gdt_entry_t bsp_gdt[GDT_NUM_ENTRIES];
static __attribute__((aligned(TSS_ALIGNMENT))) tss_t bsp_tss;
static __attribute__((aligned(PAGE_SIZE_4KB), noinit)) uint8_t bsp_interrupt_stack[PAGE_SIZE_4KB];

static void GDT_load_entry(gdt_entry_t* entry, uint32_t base, uint32_t limit, uint8_t access, uint8_t flags) {
    *entry = (gdt_entry_t){
        .limit_low = limit & 0xffff,
        .base_low = base & 0xffff,
        .base_mid = base >> 16 & 0xff,
        .access.raw = access,
        .flags_limit_high = flags << 4 | limit >> 16,
        .base_high = base >> 24
    };
}

static void GDT_load_system_entry(gdt_system_entry_t* entry, void* base, uint32_t limit, uint8_t access, uint8_t flags) {
    GDT_load_entry((gdt_entry_t*)entry, (uint64_t)base & 0xffffffff, limit, access, flags);
    entry->base_upper = (uint64_t)base >> 32;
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
        "mov fs, ax;"
        "mov gs, ax;"
        :: "i"(GDT_KERNEL_CS_SEGMENT), "i"(GDT_KERNEL_DS_SEGMENT)
    );
}

void GDT_initialise() {
    bsp_log("GDT: Initialising.");

    // BSP calls this function before VMM is initialised
    void* interrupt_stack = bsp_interrupt_stack;
    gdt_entry_t* gdt = bsp_gdt;
    tss_t* tss = &bsp_tss;

    if (!is_bsp()) {
        interrupt_stack = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB);
        memset(interrupt_stack, 0, PAGE_SIZE_4KB);
        gdt = interrupt_stack + PAGE_SIZE_4KB - GDT_NUM_ENTRIES * sizeof(gdt_entry_t);
        tss = (void*)gdt - sizeof(tss_t);
    }

    // Null segment
    GDT_load_entry(gdt, 0, 0, 0, 0);
    // Kernel code segment
    GDT_load_entry(gdt + 1, 0, 0xfffff, GDT_ACCESS_KERNEL_CS, GDT_FLAGS_KERNEL_CS);
    // Kernel data segment
    GDT_load_entry(gdt + 2, 0, 0xfffff, GDT_ACCESS_KERNEL_DS, GDT_FLAGS_KERNEL_DS);
    // User data segment
    GDT_load_entry(gdt + 3, 0, 0xfffff, GDT_ACCESS_USER_DS, GDT_FLAGS_USER_DS);
    // User code segment
    GDT_load_entry(gdt + 4, 0, 0xfffff, GDT_ACCESS_USER_CS, GDT_FLAGS_USER_CS);
    // Task state segment
    GDT_load_system_entry((gdt_system_entry_t*)(gdt + 5), tss, sizeof(tss_t) - 1, GDT_ACCESS_TSS, GDT_FLAGS_TSS);

    gdtr_t gdtr = {GDT_NUM_ENTRIES * sizeof(gdt_entry_t) - 1, gdt};
    tss->rsp0 = tss; // Remaining part of allocated buffer forms the interrupt stack

    __asm__ volatile(
        "lgdt %0;"
        "ltr %w1;"
        :: "m"(gdtr), "a"(GDT_TSS_SEGMENT)
    );

    GDT_load_segment_selectors();

    bsp_log("GDT: Loaded.");
}
