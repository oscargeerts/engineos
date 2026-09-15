#include <stddef.h>

#include "sched.h"
#include "macros.h"

#include "../arch/x86/apic.h"
#include "../arch/x86/asm.h"
#include "../arch/x86/idt.h"
#include "../arch/x86/time.h"

static kernel_task_t kernel_task;
static size_t ap_waiting_bitfield;

void __attribute__((noreturn)) sched_wait() {
    kernel_task_sig_t function;
    void* args;

    for (;;) {
        ap_waiting_bitfield |= (1 << lapic_id());
        sleep();
        ap_waiting_bitfield &= ~(1 << lapic_id());

        function = kernel_task.function;
        args = kernel_task.args;
        kernel_task = (kernel_task_t){};

        function(args);
    }
}

int sched_queue_kernel_task(kernel_task_sig_t task, void* args) {
    thread_locked (__ATOMIC_RELAXED) {
        spin_while (kernel_task.task_ready);
        kernel_task = (kernel_task_t){.task_ready = 1, .function = task, .args = args};
        lapic_send_ipi(__builtin_ffs(ap_waiting_bitfield), SCHED_WAKEUP_VECTOR);
    }

    return 0;
}
