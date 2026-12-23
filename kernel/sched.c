#include <stddef.h>

#include "sched.h"
#include "config.h"
#include "macros.h"
#include "memory.h"

#include "../arch/x86/apic.h"
#include "../arch/x86/asm.h"
#include "../arch/x86/cpu_info.h"
#include "../arch/x86/time.h"

static volatile kernel_task_t kernel_task;
static size_t ap_waiting_bitfield;

#if MONITOR_MWAIT
static volatile char* ap_wakeup_vectors[MAX_LAPICS];
#endif

void __attribute__((noreturn)) sched_wait() {
    for (;;) {
#if MONITOR_MWAIT
        volatile char* wakeup_vector = cpu_info_flat->wakeup_vector;
        ap_wakeup_vectors[cpu_info->lapic_id] = wakeup_vector;
        *wakeup_vector = 0;

        thread_locked (__ATOMIC_SEQ_CST) ap_waiting_bitfield |= (1 << cpu_info->lapic_id);

        monitor(cpu_info_flat->wakeup_vector);
        if (*wakeup_vector == 0) mwait((sleep_state_t){.state = 0, .substate = 0});
#else
        thread_locked (__ATOMIC_SEQ_CST) ap_waiting_bitfield |= (1 << cpu_info->lapic_id);
        sleep();
#endif
        if (likely(kernel_task.task_ready)) sched_run_kernel_task();
    }
}

int sched_run_kernel_task() {
    kernel_task_t task;
    int ret = -1;

    thread_locked (__ATOMIC_SEQ_CST) {
        task = kernel_task;
        kernel_task.task_ready = 0;
    }

    errorif(task.task_ready == 0, return -1, "SCHED: Attempted to run non-ready task.");
    errorif(task.function == NULL, goto done, "SCHED: Invalid kernel task.");

    kernel_log("SCHED: Starting kernel task %x", task.function);
    ret = task.function(task.args);
done:
    if (task.args_size) VMM_free_pages_kernelmode(task.args, num_pages(task.args_size));
    return ret;
}

static void sched_wakeup(size_t id) {
#if KVM
        vmcall(KVM_HC_KICK_CPU, 0, id, 0, 0);
#else
        *ap_wakeup_vectors[id] = 1;
#endif
}

int sched_queue_kernel_task(kernel_task_sig_t task, void* args, size_t args_size) {
    thread_locked (__ATOMIC_SEQ_CST) {
        size_t next_ap = __builtin_ffsll(ap_waiting_bitfield) - 1;
        if (next_ap == -1ull) goto none_available;

        ap_waiting_bitfield ^= 1 << next_ap;

        spin_while (unlikely(kernel_task.task_ready));
        kernel_task = (kernel_task_t){.task_ready = 1, .function = task, .args = args, .args_size = args_size};

        sched_wakeup(next_ap);
        return 0;
    }

    // All APs are busy or uninitialised; just call the function on current AP
none_available:
    task(args);
    if (args_size) VMM_free_pages_kernelmode(args, num_pages(args_size));
    return 0;
}
