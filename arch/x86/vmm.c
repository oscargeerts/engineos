#include <stddef.h>
#include <stdint.h>
#include <efi.h>

#include "vmm.h"

#include "../../kernel/debug.h"
#include "../../kernel/kernel.h"
#include "../../kernel/memory.h"
#include "../../kernel/print.h"

static void* get_vaddr_static(uint64_t paddr);
static paddr_t get_paddr_static(void* vaddr_ptr);
static uint64_t VMM_parse_EFI_memory_map(efi_mmap_t* memory_map);
static void VMM_remap_phys_mem(pt_entry_t* pml4t, vaddr_t vaddr, uint64_t phys_mem_size);
static void VMM_update_EFI_memory_map(efi_mmap_t* memory_map);

void PF_handler(pf_err_code_t err) {
    volatile vaddr_t vaddr;
    __asm__ volatile("mov %0, cr2" : "=r"(vaddr));

    static char code_buf[MAX_PRINTF_LEN];
    memset(code_buf, 0, sizeof(code_buf));

    sprintf(code_buf, "Error: Page fault at %x. (%s-mode %s %s page)",
        vaddr.raw,
        err.user ? "user" : "kernel",
        err.write ? "write to" : (err.instruction_fetch ? "instruction fetch in" : "read from"),
        err.present ? "protected" : "non-present"
    );

#if QEMU
    kp_printf("%s\n", code_buf);
#endif
    kernel_log("VMM: %s", code_buf);

    // TODO: If reasonable, map the requested page.
    // Could possibly use virtual address to determine type of memory requested
    // e.g.:
    // 0x0 to 0x200000 is null-pointer-dereference
    // VMM_PHYS_MEM_BASE + phys_mem_size to VMM_KERNEL_BASE_ADDR is MMIO
    // etc.

    die();
}

static void* get_vaddr_static(uint64_t paddr) {
    return (void*)(paddr | VMM_KERNEL_BASE_ADDR);
}

static paddr_t get_paddr_static(void* vaddr_ptr) {
    return (uint64_t)vaddr_ptr & ~VMM_KERNEL_BASE_ADDR;
}

void* get_vaddr(uint64_t paddr) {
    return (void*)paddr + VMM_PHYS_MEM_BASE;
}

pt_entry_t* get_pml4t() {
    uint64_t cr3 = 0;
    __asm__ volatile("mov %0, cr3" : "+r"(cr3));
    return get_vaddr(cr3);
}

paddr_t get_paddr(void* vaddr_ptr) {
    vaddr_t vaddr = {vaddr_ptr};
    pt_entry_t* pml4t = get_pml4t();

    pt_entry_t* pdpt = get_vaddr(pml4t[vaddr.pml4].raw & PT_ENTRY_ADDR_MASK);
    if (pdpt[vaddr.pdp].size) {
        // 1GB page
        uint64_t frame = pdpt[vaddr.pdp].raw & PDP_ADDR_MASK;
        uint64_t offset = vaddr.raw & PDP_OFFSET_MASK;
        return frame + offset;
    }

    pt_entry_t* pdt = get_vaddr(pdpt[vaddr.pdp].raw & PT_ENTRY_ADDR_MASK);
    if (pdt[vaddr.pd].size) {
        // 2MB page
        uint64_t frame = pdt[vaddr.pd].raw & PD_ADDR_MASK;
        uint64_t offset = vaddr.raw & PD_OFFSET_MASK;
        return frame + offset;
    }

    // 4KB page
    pt_entry_t* pt = get_vaddr(pdt[vaddr.pd].raw & PT_ENTRY_ADDR_MASK);
    uint64_t frame = pt[vaddr.pdp].raw & PT_ADDR_MASK;
    uint64_t offset = vaddr.raw & PT_OFFSET_MASK;
    return frame + offset;
}

static uint64_t VMM_parse_EFI_memory_map(efi_mmap_t* memory_map) {
    kernel_log("VMM: Parsing physical memory map:");

    uint64_t phys_mem_size = 0, total_free = 0, total_reserved = 0;
    for (size_t i = 0; i < memory_map->num_entries; i++) {
        EFI_MEMORY_DESCRIPTOR* curr_entry = (void*)memory_map->entries + memory_map->descriptor_size * i;

        paddr_t base = (paddr_t)curr_entry->PhysicalStart;
        paddr_t limit = base + curr_entry->NumberOfPages * PAGE_SIZE_4KB;
        switch (curr_entry->Type) {
            // Free or reclaimable memory
            case EfiLoaderCode:
            case EfiLoaderData:
            case EfiBootServicesCode:
            case EfiBootServicesData:
            case EfiConventionalMemory:
                total_free += (limit - base);
                break;

            // Reserved or inaccessible memory
            case EfiRuntimeServicesCode:
            case EfiRuntimeServicesData:
            case EfiACPIMemoryNVS:
            case EfiACPIReclaimMemory:
            case EfiReservedMemoryType:
            case EfiMemoryMappedIO:
                total_reserved += limit - base;
                break;
        }

        phys_mem_size = limit > phys_mem_size ? limit : phys_mem_size;
    }

    kernel_log("VMM: Total memory: %d bytes free (%d bytes reserved)", total_free, total_reserved);
    return phys_mem_size;
}

static void VMM_remap_phys_mem(pt_entry_t* pml4t, vaddr_t vaddr, uint64_t phys_mem_size) {
    static __attribute__((aligned(PT_SIZE))) pt_entry_t pdpt[PT_ENTRIES];

    kernel_log("VMM: Mapping physical memory starting at %x", vaddr);

    pml4t[vaddr.pml4] = (pt_entry_t){.addr = get_paddr_static(pdpt) >> 12, .present = 1, .writable = 1};

    // Physical memory region
    for (uint64_t i = 0; i < phys_mem_size >> 30; i++) {
        pdpt[i] = (pt_entry_t){.addr = i << 18, .present = 1, .writable = 1, .size = 1};
    }

    // MMIO region; disable caching
    for (uint64_t i = phys_mem_size >> 30; i < PT_ENTRIES; i++) {
        pdpt[i] = (pt_entry_t){.addr = i << 18, .present = 1, .writable = 1, .cache_disabled = 1, .size = 1};
    }
}

static void VMM_update_EFI_memory_map(efi_mmap_t* memory_map) {
    static __attribute__((aligned(0x1000))) EFI_MEMORY_DESCRIPTOR new_mmap[MAX_EFI_RUNTIME_REGIONS] = {};
    int num_new_entries = 0;

    for (size_t i = 0; i < memory_map->num_entries; i++) {
        EFI_MEMORY_DESCRIPTOR* curr_entry = (void*)memory_map->entries + i * memory_map->descriptor_size;
        EFI_MEMORY_DESCRIPTOR* new_entry = (void*)new_mmap + num_new_entries * memory_map->descriptor_size;

        if (curr_entry->Type != EfiRuntimeServicesCode &&
            curr_entry->Type != EfiRuntimeServicesData)
            continue;

        // Found runtime memory region; copy to buffer and update virtual address
        *new_entry = *curr_entry;
        new_entry->VirtualStart = new_entry->PhysicalStart | VMM_PHYS_MEM_BASE;
        num_new_entries++;
    }

    efi_system_table->RuntimeServices->SetVirtualAddressMap(
        num_new_entries * memory_map->descriptor_size,
        memory_map->descriptor_size,
        memory_map->descriptor_version,
        new_mmap
    );
}

uint64_t VMM_initialise(efi_mmap_t* memory_map) {
    static __attribute__((aligned(PT_SIZE))) pt_entry_t init_pml4t[PT_ENTRIES];
    static __attribute__((aligned(PT_SIZE))) pt_entry_t init_kernel_pdpt[PT_ENTRIES];

    kernel_log("VMM: Initialising...");

    pt_entry_t* pml4t = NULL;
    __asm__ volatile("mov %0, cr3" : "+r"(pml4t));

    // Move page tables from low virtual memory to higher half
    vaddr_t kernel_base = {.raw = VMM_KERNEL_BASE_ADDR};
    memcpy(init_pml4t, pml4t, PT_SIZE);
    memcpy(init_kernel_pdpt, (void*)(pml4t[kernel_base.pml4].raw & PT_ENTRY_ADDR_MASK), PT_SIZE);
    init_pml4t[kernel_base.pml4] = (pt_entry_t){.addr = get_paddr_static(init_kernel_pdpt) >> 12, .present = 1, .writable = 1};

    // Map physical address space at offset into virtual address space
    // This allows for the simplest (and fastest) non-identity get_vaddr()
    uint64_t phys_mem_size = VMM_parse_EFI_memory_map(memory_map);
    VMM_remap_phys_mem(init_pml4t, (vaddr_t){.raw = VMM_PHYS_MEM_BASE}, phys_mem_size);

    // Replace old page tables with new
    __asm__ volatile("mov cr3, %0" :: "r"(get_paddr_static(init_pml4t)));
    VMM_update_EFI_memory_map(memory_map);

    // Remove initial identity mapping
    init_pml4t[0] = (pt_entry_t){};

    kernel_log("VMM: Initialised.");

    return phys_mem_size;
}

int VMM_map_page(paddr_t paddr, vaddr_t vaddr, pt_entry_t flags, page_size_t size) {
    pt_entry_t* pml4t = get_pml4t();

    pt_entry_t* pdpt = get_vaddr(pml4t[vaddr.pml4].raw & PT_ENTRY_ADDR_MASK);
    // TODO: Fix this and the others dynamically.  Requires PMM.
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

void* VMM_map_framebuffer(paddr_t fb_paddr) {
    vaddr_t fb_base = {.raw = VMM_FRAMEBUFFER_BASE};

    pt_entry_t* pml4t = NULL;
    __asm__ volatile("mov %0, cr3" : "+r"(pml4t));

    // The framebuffer must be handled separately as it's write-combining.
    // We use PAT[6] == PAT[0b110] for this, so need to set lowest bit in .addr,
    // as well as the .cache_disabled bit
    pt_entry_t* pdpt = (void*)(pml4t[fb_base.pml4].raw & PT_ENTRY_ADDR_MASK);
    pdpt[fb_base.pdp] = (pt_entry_t){
        .addr = fb_paddr >> 12 | 0x1,
        .present = 1,
        .writable = 1,
        .cache_disabled = 1,
        .global = 1,
        .size = 1
    };

    return fb_base.ptr;
}

// TODO: This shoudn't be a special case.  Requires functional VMM_map_page()
int VMM_map_task_space(pt_entry_t pdpt[PT_ENTRIES], pt_entry_t pdt[PT_ENTRIES], uint8_t progbuf[PAGE_SIZE_2MB]) {
    pt_entry_t* pml4t = get_pml4t();

    pml4t[0] = (pt_entry_t){.addr = get_paddr(pdpt) >> 12, .present = 1, .writable = 1, .usermode = 1};
    pdpt[0] = (pt_entry_t){.addr = get_paddr(pdt) >> 12, .present = 1, .writable = 1, .usermode = 1};
    pdt[2] = (pt_entry_t){.addr = get_paddr(progbuf) >> 12, .present = 1, .writable = 1, .usermode = 1, .size = 1};

    return 0;
}
