#include <stddef.h>
#include <stdint.h>

#include "memory.h"
#include "debug.h"

void* memset(void* s, uint8_t c, size_t n){
    if (n >= PAGE_SIZE_4KB) {
        __asm__ volatile(
            "mov rax, rsi\n\t"
            "mov rcx, rdx\n\t"
            "rep stosb\n\t"
        );
    } else {
        for (size_t i = 0; i < n; i++) {
            ((uint8_t*)s)[i] = c;
        }
    }

    return s;
}

void* memcpy(void* restrict dst, const void* restrict src, size_t n) {
    if (src == dst) return dst;
    if (n == 0) return dst;

    if (n >= PAGE_SIZE_4KB) {
        __asm__ volatile(
            "mov rcx, rdx\n\t"
            "rep movsb"
        );
    } else {
        for (size_t i = 0; i < n; i++) {
            ((uint8_t*)dst)[i] = ((uint8_t*)src)[i];
        }
    }

    return dst;
}

void* memmove(void* dst, const void* src, size_t n) {
    if ((uint64_t)src == (uint64_t)dst) return dst;
    if (n == 0) return dst;

    if ((uint64_t)src > (uint64_t)dst) {
        for (size_t i = 0; i < n; i++) {
            ((uint8_t*)dst)[i] = ((uint8_t*)src)[i];
        }
    } else {
        for (size_t i = n; i > 0; i--) {
            ((uint8_t*)dst)[i-1] = ((uint8_t*)src)[i-1];
        }
    }

    return dst;
}

int memcmp(const void* s1, const void* s2, size_t n) {
    if (n == 0) return 0;

    for (size_t i = 0; i < n; i++) {
        int tmp = ((uint8_t*)s1)[i] - ((uint8_t*)s2)[i];
        if (tmp != 0) return tmp;
    }

    return 0;
}

int strlen(const char* str) {
    uint64_t i;
    for (i = 0; str[i] != '\0'; i++);
    return i;
}

char* strcpy(char* restrict dst, const char* restrict src) {
    return memcpy(dst, src, strlen(src) + 1);
}

char* strmove(char* restrict dst, const char* restrict src) {
    return memmove(dst, src, strlen(src) + 1);
}

int strcmp(const char* s1, const char* s2) {
    int n1 = strlen(s1), n2 = strlen(s2);
    return memcmp(s1, s2, 1 + (n1 < n2 ? n1 : n2));
}

int strncmp(const char* s1, const char* s2, size_t n) {
    size_t n1 = strlen(s1), n2 = strlen(s2);
    if (n < n1 && n < n2) return memcmp(s1, s2, n);
    return memcmp(s1, s2, 1 + (n1 < n2 ? n1 : n2));
}

char* strcat(char* restrict s1, char* restrict s2) {
    return strcpy(s1 + strlen(s1), s2) - strlen(s1);
}

void* get_vaddr_static(uint64_t paddr) {
    return (void*)(paddr | VMM_KERNEL_BASE_ADDR);
}

void* get_paddr_static(void* vaddr_ptr) {
    return (void*)((uint64_t)vaddr_ptr & ~VMM_KERNEL_BASE_ADDR);
}

void* get_vaddr(uint64_t paddr) {
    return (void*)paddr + VMM_PHYS_MEM_ADDR;
}

void* get_paddr(void* vaddr_ptr) {
    vaddr_t vaddr = (vaddr_t)vaddr_ptr;

    uint64_t cr3 = 0;
    __asm__ volatile("mov %0, cr3" : "+r"(cr3));
    pt_entry_t* pml4t = get_vaddr(cr3);

    pt_entry_t* pdpt = get_vaddr(pml4t[vaddr.pml4].raw & PT_ENTRY_ADDR_MASK);
    if (pdpt[vaddr.pdp].size) {
        uint64_t frame = pdpt[vaddr.pdp].raw & PDP_ADDR_MASK;
        uint64_t offset = vaddr.raw & PDP_OFFSET_MASK;
        return (void*)(frame + offset); // 1GB page
    }

    pt_entry_t* pdt = get_vaddr(pdpt[vaddr.pdp].raw & PT_ENTRY_ADDR_MASK);
    if (pdt[vaddr.pd].size) {
        uint64_t frame = pdt[vaddr.pd].raw & PD_ADDR_MASK;
        uint64_t offset = vaddr.raw & PD_OFFSET_MASK;
        return (void*)(frame + offset); // 2MB page
    }

    pt_entry_t* pt = get_vaddr(pdt[vaddr.pd].raw & PT_ENTRY_ADDR_MASK);
    uint64_t frame = pt[vaddr.pdp].raw & PT_ADDR_MASK;
    uint64_t offset = vaddr.raw & PT_OFFSET_MASK;
    return (void*)(frame + offset); // 4KB page
}

uint64_t VMM_parse_bios_mmap() {
    static const char* types[MMAP_NUM_TYPES+1] = {"", "Free", "Reserved", "ACPI reclaimable", "ACPI NVS", "Bad"};

    kernel_log("VMM: Parsing physical memory map:");

    uint64_t phys_mem_size = 0;

    mmap_entry_t* mmap = (void*)BOOT_MMAP_ADDR;
    uint64_t total_free = 0, total_reserved = 0;
    for (int i = 0; mmap[i].type; i++) {
        void* base = mmap[i].base;
        void* limit = base + mmap[i].len;
        if (limit == NULL) break;
        uint32_t type = mmap[i].type;

        switch (type) {
            case MMAP_TYPE_FREE:
                total_free += mmap[i].len;
                break;
            case MMAP_TYPE_RESERVED:
                total_reserved += limit - base;
                break;
        }

        phys_mem_size = (uint64_t)limit;
        kernel_log("%x-%x (%s)", base, limit - 1, types[type]);
    }

    kernel_log("VMM: Total memory: %d bytes free (%d bytes reserved)", total_free, total_reserved);
    return phys_mem_size;
}

void VMM_remap_phys_mem(pt_entry_t* pml4t, void* vaddr_ptr, uint64_t phys_mem_size) {
    static uint64_t pdpt[PT_ENTRIES];

    vaddr_t vaddr = (vaddr_t)vaddr_ptr;
    kernel_log("VMM: Mapping physical memory starting at %x", vaddr);

    pml4t[vaddr.pml4].raw = (uint64_t)get_paddr_static(pdpt) | 0x3;

    for (uint64_t i = 0; i < phys_mem_size >> 30; i++) {
        pdpt[i] = i << 30 | 0x83;
    }
}

int VMM_initialise() {
    kernel_log("VMM: Initialising...");

    uint64_t phys_mem_size = VMM_parse_bios_mmap();

    pt_entry_t* pml4t = NULL;
    __asm__ volatile("mov %0, cr3" : "+r"(pml4t));
    VMM_remap_phys_mem(pml4t, (void*)VMM_PHYS_MEM_ADDR, phys_mem_size);

    // Remove initial identity mapping
    pml4t[0].raw = 0;

    __asm__ volatile("mov cr3, %0" :: "r"(pml4t));

    kernel_log("VMM: Initialised.");

    return 0;
}

int VMM_map_page(uint64_t paddr, vaddr_t vaddr, pt_entry_t flags, page_size_t size) {
    uint64_t cr3 = 0;
    __asm__ volatile("mov %0, cr3" : "+r"(cr3));
    pt_entry_t* pml4t = get_vaddr(cr3);

    pt_entry_t* pdpt = get_vaddr(pml4t[vaddr.pml4].raw & PT_ENTRY_ADDR_MASK);
    errorif(pdpt == NULL, "VMM: Cannot map paddr %x to vaddr %x: Page Directory Pointer Table not found.", paddr, vaddr.raw);

    if (size == PAGE_SIZE_1GB) {
        flags.size = 1;
        pdpt[vaddr.pdp].raw = paddr | flags.raw;
        return 0;
    }

    pt_entry_t* pdt = get_vaddr(pdpt[vaddr.pdp].raw & PT_ENTRY_ADDR_MASK);
    errorif(pdt == NULL, "VMM: Cannot map paddr %x to vaddr %x: Page Directory Table not found.", paddr, vaddr.raw);

    if (size == PAGE_SIZE_2MB) {
        flags.size = 1;
        pdt[vaddr.pd].raw = paddr | flags.raw;
        return 0;
    }

    pt_entry_t* pt = get_vaddr(pdt[vaddr.pd].raw & PT_ENTRY_ADDR_MASK);
    errorif(pt == NULL, "VMM: Cannot map paddr %x to vaddr %x: Page Table not found.", paddr, vaddr.raw);

    flags.size = 0;
    pdt[vaddr.pd].raw = paddr | flags.raw;
    return 0;
}
