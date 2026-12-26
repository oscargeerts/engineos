#include "locks.h"
#include "cpu_info.h"

#include "../../kernel/macros.h"

void lock_acquire(tl_lock_t* tl_lock) {
    int memmodel = (tl_lock->memmodel == __ATOMIC_SEQ_CST) ? __ATOMIC_SEQ_CST : __ATOMIC_ACQUIRE;

    // Current AP already holds the lock
    if (tl_lock->lock->lapic_id == cpu_info->lapic_id) return;

    spin_while (__atomic_test_and_set(&tl_lock->lock->lock, memmodel));
    tl_lock->lock->lapic_id = cpu_info->lapic_id;
}

void lock_release(tl_lock_t* tl_lock) {
    int memmodel = (tl_lock->memmodel == __ATOMIC_SEQ_CST) ? __ATOMIC_SEQ_CST : __ATOMIC_RELEASE;

    tl_lock->lock->lapic_id = -1ull;
    __atomic_clear(&tl_lock->lock->lock, memmodel);
}
