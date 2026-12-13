/* tests/win32/test_seh.c -- structured exceptions on signals (seh.c):
 * __try/__except in C as sysmgr.c uses them, DFSRC_TRY in C++ as
 * aitask.cpp does (test_seh_cxx.cpp), and the unhandled filter in a child
 * process, which must then die by the signal. */
#include <windows.h>

#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int g_Fail, g_Count;
#define CHECK(x) do { g_Count++; if (!(x)) { g_Fail++; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

int w32_try_depth(void);
int cxx_try_returns(volatile int *p);     /* test_seh_cxx.cpp */
int cxx_try_catches(volatile int *p);

static volatile int *g_Null;
static int g_Filters;

static int count_filter(int r)
{
    g_Filters++;
    return r;
}

static int g_ChildPipe = -1;
static LONG child_filter(EXCEPTION_POINTERS *info)
{
    char line[128];
    int n = snprintf(line, sizeof(line), "%08x %lu %lx", (unsigned)info->ExceptionRecord->ExceptionCode,
                     (unsigned long)info->ExceptionRecord->ExceptionInformation[0],
                     (unsigned long)info->ExceptionRecord->ExceptionInformation[1]);
    if (write(g_ChildPipe, line, (size_t)n) < 0)
        _exit(3);
    return EXCEPTION_CONTINUE_SEARCH;
}

int main(void)
{
    volatile int caught, v = 0, i;
    volatile int zero = 0;
    DWORD code = 0;
    ULONG_PTR rw = 9, addr = 9;

    /* a write to 0 */
    caught = 0;
    __try {
        *g_Null = 1;
    } __except (code = GetExceptionCode(), rw = GetExceptionInformation()->ExceptionRecord->ExceptionInformation[0],
                addr = GetExceptionInformation()->ExceptionRecord->ExceptionInformation[1], 1) {
        caught = 1;
    }
    CHECK(caught && code == EXCEPTION_ACCESS_VIOLATION);
    CHECK(addr == 0);
#if defined(__i386__) || defined(__x86_64__)
    CHECK(rw == 1);
#endif
    CHECK(w32_try_depth() == 0);
    /* a read of an address of nothing */
    caught = 0;
    __try {
        v = *(volatile int *)(uintptr_t)16;
    } __except (rw = GetExceptionInformation()->ExceptionRecord->ExceptionInformation[0], 1) {
        caught = 1;
    }
    CHECK(caught && rw == 0);
    /* no fault: the handler does not run, the filter is not evaluated */
    caught = 0;
    g_Filters = 0;
    __try {
        v = 5;
    } __except (count_filter(1)) {
        caught = 1;
    }
    CHECK(!caught && v == 5 && g_Filters == 0 && w32_try_depth() == 0);
    /* nested: the inner one catches */
    caught = 0;
    __try {
        __try {
            *g_Null = 2;
        } __except (count_filter(1)) {
            caught = 1;
        }
        v = 6;
    } __except (count_filter(1)) {
        caught = 2;
    }
    CHECK(caught == 1 && v == 6 && g_Filters == 1 && w32_try_depth() == 0);
#if defined(__i386__) || defined(__x86_64__)
    /* an integer division by 0 */
    code = 0;
    __try {
        v = 10 / zero;
    } __except (code = GetExceptionCode(), 1) {
    }
    CHECK(code == EXCEPTION_INT_DIVIDE_BY_ZERO);
#endif
    /* the crash report's loop: a fault on each of many reads */
    caught = 0;
    for (i = 0; i < 1000; i++) {
        __try {
            v = g_Null[i];
        } __except (1) {
            caught++;
        }
    }
    CHECK(caught == 1000 && w32_try_depth() == 0);
    /* C++: a block that returns, and one that faults */
    CHECK(cxx_try_returns(&v) == 7 && w32_try_depth() == 0);
    CHECK(cxx_try_catches(g_Null) == 2 && w32_try_depth() == 0);

    /* the unhandled filter, in a child: then death by SIGSEGV */
    {
        int fds[2], st = 0;
        pid_t pid;
        char buf[128] = { 0 };
        ssize_t n;

        CHECK(pipe(fds) == 0);
        pid = fork();
        if (pid == 0) {
            int devnull = open("/dev/null", 1);
            dup2(devnull, 2);           /* (the report goes to stderr) */
            close(fds[0]);
            g_ChildPipe = fds[1];
            SetUnhandledExceptionFilter(child_filter);
            *(volatile int *)(uintptr_t)0x40 = 1;
            _exit(0);
        }
        close(fds[1]);
        n = read(fds[0], buf, sizeof(buf) - 1);
        waitpid(pid, &st, 0);
        CHECK(n > 0);
#if defined(__i386__) || defined(__x86_64__)
        CHECK(strcmp(buf, "c0000005 1 40") == 0);
#endif
        CHECK(WIFSIGNALED(st) && WTERMSIG(st) == SIGSEGV);
    }
    printf("%d checks, %d failed\n", g_Count, g_Fail);
    return g_Fail != 0;
}
