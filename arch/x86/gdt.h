#pragma once

#include <stdint.h>

#define GDT_NUM_ENTRIES 7

#define GDT_ACCESS_ACCESSED (1<<0)
#define GDT_ACCESS_READABLE (1<<1)
#define GDT_ACCESS_WRITEABLE (1<<1)
#define GDT_ACCESS_CONFORMING (1<<2)
#define GDT_ACCESS_GROWS_DOWN (1<<2)
#define GDT_ACCESS_EXECUTABLE (1<<3)
#define GDT_ACCESS_NON_SYSTEM (1<<4)
#define GDT_ACCESS_RING_3 (3<<5)
#define GDT_ACCESS_PRESENT (1<<7)

#define GDT_ACCESS_TYPE_LDT 0x2
#define GDT_ACCESS_TYPE_TSS 0x9
#define GDT_ACCESS_TYPE_TSS_BUSY 0xb

#define GDT_FLAGS_LONG_MODE_CODE (1<<1)
#define GDT_FLAGS_PROTECTED (1<<2)
#define GDT_FLAGS_PAGE_GRANULARITY (1<<3)

typedef struct __attribute__((packed)) {
	uint16_t limit_low;
	uint16_t base_low;
	uint8_t base_mid;
	uint8_t access;
	uint8_t flags_limit_high;
	uint8_t base_high;
} gdt_entry_t;

typedef struct __attribute__((packed)) {
    gdt_entry_t entry;
    uint32_t base_upper;
    uint32_t reserved;
} gdt_system_entry_t;

typedef struct __attribute__((packed)) {
	uint16_t limit;
	void* base;
} gdtr_t;

void GDT_load_entry(gdt_entry_t* entry, uint32_t base, uint32_t limit, uint8_t access, uint8_t flags);
void GDT_load_system_entry(gdt_system_entry_t* entry, uint64_t base, uint32_t limit, uint8_t access, uint8_t flags);

void GDT_load();
