#pragma once
#ifdef zox_windows
    #include <windows.h>
    typedef SRWLOCK spinlock;
#else
    #include <stdatomic.h>

    // 0 open, readers in it, or below 0 a writer
    typedef struct {
        atomic_int held;
    } spinlock;
#endif
