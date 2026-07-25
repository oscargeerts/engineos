#include <stdint.h>

#include "gdt.h"
#include "vmm.h"

#include "../../kernel/debug.h"

// arch/x86/gdt_load_segments.asm
extern void GDT_load_segments();

static void GDT_load_entry(gdt_entry_t* entry, uint32_t base, uint32_t limit, uint8_t access, uint8_t flags);
static void GDT_load_system_entry(gdt_system_entry_t* entry, void* base, uint32_t limit, uint8_t access, uint8_t flags);

static __attribute__((section(".data_lowmem"), aligned(GDT_ALIGNMENT))) gdt_entry_t gdt[GDT_NUM_ENTRIES];
static __attribute__((section(".data_lowmem"), aligned(TSS_ALIGNMENT))) tss_t tss;
static __attribute__((aligned(PAGE_SIZE_2MB))) uint8_t interrupt_stack[PAGE_SIZE_2MB];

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

void GDT_initialise() {
    kernel_log("GDT: Initialising.");

    // TODO: Find a cleaner way to express this (bitfield struct for entries?)
    // Though, it is an inherently ugly operation.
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
    GDT_load_system_entry((gdt_system_entry_t*)(gdt + 5), &tss, sizeof(tss) - 1, GDT_ACCESS_TSS, GDT_FLAGS_TSS);

    gdtr_t gdtr = {sizeof(gdt) - 1, &gdt};

    tss.rsp0 = interrupt_stack + PAGE_SIZE_2MB;

    __asm__ volatile(
        "lgdt %0;"
        "ltr %w1;"
        ::"m"(gdtr), "a"(5*0x8)
    );

    // arch/x86/gdt_load_segments.asm
    GDT_load_segments();

    kernel_log("GDT: Loaded.");
}
