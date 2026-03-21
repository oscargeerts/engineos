#pragma once

#include <stddef.h>
#include <stdint.h>

#define PT_SIZE 0x1000
#define PT_ENTRIES 0x200
#define PT_ENTRY_SIZE 0x8
#define PT_NUM_PDTS 0x4
#define PAGE_SIZE 0x200000

#define PML4T_ADDR 0x1000
#define BOOT_PDPT_ADDR 0x2000
#define BOOT_PDT_ADDR 0x3000

#define BOOT_MMAP_ADDR 0x6000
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
        uint64_t privileged:1;
        uint64_t write_through_caching:1;
        uint64_t cache_disabled:1;
        uint64_t accessed:1;
        uint64_t free1:1;
        uint64_t size:1;
        uint64_t free2:4;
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

typedef enum {
    PAGE_SIZE_4KB = 0x1000,
    PAGE_SIZE_2MB = 0x200000,
    PAGE_SIZE_1GB = 0x40000000
} page_size_t;


void* memset(void* s, uint8_t c, size_t n);
void* memcpy(void* restrict dst, const void* restrict src, size_t n);
void* memmove(void* dst, const void* src, size_t n);
int memcmp(const void* s1, const void* s2, size_t n);

int strlen(const char* str);
char* strcpy(char* restrict dst, const char* restrict src);
char* strmove(char* restrict dst, const char* restrict src);
int strcmp(const char* s1, const char* s2);
int strncmp(const char* s1, const char* s2, size_t n);
char* strcat(char* restrict s1, char* restrict s2);

void* get_vaddr_static(uint64_t paddr);
void* get_paddr_static(void* vaddr_ptr);
void* get_vaddr(uint64_t paddr);
void* get_paddr(void* vaddr_ptr);

uint64_t VMM_parse_bios_mmap();
void VMM_remap_phys_mem(pt_entry_t* pml4t, void* vaddr_ptr, uint64_t phys_mem_size);
int VMM_initialise();

int VMM_map_page(uint64_t paddr, vaddr_t vaddr, pt_entry_t flags, page_size_t size);
