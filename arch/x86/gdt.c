#include <stdint.h>

#include "gdt.h"

#include "../../kernel/debug.h"

__attribute__((aligned(0x10))) static gdt_entry_t gdt[GDT_NUM_ENTRIES];

void GDT_load_entry(gdt_entry_t* entry, uint32_t base, uint32_t limit, uint8_t access, uint8_t flags) {
    *entry = (gdt_entry_t){
        .limit_low = limit & 0xffff,
        .base_low = base & 0xffff,
        .base_mid = base >> 16 & 0xff,
        .access = access,
        .flags_limit_high = flags << 4 | limit >> 16,
        .base_high = base >> 24
    };
}

void GDT_load_system_entry(gdt_system_entry_t* entry, uint64_t base, uint32_t limit, uint8_t access, uint8_t flags) {
    GDT_load_entry((gdt_entry_t*)entry, base & 0xffffffff, limit, access, flags);
    entry->base_upper = base >> 32;
}

void GDT_load() {
    kernel_log("GDT: Loading.");

    GDT_load_entry(gdt, 0, 0, 0, 0); // Null segment
    GDT_load_entry(gdt + 1, 0, 0xfffff, // Kernel CS
                   GDT_ACCESS_PRESENT | GDT_ACCESS_NON_SYSTEM | GDT_ACCESS_EXECUTABLE | GDT_ACCESS_READABLE,
                   GDT_FLAGS_PAGE_GRANULARITY | GDT_FLAGS_LONG_MODE_CODE);
    GDT_load_entry(gdt + 2, 0, 0xfffff, // Kernel DS
                   GDT_ACCESS_PRESENT | GDT_ACCESS_NON_SYSTEM | GDT_ACCESS_WRITEABLE,
                   GDT_FLAGS_PAGE_GRANULARITY | GDT_FLAGS_PROTECTED);
    GDT_load_entry(gdt + 3, 0, 0xfffff, // User DS
                   GDT_ACCESS_PRESENT | GDT_ACCESS_RING_3 | GDT_ACCESS_NON_SYSTEM | GDT_ACCESS_WRITEABLE,
                   GDT_FLAGS_PAGE_GRANULARITY | GDT_FLAGS_PROTECTED);
    GDT_load_entry(gdt + 4, 0, 0xfffff, // User CS
                   GDT_ACCESS_PRESENT | GDT_ACCESS_RING_3 | GDT_ACCESS_NON_SYSTEM | GDT_ACCESS_EXECUTABLE | GDT_ACCESS_READABLE,
                   GDT_FLAGS_PAGE_GRANULARITY | GDT_FLAGS_LONG_MODE_CODE);
    GDT_load_system_entry((gdt_system_entry_t*)(gdt + 5), 0, 0, 0, 0); // TSS

    gdtr_t gdtr = {sizeof(gdt) - 1, &gdt};
    __asm__ volatile("lgdt %0"::"m"(gdtr));

    kernel_log("GDT: Loaded.");
}
