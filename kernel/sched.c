#include <stddef.h>

#include "sched.h"
#include "macros.h"
#include "memory.h"

#include "../arch/x86/apic.h"
#include "../arch/x86/asm.h"
#include "../arch/x86/time.h"

static volatile kernel_task_t kernel_task;
static size_t ap_waiting_bitfield;

#if !QEMU
static volatile char ap_wakeup_vectors[MAX_LAPICS];
#endif

void __attribute__((noreturn)) sched_wait() {
    for (;;) {
        thread_locked (__ATOMIC_RELAXED) ap_waiting_bitfield |= (1 << cpu_info.lapic_id);
#if QEMU
        sleep();
#else
        monitor((void*)ap_wakeup_vectors + cpu_info.lapic_id);
        mwait((sleep_state_t){.state = 0, .substate = 0});
#endif
        sched_run_kernel_task();
    }
}

int sched_run_kernel_task() {
    kernel_task_t task;
    int ret = -1;

    thread_locked (__ATOMIC_RELAXED) {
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
    bool all_busy = false;

    spin_while (unlikely(!all_aps_initialised()));

    thread_locked (__ATOMIC_RELAXED) {
        size_t next_ap = __builtin_ffsll(ap_waiting_bitfield) - 1;
        if (next_ap == -1ull) {all_busy = true; break;}

        spin_while (kernel_task.task_ready);
        kernel_task = (kernel_task_t){.task_ready = 1, .function = task, .args = args, .args_size = args_size};
#if QEMU
        kvm_vmcall(KVM_HC_KICK_CPU, 0, next_ap, 0, 0);
#else
        ap_wakeup_vectors[next_ap] = 0;
#endif
        ap_waiting_bitfield ^= 1 << next_ap;
        spin_while (kernel_task.task_ready);
    }

    // All APs are busy; complete the task ourself
    if (all_busy) {
        task(args);
        if (args_size) VMM_free_pages_kernelmode(args, num_pages(args_size));
    }

    return 0;
}
