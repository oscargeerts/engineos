#include <stddef.h>

#include "sched.h"
#include "macros.h"
#include "memory.h"
#include "panic.h"
#include "pci.h"

#include "../arch/x86/apic.h"
#include "../arch/x86/asm.h"
#include "../arch/x86/idt.h"
#include "../arch/x86/time.h"

static kernel_task_t kernel_task;
static size_t ap_waiting_bitfield;

void __attribute__((noreturn)) sched_wait() {
    for (;;) {
        thread_locked (__ATOMIC_RELAXED) ap_waiting_bitfield |= (1 << lapic_id());
        sleep();
    }
}

int sched_run_kernel_task() {
    kernel_task_sig_t function;
    uint8_t args_copy[MAX_KERNEL_TASK_ARGS_SIZE];
    void* call_args = args_copy;

    thread_locked (__ATOMIC_RELAXED) {
        ap_waiting_bitfield &= ~(1 << lapic_id());

        function = kernel_task.function;

        panicif(kernel_task.args_size >= MAX_KERNEL_TASK_ARGS_SIZE, "Kernel task argument size too large.");
        memcpy(args_copy, kernel_task.args, kernel_task.args_size);

        // If args_size is zero, we're passing a pointer to be taken by value
        if (kernel_task.args_size == 0) call_args = kernel_task.args;

        kernel_task = (kernel_task_t){};
    }

    if (function == NULL) return -1;
    kernel_log("SCHED: Starting kernel task %x", function);
    return function(call_args);
}

int sched_queue_kernel_task(kernel_task_sig_t task, void* args, size_t args_size) {
    thread_locked (__ATOMIC_RELAXED) {
        spin_while (kernel_task.task_ready);
        kernel_task = (kernel_task_t){.task_ready = 1, .function = task, .args = args, .args_size = args_size};

        spin_while (!ap_waiting_bitfield);
        size_t next_ap = __builtin_ffsll(ap_waiting_bitfield) - 1;

        spin_while (ap_waiting_bitfield >> next_ap & 1) lapic_send_ipi(next_ap, SCHED_WAKEUP_VECTOR);
        spin_while (kernel_task.task_ready);
    }

    return 0;
}
