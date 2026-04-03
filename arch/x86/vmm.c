#include <stddef.h>
#include <stdint.h>

#include "vmm.h"

#include "../../kernel/debug.h"

void* get_vaddr_static(uint64_t paddr) {
    return (void*)(paddr | VMM_KERNEL_BASE_ADDR);
}

void* get_paddr_static(void* vaddr_ptr) {
    return (void*)((uint64_t)vaddr_ptr & ~VMM_KERNEL_BASE_ADDR);
}

void* get_vaddr(uint64_t paddr) {
    return (void*)paddr + VMM_PHYS_MEM_ADDR;
}

void* get_pml4t() {
    uint64_t cr3 = 0;
    __asm__ volatile("mov %0, cr3" : "+r"(cr3));
    return get_vaddr(cr3);
}

void* get_paddr(void* vaddr_ptr) {
    vaddr_t vaddr = (vaddr_t)vaddr_ptr;
    pt_entry_t* pml4t = get_pml4t();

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
    static __attribute__((aligned(PT_SIZE))) uint64_t pdpt[PT_ENTRIES];

    vaddr_t vaddr = (vaddr_t)vaddr_ptr;
    kernel_log("VMM: Mapping physical memory starting at %x", vaddr);

    pml4t[vaddr.pml4].raw = (uint64_t)get_paddr_static(pdpt) | 0x3;

    for (uint64_t i = 0; i < phys_mem_size >> 30; i++) {
        pdpt[i] = i << 30 | 0x183;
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
    pt_entry_t* pml4t = get_pml4t();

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

int VMM_map_task_space(pt_entry_t pdpt[PT_ENTRIES], pt_entry_t pdt[PT_ENTRIES], uint8_t progbuf[PAGE_SIZE_2MB]) {
    pt_entry_t* pml4t = get_pml4t();

    void* pdpt_paddr = get_paddr(pdpt);
    void* pdt_paddr = get_paddr(pdt);
    void* progbuf_paddr = get_paddr(progbuf);

    pml4t[0].raw = (uint64_t)pdpt_paddr | 0x7;
    pdpt[0].raw = (uint64_t)pdt_paddr | 0x7;
    pdt[2].raw = (uint64_t)progbuf_paddr | 0x87;

    return 0;
}
