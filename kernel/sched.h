#pragma once

#include <stddef.h>

#include "../arch/x86/idt.h"

#define SCHED_WAKEUP_VECTOR 0xfe

typedef int (*kernel_task_sig_t)(void*);

typedef struct {
    volatile bool task_ready;
    kernel_task_sig_t function;
    void* args;
} kernel_task_t;

void __attribute__((interrupt)) sched_wakeup(isr_stack_frame_t* frame);
void __attribute__((noreturn)) sched_wait();
int sched_queue_kernel_task(kernel_task_sig_t task, void* args);
