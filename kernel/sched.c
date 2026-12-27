#include <stddef.h>

#include "sched.h"
#include "config.h"
#include "macros.h"
#include "memory.h"
#include "panic.h"

#include "../arch/x86/apic.h"
#include "../arch/x86/asm.h"
#include "../arch/x86/cpu_info.h"
#include "../arch/x86/locks.h"
#include "../arch/x86/time.h"

static size_t kt_queue_ptail;
static size_t kt_queue_ctail;
static __attribute__((aligned(PAGE_SIZE_4KB))) kernel_task_t kt_queue[SCHED_KT_QUEUE_ENTRIES];

void __attribute__((noreturn)) sched_wait() {
    for (;;) {
        kernel_task_t* entry;

        thread_locked {
            entry = kt_queue + kt_queue_ctail;
            kt_queue_ctail = (kt_queue_ctail + 1) % (SCHED_KT_QUEUE_ENTRIES);
        }

        entry->ap_id = cpu_info->lapic_id + 1;

#if MONITOR_MWAIT
        entry->wakeup_vector = cpu_info_flat->wakeup_vector;
        *entry->wakeup_vector = 0;
        monitor((void*)entry->wakeup_vector);
        if (*entry->wakeup_vector == 0) mwait((sleep_state_t){.state = 0, .substate = 0});
#else
        if (!entry->task_ready) sleep();
#endif
        // Guard here in case AP woken by interrupt instead of sched_wakeup
        if (entry->task_ready) sched_run_kernel_task(entry);
    }
}

int sched_run_kernel_task(kernel_task_t* task_ptr) {
    int ret = -1;

    kernel_task_t task = *task_ptr;
    *task_ptr = (kernel_task_t){};

    errorif(task.task_ready == 0, return -1, "SCHED: Attempted to run non-ready task.");
    errorif(task.function == NULL, goto done, "SCHED: Invalid kernel task.");

    kernel_log("SCHED: Starting kernel task %x", task.function);
    ret = task.function(task.args);
done:
    if (task.args_size) VMM_free_pages_kernelmode(task.args, num_pages(task.args_size));
    return ret;
}

static void sched_wakeup(kernel_task_t* entry) {
#if KVM
    vmcall(KVM_HC_KICK_CPU, 0, entry->ap_id - 1, 0, 0);
#elif MONITOR_MWAIT
    *entry->wakeup_vector = 1;
#else
    panic("SCHED: Non-mwait/KVM wakeup unsupported.");
#endif
}

int sched_queue_kernel_task(kernel_task_sig_t task, void* args, size_t args_size) {
    kernel_task_t* entry;

    thread_locked {
        entry = kt_queue + kt_queue_ptail;
        if (entry->ap_id == 0) goto none_available;

        kt_queue_ptail = (kt_queue_ptail + 1) % (SCHED_KT_QUEUE_ENTRIES);
    }

    entry->function = task;
    entry->args = args;
    entry->args_size = args_size;
    entry->task_ready = true;

    sched_wakeup(entry);
    return 0;

    // All APs are busy or uninitialised; just call the function on current AP
none_available:
    task(args);
    if (args_size) VMM_free_pages_kernelmode(args, num_pages(args_size));
    return 0;
}
