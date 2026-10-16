#include <stddef.h>

#include "sched.h"
#include "macros.h"
#include "memory.h"

#include "../arch/x86/apic.h"
#include "../arch/x86/asm.h"
#include "../arch/x86/time.h"

static volatile kernel_task_t kernel_task;
static size_t ap_waiting_bitfield;

void __attribute__((noreturn)) sched_wait() {
    for (;;) {
        thread_locked (__ATOMIC_RELAXED) ap_waiting_bitfield |= (1 << lapic_id());
        sleep();
#if QEMU
        sched_run_kernel_task();
#endif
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
    thread_locked (__ATOMIC_RELAXED) {
        spin_while (kernel_task.task_ready);
        kernel_task = (kernel_task_t){.task_ready = 1, .function = task, .args = args, .args_size = args_size};

        spin_while (unlikely(!ap_waiting_bitfield));
        size_t next_ap = __builtin_ffsll(ap_waiting_bitfield) - 1;

#if QEMU
        kvm_vmcall(KVM_HC_KICK_CPU, 0, next_ap, 0, 0);
#else
        x2apic_send_ipi(next_ap, SCHED_WAKEUP_VECTOR);
#endif
        ap_waiting_bitfield ^= 1 << next_ap;
    }

    return 0;
}
