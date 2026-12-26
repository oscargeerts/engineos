#pragma once

#include <stddef.h>

#include "asm.h"
#include "gdt.h"

#include "../../kernel/config.h"
#include "../../kernel/proc.h"
#include "../../kernel/sched.h"

// Flat version used only for taking address of member; far slower
#define cpu_info ((__seg_gs cpu_info_t*)0)
#define cpu_info_flat ((cpu_info_t*)(rdgsbase().raw))

typedef struct {
    void* kernel_rsp;
    void* user_rsp;

    bool is_bsp;
    size_t lapic_id;

    kernel_task_t* curr_task;

    tcb_t* curr_proc;

#if MONITOR_MWAIT
    volatile __attribute__((aligned(MONITOR_ALIGNMENT))) char wakeup_vector[CACHE_LINE_SIZE];
#endif

    __attribute__((aligned(GDT_ALIGNMENT))) gdt_entry_t gdt[GDT_NUM_ENTRIES];
    __attribute__((aligned(TSS_ALIGNMENT))) tss_t tss;

    __attribute__((aligned(PAGE_SIZE_4KB))) uint8_t rsp0_stack[PAGE_SIZE_4KB];

    __attribute__((aligned(PAGE_SIZE_4KB))) uint8_t ist1_stack[PAGE_SIZE_4KB];
    __attribute__((aligned(PAGE_SIZE_4KB))) uint8_t ist2_stack[PAGE_SIZE_4KB];
    __attribute__((aligned(PAGE_SIZE_4KB))) uint8_t ist3_stack[PAGE_SIZE_4KB];
    __attribute__((aligned(PAGE_SIZE_4KB))) uint8_t ist4_stack[PAGE_SIZE_4KB];
    __attribute__((aligned(PAGE_SIZE_4KB))) uint8_t ist5_stack[PAGE_SIZE_4KB];
    __attribute__((aligned(PAGE_SIZE_4KB))) uint8_t ist6_stack[PAGE_SIZE_4KB];
    __attribute__((aligned(PAGE_SIZE_4KB))) uint8_t ist7_stack[PAGE_SIZE_4KB];
} cpu_info_t;
