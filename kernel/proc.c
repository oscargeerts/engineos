#include <stdint.h>

#include "proc.h"
#include "debug.h"

void proc_save_state(pcb_t* pcb) {
    FOR_ALL_GP_REGS(SAVE_GP_REG_STATE);
    FOR_ALL_AVX2_REGS(SAVE_AVX2_REG_STATE);

    __asm__ volatile("pushfq; pop %0" : "=m"(pcb->rflags));

    pcb->pml4t = get_pml4t();
}

void proc_load_state(pcb_t* pcb) {
    FOR_ALL_GP_REGS(LOAD_GP_REG_STATE);
    FOR_ALL_AVX2_REGS(LOAD_AVX2_REG_STATE);

    __asm__ volatile("push %0; popfq" :: "m"(pcb->rflags));

    set_pml4t(pcb->pml4t);
}
