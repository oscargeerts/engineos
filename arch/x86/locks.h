#pragma once

#include <stddef.h>

#include "asm.h"

typedef struct {
    volatile bool __attribute__((aligned(CACHE_LINE_SIZE))) lock;
    size_t __attribute__((aligned(CACHE_LINE_SIZE))) lapic_id;
} lock_t;

typedef struct {
    lock_t* lock;
    int memmodel;
} tl_lock_t;

// Fourth argument controls whether to declare the lock i.e. if the lock is local to the invokation
#define THREAD_LOCKED_UNIQUE(id, memmodel, lock_name, ...) \
    CONCAT(outer, id): for (__VA_OPT__(static lock_t lock_name);;) \
        for (tl_lock_t __attribute__((cleanup(lock_release))) CONCAT(lock_ptr, id) = {&lock_name, memmodel};;) \
            if (1) { \
                lock_acquire(&CONCAT(lock_ptr, id)); \
                goto CONCAT(body, id); \
            } else while (1) \
                if (1) break CONCAT(outer, id); \
                else CONCAT(body, id):


#define THREAD_LOCKED(id, memorder) THREAD_LOCKED_UNIQUE(id, __ATOMIC_RELAXED, CONCAT(lock, id), declare)

// thread_locked... {
//     ...
// }
#define thread_locked THREAD_LOCKED(__COUNTER__, __ATOMIC_ACQUIRE)
#define thread_locked_seq_cst THREAD_LOCKED(__COUNTER__, __ATOMIC_SEQ_CST)
#define thread_locked_global(lock_name) THREAD_LOCKED_UNIQUE(__COUNTER__, __ATOMIC_ACQUIRE, lock_name)
#define thread_locked_global_seq_cst(lock_name) THREAD_LOCKED_UNIQUE(__COUNTER__, __ATOMIC_SEQ_CST, lock_name)

void lock_acquire(tl_lock_t* tl_lock);
void lock_release(tl_lock_t* tl_lock);
