#pragma once

#include <stddef.h>

#include "gdt.h"

#include "../../kernel/config.h"
#include "../../kernel/proc.h"

#define cpu_info ((__seg_gs cpu_info_t*)0)

// Used only for taking address of member; far slower
#define cpu_info_flat ((cpu_info_t*)(rdgsbase().raw))

typedef struct {
    void* kernel_rsp;
    void* user_rsp;

    bool is_bsp;
    size_t lapic_id;

    __attribute__((aligned(GDT_ALIGNMENT))) gdt_entry_t gdt[GDT_NUM_ENTRIES];
    __attribute__((aligned(TSS_ALIGNMENT))) tss_t tss;
    __attribute__((aligned(PAGE_SIZE_4KB))) uint8_t interrupt_stack[PAGE_SIZE_4KB];

    tcb_t* curr_proc;

#if !QEMU
    char __attribute__((aligned(MONITOR_ALIGNMENT))) wakeup_vector[64];
#endif
} cpu_info_t;
