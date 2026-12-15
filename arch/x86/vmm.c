#include <stddef.h>
#include <stdint.h>
#include <efi.h>

#include "vmm.h"
#include "idt.h"
#include "syscall.h"
#include "time.h"

#include "../../kernel/config.h"
#include "../../kernel/kernel.h"
#include "../../kernel/macros.h"
#include "../../kernel/memory.h"
#include "../../kernel/panic.h"

#include "../../shell/shell.h"
#include "x86_64/efibind.h"

#define VMM_trace_log(fmt, ...) do { \
    if (VMM_TRACE) kernel_log(fmt __VA_OPT__(,) __VA_ARGS__); \
} while (0)

static void VMM_remap_phys_mem(pt_entry_t* pml4t, vaddr_t base);

static pt_entry_t* VMM_alloc_page_table(pt_entry_t* location, pt_entry_t flags);
static void VMM_free_page_table(pt_entry_t* table_ptr);

static volatile bool page_table_lock = 0;

void __attribute__((interrupt, target("general-regs-only"))) PF_handler(isr_stack_frame_t* stack_frame, uint64_t err_raw) {
    (void)stack_frame;

    pf_err_code_t err = {err_raw};
    vaddr_t vaddr = {get_reg(cr2)};

    if (err.user) {
        sh_printf("Killed.  Memory access violation at %x.\n", vaddr);
        kernel_log("VMM: Process %d killed due to memory access violation at %x.", curr_proc->pid, vaddr);
        sys_exit(-1);
    }

    if (vaddr.raw < VMM_PHYS_MEM_BASE) {
        const char* violation = err.instruction_fetch ? "SMEP" : "SMAP";
        sh_printf("Killed.  %s violation at %x.\n", violation, vaddr);
        kernel_log("VMM: Process %d killed due to %s violation at %x.", curr_proc->pid, violation, vaddr);
        sys_exit(-1);
    }

    // TODO: If reasonable, map the requested page.
    // Could possibly use virtual address to determine type of memory requested
    // e.g.:
    // 0x0 to 0x200000 is null-pointer-dereference
    // VMM_PHYS_MEM_BASE + phys_mem_size to VMM_KERNEL_BASE_ADDR is MMIO
    // etc.

    panic("Unhandled Page Fault at %x due to %s-mode %s %s page",
        vaddr,
        err.user ? "user" : "kernel",
        err.write ? "write to" : (err.instruction_fetch ? "instruction fetch at" : "read from"),
        err.present ? "protected" : "non-present"
    );
}

paddr_t get_paddr(vaddr_t vaddr) {
    // Avoid the general case page table walk if possible
    if (vaddr.raw >= VMM_KERNEL_BASE_ADDR) return get_paddr_kernel(vaddr);
    if (vaddr.raw >= VMM_FRAMEBUFFER_BASE) {
        boot_info->gop_mode = get_vaddr((paddr_t)boot_info->gop_mode);
        return vaddr.raw - VMM_FRAMEBUFFER_BASE + boot_info->gop_mode->FrameBufferBase;
    }
    if (vaddr.raw >= VMM_MMIO_BASE) return get_paddr_mmio(vaddr);
    if (vaddr.raw >= VMM_PHYS_MEM_BASE) return get_paddr_direct(vaddr);
    if (vaddr.raw >= USER_PHYS_MAP_BASE) return get_paddr_user(vaddr);

    uint64_t frame, offset;
    pt_entry_t* pml4t = get_vaddr(get_reg(cr3));

    thread_locked (page_table_lock, __ATOMIC_RELAXED) {
        pt_entry_t* pdpt = get_vaddr(pml4t[vaddr.pml4].raw & PT_ENTRY_ADDR_MASK);
        if (pdpt == VADDR_NULL) return PADDR_INVALID;
        if (pdpt[vaddr.pdp].ps) {
            // 1GB page
            frame = pdpt[vaddr.pdp].raw & PDP_ADDR_MASK;
            offset = vaddr.raw & PDP_OFFSET_MASK;
            return frame + offset;
        }

        pt_entry_t* pdt = get_vaddr(pdpt[vaddr.pdp].raw & PT_ENTRY_ADDR_MASK);
        if (pdt == VADDR_NULL) return PADDR_INVALID;
        if (pdt[vaddr.pd].ps) {
            // 2MB page
            frame = pdt[vaddr.pd].raw & PD_ADDR_MASK;
            offset = vaddr.raw & PD_OFFSET_MASK;
            return frame + offset;
        }

        // 4KB page
        pt_entry_t* pt = get_vaddr(pdt[vaddr.pd].raw & PT_ENTRY_ADDR_MASK);
        if (pt == VADDR_NULL) return PADDR_INVALID;
        frame = pt[vaddr.pt].raw & PT_ADDR_MASK;
        offset = vaddr.raw & PT_OFFSET_MASK;
        return frame + offset;
    }
}

static void VMM_remap_phys_mem(pt_entry_t* pml4t, vaddr_t base) {
    static __attribute__((aligned(PT_SIZE))) pt_entry_t pdpt[PT_ENTRIES];

    kernel_log("VMM: Mapping physical memory starting at %x", base);

    // Direct-map physical memory via 1GB pages
    pml4t[base.pml4] = (pt_entry_t){.addr = get_paddr_kernel((void*)pdpt) >> 12, .p = 1, .rw = 1, .xd = 1};
    for (size_t i = 0; i <= PMM_state.total_frames >> 18; i++) {
        pdpt[i] = (pt_entry_t){.addr = i << 18, .p = 1, .rw = 1, .ps = 1, .xd = 1};
    }
}

int VMM_initialise() {
    static __attribute__((aligned(PT_SIZE))) pt_entry_t kernel_pml4t[PT_ENTRIES];
    static __attribute__((aligned(PT_SIZE))) pt_entry_t init_kernel_pdpt[PT_ENTRIES];

    kernel_log("VMM: Initialising...");

    pt_entry_t* pml4t = (void*)get_reg(cr3);

    // Move page tables from low virtual memory to higher half
    vaddr_t kernel_base = {.raw = VMM_KERNEL_BASE_ADDR};
    pt_entry_t* pdpt = (void*)(pml4t[kernel_base.pml4].raw & PT_ENTRY_ADDR_MASK);
    init_kernel_pdpt[PT_ENTRIES - 4] = pdpt[PT_ENTRIES - 4];
    init_kernel_pdpt[PT_ENTRIES - 2] = pdpt[PT_ENTRIES - 2];
    init_kernel_pdpt[PT_ENTRIES - 1] = pdpt[PT_ENTRIES - 1];
    kernel_pml4t[kernel_base.pml4] = (pt_entry_t){.addr = get_paddr_kernel(init_kernel_pdpt) >> 12, .p = 1, .rw = 1};

    set_reg(cr3, get_paddr_kernel(kernel_pml4t));

    // Map physical address space at offset into virtual address space
    // This allows for the simplest (and fastest) non-identity get_vaddr()
    VMM_remap_phys_mem(kernel_pml4t, VMM_PHYS_MEM_BASE);

    kernel_log("VMM: Initialised.");
    return 0;
}

pt_entry_t* VMM_alloc_pml4t() {
    pt_entry_t* new_pml4t = get_vaddr(PMM_alloc_frames(1));

    // Ensure all kernel pages remain mapped
    pt_entry_t* curr_pml4t = get_vaddr(get_reg(cr3));
    memset(new_pml4t, 0, PT_SIZE / 2);
    memcpy(new_pml4t + PT_ENTRIES / 2, curr_pml4t + PT_ENTRIES / 2, PT_SIZE / 2);

    return new_pml4t;
}

static pt_entry_t* VMM_alloc_page_table(pt_entry_t* location, pt_entry_t flags) {
    paddr_t new_table = PMM_alloc_frames(num_frames(PT_SIZE));
    memset(get_vaddr(new_table), 0, PT_SIZE);

    *location = (pt_entry_t){.raw = (new_table | flags.raw)};

    return get_vaddr(new_table);
}

static void VMM_free_page_table(pt_entry_t* table_ptr) {
    pt_entry_t* table = get_vaddr(table_ptr->raw & PT_ENTRY_ADDR_MASK);

    for (int i = 0; i < PT_ENTRIES; i++) {
        if (table[i].raw) return;
    }

    paddr_t table_paddr = get_paddr_direct(table);
    PMM_free_frames(table_paddr, 1);
    *table_ptr = (pt_entry_t){};
}

void VMM_map_page(paddr_t paddr, vaddr_t vaddr, pt_entry_t flags, page_size_t size) {
    thread_locked (page_table_lock, __ATOMIC_RELAXED) {
        pt_entry_t* pml4t = get_vaddr(get_reg(cr3));

        pml4t[vaddr.pml4].raw |= flags.raw;
        pt_entry_t* pdpt = get_vaddr(pml4t[vaddr.pml4].raw & PT_ENTRY_ADDR_MASK);
        if (pdpt == VADDR_NULL) pdpt = VMM_alloc_page_table(pml4t + vaddr.pml4, flags);

        if (size == PAGE_SIZE_1GB) {
            flags.ps = 1;
            pdpt[vaddr.pdp].raw = paddr | flags.raw;
            return;
        }

        pdpt[vaddr.pdp].raw |= flags.raw;
        pt_entry_t* pdt = get_vaddr(pdpt[vaddr.pdp].raw & PT_ENTRY_ADDR_MASK);
        if (pdt == VADDR_NULL) pdt = VMM_alloc_page_table(pdpt + vaddr.pdp, flags);

        if (size == PAGE_SIZE_2MB) {
            flags.ps = 1;
            pdt[vaddr.pd].raw = paddr | flags.raw;
            return;
        }

        pdt[vaddr.pd].raw |= flags.raw;
        pt_entry_t* pt = get_vaddr(pdt[vaddr.pd].raw & PT_ENTRY_ADDR_MASK);
        if (pt == VADDR_NULL) pt = VMM_alloc_page_table(pdt + vaddr.pd, flags);

        flags.ps = 0;
        pt[vaddr.pt].raw = paddr | flags.raw;
    }
}

void VMM_unmap_page(vaddr_t vaddr, page_size_t size) {
    thread_locked(page_table_lock, __ATOMIC_RELAXED) {
        pt_entry_t* pml4t = get_vaddr(get_reg(cr3));

        pt_entry_t* pdpt = get_vaddr(pml4t[vaddr.pml4].raw & PT_ENTRY_ADDR_MASK);
        if (size == PAGE_SIZE_1GB) {
            pdpt[vaddr.pdp] = (pt_entry_t){};
            return;
        }

        pt_entry_t* pdt = get_vaddr(pdpt[vaddr.pdp].raw & PT_ENTRY_ADDR_MASK);
        if (size == PAGE_SIZE_2MB) {
            pdt[vaddr.pd] = (pt_entry_t){};
            return;
        }

        pt_entry_t* pt = get_vaddr(pdt[vaddr.pd].raw & PT_ENTRY_ADDR_MASK);
        pt[vaddr.pt] = (pt_entry_t){};
    }
}

void VMM_map_region(paddr_t base, size_t size, vaddr_t offset, pt_entry_t flags) {
    vaddr_t vbase = (vaddr_t)(base + offset.raw);
    vaddr_t vlimit = (vaddr_t)(base + size + offset.raw);

    VMM_trace_log("VMM: Mapping [%x-%x] to %x.", vbase.raw, vlimit.raw, base);

    // Ensure 'vlimit' covers all required pages.
    if (vlimit.offset) vlimit.pt++;

    thread_locked (page_table_lock, __ATOMIC_RELAXED) {
        vaddr_t curr = vbase;
        pt_entry_t* pml4t = get_vaddr(get_reg(cr3));
        do {
            pt_entry_t* pdpt = get_vaddr(pml4t[curr.pml4].raw & PT_ENTRY_ADDR_MASK);
            if (pdpt == VADDR_NULL) pdpt = VMM_alloc_page_table(pml4t + curr.pml4, flags);
            pml4t[curr.pml4].raw |= flags.raw;
            do {
                if (!curr.pd && !curr.pt && curr.addr + PAGE_SIZE_1GB <= vlimit.addr) {
                    pdpt[curr.pdp].raw = (curr.raw - offset.raw) | flags.raw;
                    pdpt[curr.pdp].ps = 1; // 1GB page
                    continue;
                }
                pt_entry_t* pdt = get_vaddr(pdpt[curr.pdp].raw & PT_ENTRY_ADDR_MASK);
                if (pdt == VADDR_NULL || pdpt[curr.pdp].ps) pdt = VMM_alloc_page_table(pdpt + curr.pdp, flags);
                pdpt[curr.pdp].raw |= flags.raw;
                do {
                    if (!curr.pt && curr.addr + PAGE_SIZE_2MB <= vlimit.addr) {
                        pdt[curr.pd].raw = (curr.raw - offset.raw) | flags.raw;
                        pdt[curr.pd].ps = 1; // 2MB page
                        continue;
                    }
                    pt_entry_t* pt = get_vaddr(pdt[curr.pd].raw & PT_ENTRY_ADDR_MASK);
                    if (pt == VADDR_NULL || pdt[curr.pd].ps) pt = VMM_alloc_page_table(pdt + curr.pd, flags);
                    pdt[curr.pd].raw |= flags.raw;
                    do { // 4KB page
                        pt[curr.pt].raw = (curr.raw - offset.raw) | flags.raw;
                    } while (++curr.pt && curr.addr < vlimit.addr);
                } while (++curr.pd && curr.addr < vlimit.addr);
            } while (++curr.pdp && curr.addr < vlimit.addr);
        } while (++curr.pml4 && curr.addr < vlimit.addr);
    }
}

void VMM_unmap_region(vaddr_t vbase, size_t size) {
    vaddr_t vlimit = (vaddr_t)(vbase.raw + size);

    VMM_trace_log("VMM: Unmapping [%x-%x]", vbase.raw, vlimit.raw);

    // Ensure 'limit' covers all required pages.
    if (vlimit.offset) vlimit.pt++;

    thread_locked (page_table_lock, __ATOMIC_RELAXED) {
        vaddr_t curr = vbase;
        pt_entry_t* pml4t = get_vaddr(get_reg(cr3));
        do {
            if (!pml4t[curr.pml4].p) continue;
            pt_entry_t* pdpt = get_vaddr(pml4t[curr.pml4].raw & PT_ENTRY_ADDR_MASK);
            do {
                if (pdpt[curr.pdp].ps) pdpt[curr.pdp] = (pt_entry_t){};
                if (!pdpt[curr.pdp].p) continue;
                pt_entry_t* pdt = get_vaddr(pdpt[curr.pdp].raw & PT_ENTRY_ADDR_MASK);
                do {
                    if (pdt[curr.pd].ps) pdt[curr.pd] = (pt_entry_t){};
                    if (!pdt[curr.pd].p) continue;
                    pt_entry_t* pt = get_vaddr(pdt[curr.pd].raw & PT_ENTRY_ADDR_MASK);
                    do {
                        pt[curr.pt] = (pt_entry_t){};
                    } while (++curr.pt && curr.addr < vlimit.addr);
                    VMM_free_page_table(pdt + curr.pd);
                } while (++curr.pd && curr.addr < vlimit.addr);
                VMM_free_page_table(pdpt + curr.pdp);
            } while (++curr.pdp && curr.addr < vlimit.addr);
            VMM_free_page_table(pml4t + curr.pml4);
        } while (++curr.pml4 && curr.addr < vlimit.addr);
    }
}

__attribute__((alloc_size(1, 2), alloc_align(2)))
void* VMM_alloc_pages(size_t n, page_size_t size) {
    if (curr_proc->pid) return VMM_alloc_pages_usermode(n * size / FRAME_SIZE);
    return VMM_alloc_pages_kernelmode(n, size);
}

void VMM_free_pages(vaddr_t base, size_t n) {
    if (curr_proc->pid) return VMM_free_pages_usermode(base, n * PAGE_SIZE_4KB / FRAME_SIZE);
    return VMM_free_pages_kernelmode(base, n);
}

__attribute__((alloc_size(1, 2), alloc_align(2)))
void* VMM_alloc_pages_kernelmode(size_t n, page_size_t size) {
    return get_vaddr(PMM_alloc_frames_aligned(num_frames(n*size), size));
}

void* VMM_alloc_pages_usermode(size_t n) {
    paddr_t base = PMM_alloc_frames(n);
    VMM_map_region(base, n * FRAME_SIZE, USER_PHYS_MAP_BASE, (pt_entry_t){.p = 1, .rw = 1, .us = 1});

    proc_frame_allocation_t* alloc_table = curr_proc->proc_allocations;
    for (size_t i = 0; i < curr_proc->proc_allocations_size / sizeof(proc_frame_allocation_t); i++) {
        if (alloc_table[i].n) continue;

        alloc_table[i] = (proc_frame_allocation_t){.base = base, .n = n};
        curr_proc->proc_num_allocated_frames += n;
        break;
    }

    return get_vaddr_user(base);
}

void VMM_free_pages_kernelmode(vaddr_t base, size_t n) {
    PMM_free_frames(get_paddr_direct(base), num_frames(n*PAGE_SIZE_4KB));
}

void VMM_free_pages_usermode(vaddr_t base, size_t n) {
    paddr_t base_paddr = get_paddr_user(base);

    proc_frame_allocation_t* alloc_table = curr_proc->proc_allocations;
    for (size_t i = 0; i < curr_proc->proc_allocations_size / sizeof(proc_frame_allocation_t); i++) {
        if (alloc_table[i].base != base_paddr) continue;

        alloc_table[i] = (proc_frame_allocation_t){};
        curr_proc->proc_num_allocated_frames -= n;
        break;
    }

    PMM_free_frames(base_paddr, n);
    VMM_unmap_region(base, n * FRAME_SIZE);
}

__attribute__((alloc_size(1, 2), alloc_align(2)))
void* VMM_alloc_pages_mmio(size_t n, page_size_t size) {
    paddr_t paddr = PMM_alloc_frames_aligned(num_frames(n*size), size);
    VMM_map_region(paddr, n*size, VMM_MMIO_BASE, (pt_entry_t){.p = 1, .rw = 1, .pat0 = 1, .pat1 = 1});
    return get_vaddr_mmio(paddr);
}

void VMM_free_pages_mmio(vaddr_t base, size_t n) {
    paddr_t paddr = get_paddr_mmio(base);
    VMM_unmap_region(base, n*PAGE_SIZE_4KB);
    PMM_free_frames(paddr, n);
}
