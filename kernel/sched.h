#pragma once

#include <stddef.h>

#include "../arch/x86/idt.h"

#define SCHED_WAKEUP_VECTOR 0xfe

#define MAX_KERNEL_TASK_ARGS_SIZE 256

typedef int (*kernel_task_sig_t)(void*);

typedef struct {
    volatile bool task_ready;
    kernel_task_sig_t function;
    void* args;
    size_t args_size;
} kernel_task_t;

void __attribute__((interrupt)) sched_wakeup(isr_stack_frame_t* frame);
void __attribute__((noreturn)) sched_wait();
int sched_run_kernel_task();
int sched_queue_kernel_task(kernel_task_sig_t task, void* args, size_t args_size);
