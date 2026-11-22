#pragma once

#include <stdint.h>
#include <efi.h>

#include "idt.h"
#include "pmm.h"

#define PT_SIZE 0x1000
#define PT_ENTRIES 0x200
#define PT_ENTRY_SIZE 0x8

#define USER_PHYS_MAP_BASE 0x400000000000ul
#define VMM_PHYS_MEM_BASE 0xffff800000000000ul
#define VMM_MMIO_BASE 0xffffc00000000000ul
#define VMM_FRAMEBUFFER_BASE 0xffffffff00000000ul
#define VMM_KERNEL_BASE_ADDR 0xffffffff80000000ul

#define VADDR_NULL ((void*)VMM_PHYS_MEM_BASE)

#define PT_ENTRY_ADDR_MASK 0x0000ffffff000

#define PDP_ADDR_MASK 0x0000fc0000000
#define PD_ADDR_MASK 0x0000fffe00000
#define PT_ADDR_MASK 0x0000ffffff000

#define PDP_OFFSET_MASK 0x3fffffff
#define PD_OFFSET_MASK 0x1fffff
#define PT_OFFSET_MASK 0xfff

#define PAT_UC 0x0
#define PAT_WC 0x1
#define PAT_WT 0x4
#define PAT_WP 0x5
#define PAT_WB 0x6
#define PAT_UCM 0x7

typedef enum {
    PAGE_SIZE_4KB = 0x1000ul,
    PAGE_SIZE_2MB = 0x200000ul,
    PAGE_SIZE_1GB = 0x40000000ul,
} page_size_t;

typedef union __attribute__((transparent_union)) {
    uint64_t raw;
    struct {
        uint64_t present:1;
        uint64_t write:1;
        uint64_t user:1;
        uint64_t reserved_write:1;
        uint64_t instruction_fetch:1;
        uint64_t protection_key:1;
        uint64_t shadow_stack:1;
        uint64_t:8;
        uint64_t sgx_violation:1;
        uint64_t:0;
    };
} pf_err_code_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t p:1;
        uint64_t rw:1;
        uint64_t us:1;
        uint64_t pat0:1;
        uint64_t pat1:1;
        uint64_t a:1;
        uint64_t d:1;
        uint64_t ps:1;
        uint64_t g:1;
        uint64_t free:3;
        uint64_t addr:36;
        uint64_t:4;
        uint64_t free2:10;
        uint64_t xd:1;
    };
    struct {
        uint64_t:12;
        uint64_t pat2:1;
        uint64_t:51;
    };
} pt_entry_t;

typedef union __attribute__((transparent_union)) {
    uint64_t raw;
    void* ptr;
    struct {
        uint64_t offset:12;
        uint64_t pt:9;
        uint64_t pd:9;
        uint64_t pdp:9;
        uint64_t pml4:9;
        uint64_t:16;
    };
    struct {
        uint64_t addr:48;
        uint64_t:16;
    };
} vaddr_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t pat0:8;
        uint64_t pat1:8;
        uint64_t pat2:8;
        uint64_t pat3:8;
        uint64_t pat4:8;
        uint64_t pat5:8;
        uint64_t pat6:8;
        uint64_t pat7:8;
    };
} pat_msr_t;

static inline void* get_vaddr_kernel(paddr_t paddr) {
    return (void*)(paddr | VMM_KERNEL_BASE_ADDR);
}

static inline paddr_t get_paddr_kernel(vaddr_t vaddr) {
    return vaddr.raw & ~VMM_KERNEL_BASE_ADDR;
}

static inline void* get_vaddr_mmio(paddr_t paddr) {
    return (void*)(paddr | VMM_MMIO_BASE);
}

static inline paddr_t get_paddr_mmio(vaddr_t vaddr) {
    return vaddr.raw & ~VMM_MMIO_BASE;
}

static inline void* get_vaddr(paddr_t paddr) {
    return (void*)(paddr | VMM_PHYS_MEM_BASE);
}

static inline paddr_t get_paddr_direct(vaddr_t vaddr) {
    return vaddr.raw & ~VMM_PHYS_MEM_BASE;
}

static inline void* get_vaddr_user(paddr_t paddr) {
    return (void*)(paddr | USER_PHYS_MAP_BASE);
}

static inline paddr_t get_paddr_user(vaddr_t vaddr) {
    return vaddr.raw & (USER_PHYS_MAP_BASE-1);
}

void __attribute__((interrupt, target("general-regs-only"))) PF_handler(isr_stack_frame_t* stack_frame, uint64_t err);

paddr_t get_paddr(vaddr_t vaddr);

int VMM_initialise();

pt_entry_t* VMM_alloc_pml4t();

void VMM_map_page(paddr_t paddr, vaddr_t vaddr, pt_entry_t flags, page_size_t size);
void VMM_unmap_page(vaddr_t vaddr, page_size_t size);

void VMM_map_region(paddr_t base, size_t size, vaddr_t vbase, pt_entry_t flags);
void VMM_unmap_region(vaddr_t vbase, size_t size);

__attribute__((alloc_size(1, 2), alloc_align(2))) void* VMM_alloc_pages(size_t n, page_size_t size);
void VMM_free_pages(vaddr_t base, size_t n);
__attribute__((alloc_size(1, 2), alloc_align(2))) void* VMM_alloc_pages_kernelmode(size_t n, page_size_t size);
void VMM_free_pages_kernelmode(vaddr_t base, size_t n);
void* VMM_alloc_pages_usermode(size_t n);
void VMM_free_pages_usermode(vaddr_t base, size_t n);
__attribute__((alloc_size(1, 2), alloc_align(2)))
void* VMM_alloc_pages_mmio(size_t n, page_size_t size);
void VMM_free_pages_mmio(vaddr_t base, size_t n);
