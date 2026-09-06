#pragma once

#include <stdint.h>

#define GDT_NUM_ENTRIES 7

#define GDT_ALIGNMENT 0x10
#define TSS_ALIGNMENT 0x10

#define GDT_KERNEL_CS_SEGMENT 0x8ULL
#define GDT_KERNEL_DS_SEGMENT 0x10ULL
#define GDT_USER_DS_SEGMENT 0x18ULL
#define GDT_USER_CS_SEGMENT 0x20ULL
#define GDT_TSS_SEGMENT 0x28ULL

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

#define GDT_ACCESS_KERNEL_CS (GDT_ACCESS_PRESENT | GDT_ACCESS_NON_SYSTEM | GDT_ACCESS_EXECUTABLE | GDT_ACCESS_READABLE)
#define GDT_ACCESS_KERNEL_DS (GDT_ACCESS_PRESENT | GDT_ACCESS_NON_SYSTEM | GDT_ACCESS_WRITEABLE)
#define GDT_ACCESS_USER_DS (GDT_ACCESS_PRESENT | GDT_ACCESS_RING_3 | GDT_ACCESS_NON_SYSTEM | GDT_ACCESS_WRITEABLE)
#define GDT_ACCESS_USER_CS (GDT_ACCESS_PRESENT | GDT_ACCESS_RING_3 | GDT_ACCESS_NON_SYSTEM | GDT_ACCESS_EXECUTABLE | GDT_ACCESS_READABLE)
#define GDT_ACCESS_TSS (GDT_ACCESS_PRESENT | GDT_ACCESS_TYPE_TSS)

#define GDT_FLAGS_KERNEL_CS (GDT_FLAGS_PAGE_GRANULARITY | GDT_FLAGS_LONG_MODE_CODE)
#define GDT_FLAGS_KERNEL_DS (GDT_FLAGS_PAGE_GRANULARITY | GDT_FLAGS_PROTECTED)
#define GDT_FLAGS_USER_DS (GDT_FLAGS_PAGE_GRANULARITY | GDT_FLAGS_PROTECTED)
#define GDT_FLAGS_USER_CS (GDT_FLAGS_PAGE_GRANULARITY | GDT_FLAGS_LONG_MODE_CODE)
#define GDT_FLAGS_TSS (0)

typedef union {
    uint8_t raw;
	struct {
        uint8_t a:1;
        uint8_t rw:1;
        uint8_t dc:1;
        uint8_t e:1;
        uint8_t s:1;
        uint8_t dpl:2;
        uint8_t p:1;
    };
} gdt_access_t;

typedef struct __attribute__((packed)) {
	uint16_t limit_low;
	uint16_t base_low;
	uint8_t base_mid;

    gdt_access_t access;

    uint8_t flags_limit_high;
	uint8_t base_high;
} gdt_entry_t;

typedef struct __attribute__((packed)) {
    gdt_entry_t entry;
    uint32_t base_upper;
    uint32_t:32;
} gdt_system_entry_t;

typedef struct __attribute__((packed)) {
	uint16_t limit;
	void* base;
} gdtr_t;

typedef struct __attribute__((packed)) {
    uint32_t:32;
    void* rsp0;
    void* rsp1;
    void* rsp2;
    uint64_t:64;
    void* ist1;
    void* ist2;
    void* ist3;
    void* ist4;
    void* ist5;
    void* ist6;
    void* ist7;
    uint64_t:64;
    uint16_t:16;
    uint16_t iopb;
} tss_t;

void GDT_initialise();
