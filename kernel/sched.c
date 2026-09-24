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
    kernel_task_t task;
    int ret = -1;

    thread_locked (__ATOMIC_RELAXED) {
        spin_while(unlikely(!kernel_task.task_ready));
        task = kernel_task;
        kernel_task.task_ready = 0;
    }

    errorif(task.function == NULL, goto done, "SCHED: Invalid kernel task.");

    kernel_log("SCHED: Starting kernel task %x", task.function);
    ret = task.function(task.args);
done:
    if (task.args_size) VMM_free_pages_kernelmode(task.args, num_pages(task.args_size));
    return ret;
}

int sched_queue_kernel_task(kernel_task_sig_t task, void* args, size_t args_size) {
    // If args_size is zero, we're passing a pointer to be taken by value
    void* args_copy = !args_size ? args : VMM_alloc_pages_kernelmode(num_pages(args_size), PAGE_SIZE_4KB);
    memcpy(args_copy, args, args_size);

    thread_locked (__ATOMIC_RELAXED) {
        spin_while (kernel_task.task_ready);
        kernel_task = (kernel_task_t){.task_ready = 1, .function = task, .args = args_copy, .args_size = args_size};

        spin_while (!ap_waiting_bitfield);
        size_t next_ap = __builtin_ffsll(ap_waiting_bitfield) - 1;

        lapic_send_ipi(next_ap, SCHED_WAKEUP_VECTOR);
        ap_waiting_bitfield &= ~(1 << next_ap);
    }

    return 0;
}
