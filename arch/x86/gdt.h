#pragma once

#include <stdint.h>

#include "../../kernel/macros.h"

#define GDT_NUM_ENTRIES 7

#define GDT_ALIGNMENT 0x10
#define TSS_ALIGNMENT 0x10

#define GDT_KERNEL_CS_SEGMENT 0x8l
#define GDT_KERNEL_DS_SEGMENT 0x10l
#define GDT_USER_DS_SEGMENT 0x18l
#define GDT_USER_CS_SEGMENT 0x20l
#define GDT_TSS_SEGMENT 0x28l

#define GDT_ACCESS_TYPE_LDT 0x2
#define GDT_ACCESS_TYPE_TSS 0x9
#define GDT_ACCESS_TYPE_TSS_BUSY 0xb

#define GDT_ACCESS_KERNEL_CS (gdt_access_t){.rw = 1, .e = 1, .s = 1, .p = 1}
#define GDT_ACCESS_KERNEL_DS (gdt_access_t){.rw = 1, .s = 1, .p = 1}
#define GDT_ACCESS_USER_DS (gdt_access_t){.rw = 1, .s = 1, .dpl = 3, .p = 1}
#define GDT_ACCESS_USER_CS (gdt_access_t){.rw = 1, .e = 1, .s = 1, .dpl = 3, .p = 1}
#define GDT_ACCESS_TSS (gdt_access_t){.type = GDT_ACCESS_TYPE_TSS, .system_p = 1}

#define GDT_FLAGS_KERNEL_CS (gdt_flags_t){.l = 1, .g = 1}
#define GDT_FLAGS_KERNEL_DS (gdt_flags_t){.db = 1, .g = 1}
#define GDT_FLAGS_USER_DS (gdt_flags_t){.db = 1, .g = 1}
#define GDT_FLAGS_USER_CS (gdt_flags_t){.l = 1, .g = 1}
#define GDT_FLAGS_TSS (gdt_flags_t){}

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
    struct {
        uint8_t type:4;
        uint8_t:3;
        uint8_t system_p:1;
    };
} gdt_access_t;

typedef union {
    uint8_t raw;
    struct {
        uint8_t:1;
        uint8_t l:1;
        uint8_t db:1;
        uint8_t g:1;
        uint8_t:4;
    };
} gdt_flags_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t low:16;
        uint64_t mid:8;
        uint64_t high:8;
        uint64_t upper:32;
    };
} gdt_base_t;

typedef struct __attribute__((packed)) {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t base_mid;

    gdt_access_t access;

    uint8_t limit_high:4;
    uint8_t flags:4;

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
    pad_bytes(4);

    void* rsp0;
    void* rsp1;
    void* rsp2;

    pad_bytes(8);

    void* ist1;
    void* ist2;
    void* ist3;
    void* ist4;
    void* ist5;
    void* ist6;
    void* ist7;

    pad_bytes(10);

    uint16_t iopb;
} tss_t;

void GDT_initialise();
