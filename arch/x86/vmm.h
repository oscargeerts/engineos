#pragma once

#include <stdint.h>

#define PT_SIZE 0x1000
#define PT_ENTRIES 0x200
#define PT_ENTRY_SIZE 0x8
#define PT_NUM_PDTS 0x4

#define PML4T_ADDR 0x1000
#define BOOT_PDPT_ADDR 0x2000

#define BOOT_MMAP_ADDR 0x4000
#define MMAP_NUM_TYPES 5
#define MMAP_TYPE_FREE 1
#define MMAP_TYPE_RESERVED 2
#define MMAP_TYPE_ACPI_RECLAIMABLE 3
#define MMAP_TYPE_ACPI_NVS 4
#define MMAP_TYPE_BAD 5

#define VMM_KERNEL_BASE_ADDR 0xffffffff80000000
#define VMM_PHYS_MEM_ADDR 0xffff800000000000

#define PT_ENTRY_ADDR_MASK 0x0000ffffff000

#define PDP_ADDR_MASK 0x0000fc0000000
#define PD_ADDR_MASK 0x0000fffe00000
#define PT_ADDR_MASK 0x0000ffffff000

#define PDP_OFFSET_MASK 0x3fffffff
#define PD_OFFSET_MASK 0x1fffff
#define PT_OFFSET_MASK 0xfff

#define VMM_TASK_BASE_ADDR 0x400000

typedef enum {
    PAGE_SIZE_4KB = 0x1000,
    PAGE_SIZE_2MB = 0x200000,
    PAGE_SIZE_1GB = 0x40000000
} page_size_t;

typedef struct __attribute__((packed)) {
    uint32_t present:1;
    uint32_t write:1;
    uint32_t user:1;
    uint32_t reserved_write:1;
    uint32_t instruction_fetch:1;
    uint32_t protection_key:1;
    uint32_t shadow_stack:1;
    uint32_t rsvd1:8;
    uint32_t sgx_violation:1;
    uint32_t rsvd2:16;
} pf_err_code_t;

typedef struct __attribute__((packed)) {
    void* base;
    uint64_t len;
    uint32_t type;
} mmap_entry_t;

typedef union {
    uint64_t raw;
    struct __attribute__((packed)) {
        uint64_t present:1;
        uint64_t writable:1;
        uint64_t usermode:1;
        uint64_t write_through_caching:1;
        uint64_t cache_disabled:1;
        uint64_t accessed:1;
        uint64_t free1:1;
        uint64_t size:1;
        uint64_t global:1;
        uint64_t free2:3;
        uint64_t addr:36;
        uint64_t reserved:4;
        uint64_t free3:10;
        uint64_t no_exec:1;
    };
} pt_entry_t;

typedef union {
    void* ptr;
    uint64_t raw;
    struct __attribute__((packed)) {
        uint64_t offset:12;
        uint64_t pt:9;
        uint64_t pd:9;
        uint64_t pdp:9;
        uint64_t pml4:9;
        uint64_t reserved:16;
    };
} vaddr_t;

typedef uintptr_t paddr_t;

void pf_exception_handler(pf_err_code_t err);

void* get_vaddr_static(uint64_t paddr);
paddr_t get_paddr_static(void* vaddr_ptr);
void* get_vaddr(uint64_t paddr);
void* get_pml4t();
paddr_t get_paddr(void* vaddr_ptr);

uint64_t VMM_parse_bios_mmap();
void VMM_remap_phys_mem(pt_entry_t* pml4t, void* vaddr_ptr, uint64_t phys_mem_size);
uint64_t VMM_initialise();

int VMM_map_page(uint64_t paddr, vaddr_t vaddr, pt_entry_t flags, page_size_t size);

int VMM_map_task_space(pt_entry_t pdpt[PT_ENTRIES], pt_entry_t pdt[PT_ENTRIES], uint8_t progbuf[PAGE_SIZE_2MB]);
