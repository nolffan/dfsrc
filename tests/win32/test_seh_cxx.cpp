// tests/win32/test_seh_cxx.cpp -- DFSRC_TRY / DFSRC_EXCEPT in C++, as in
// aitask.cpp: a block that returns from the function, and one that faults.
#include <windows.h>

extern "C" int cxx_try_returns(volatile int *p)
{
    DFSRC_TRY {
        *p = 7;
        return *p;      // the guard ends with the scope
    } DFSRC_EXCEPT {
        return -1;
    }
}

extern "C" int cxx_try_catches(volatile int *p)
{
    DFSRC_TRY {
        *p = 1;
        return 1;
    } DFSRC_EXCEPT {
        return 2;
    }
}
