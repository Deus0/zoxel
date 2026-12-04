#pragma once
#include "spinlock_type.c"
extern byte locks_enabled;

#ifdef zox_windows


    static inline void spinlock_init(spinlock* lock) {
        if (locks_enabled) {
            InitializeSRWLock(lock);
        }
    }

    static inline void spin_lock(spinlock* lock) {
        if (locks_enabled) {
            AcquireSRWLockExclusive(lock);
        }
    }

    static inline void spin_unlock(spinlock* lock) {
        if (locks_enabled) {
            ReleaseSRWLockExclusive(lock);
        }
    }

#else

    static inline void spinlock_init(spinlock* lock) {
        if (locks_enabled) {
            atomic_flag_clear(&lock->flag);
        }
    }

    static inline void spin_lock(spinlock* lock) {
        if (locks_enabled) {
            while (atomic_flag_test_and_set_explicit(&lock->flag, memory_order_acquire)) {
                // optionally: sched_yield();
            }
        }
    }

    static inline void spin_unlock(spinlock* lock) {
        if (locks_enabled) {
            atomic_flag_clear_explicit(&lock->flag, memory_order_release);
        }
    }

#endif
