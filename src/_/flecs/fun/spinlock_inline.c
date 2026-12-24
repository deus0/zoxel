#pragma once
#include "spinlock_type.c"
extern byte locks_enabled;

// one writer alone (spin_lock) or many readers together (spin_lock_read); not reentrant, several are taken in address
//  order, readers' too (doc/engine/thread_safety.md)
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

    static inline void spin_lock_read(spinlock* lock) {
        if (locks_enabled) {
            AcquireSRWLockShared(lock);
        }
    }

    static inline void spin_unlock_read(spinlock* lock) {
        if (locks_enabled) {
            ReleaseSRWLockShared(lock);
        }
    }

#else
    #define spinlock_writer (1 << 20)   // more than the readers there can be

    static inline void spinlock_init(spinlock* lock) {
        if (locks_enabled) {
            atomic_store(&lock->held, 0);
        }
    }

    static inline void spin_lock(spinlock* lock) {
        if (locks_enabled) {
            int open = 0;
            while (!atomic_compare_exchange_weak_explicit(&lock->held, &open, -spinlock_writer, memory_order_acquire,
                memory_order_relaxed)) {
                open = 0;
                // optionally: sched_yield();
            }
        }
    }

    static inline void spin_unlock(spinlock* lock) {
        if (locks_enabled) {
            // added, not set to 0: a reader may be counting itself in and out
            atomic_fetch_add_explicit(&lock->held, spinlock_writer, memory_order_release);
        }
    }

    static inline void spin_lock_read(spinlock* lock) {
        if (locks_enabled) {
            while (atomic_fetch_add_explicit(&lock->held, 1, memory_order_acquire) < 0) {
                atomic_fetch_sub_explicit(&lock->held, 1, memory_order_relaxed);
                while (atomic_load_explicit(&lock->held, memory_order_relaxed) < 0) { }
            }
        }
    }

    static inline void spin_unlock_read(spinlock* lock) {
        if (locks_enabled) {
            atomic_fetch_sub_explicit(&lock->held, 1, memory_order_release);
        }
    }

#endif
