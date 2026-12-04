#pragma once
#ifdef zox_windows
    #include <windows.h>
    typedef SRWLOCK spinlock;
#else
    #include <stdatomic.h>

    typedef struct {
        atomic_flag flag;
    } spinlock;
#endif
