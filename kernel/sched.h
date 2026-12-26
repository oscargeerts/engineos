#pragma once

#include <stddef.h>

#include "config.h"

#define SCHED_KT_QUEUE_ENTRIES 64

typedef int (*kernel_task_sig_t)(void*);

typedef struct {
    volatile bool task_ready;
    kernel_task_sig_t function;
    void* args;
    size_t args_size;

    size_t ap_id;

#if MONITOR_MWAIT
    volatile char* wakeup_vector;
#endif
} kernel_task_t;

void __attribute__((noreturn)) sched_wait();
int sched_run_kernel_task(kernel_task_t* task_ptr);
int sched_queue_kernel_task(kernel_task_sig_t task, void* args, size_t args_size);
