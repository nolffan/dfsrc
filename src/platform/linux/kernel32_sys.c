/* kernel32_sys.c -- Linux: the rest of kernel32 that the game uses: the
 * handles and the last error, the time, the threads, the mutexes and the
 * critical sections, the memory, the modules (dlopen), the profile
 * (.ini) files, and what describes the system. */
#include "win32_internal.h"

#include <ctype.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/sysinfo.h>
#include <sys/utsname.h>
#include <time.h>
#include <unistd.h>

BOOL w32_close_file_object(HANDLE h);       /* kernel32_file.c */

/* --- objects and errors ------------------------------------------------ */

/* The objects that are handles now: a handle is one of them, else it is
 * not a handle (a value the game made itself, as (HANDLE)0xffffffff for
 * INVALID_HANDLE_VALUE, which on 64 bits is not -1, is never read). */
static pthread_mutex_t s_ObjLock = PTHREAD_MUTEX_INITIALIZER;
static uintptr_t *s_Objs;           /* open addressing; 0 empty, 1 removed */
static size_t s_ObjCap, s_ObjUsed;

static size_t obj_slot(uintptr_t p, size_t cap)
{
    return (size_t)((p >> 4) * 0x9e3779b97f4a7c15ull) & (cap - 1);
}

static void obj_add(uintptr_t p)
{
    size_t i;

    if ((s_ObjUsed + 1) * 2 > s_ObjCap) {
        size_t cap = s_ObjCap ? s_ObjCap * 2 : 256, j;
        uintptr_t *t = (uintptr_t *)calloc(cap, sizeof(uintptr_t));

        if (!t)
            return;
        s_ObjUsed = 0;
        for (j = 0; j < s_ObjCap; j++)
            if (s_Objs[j] > 1) {
                for (i = obj_slot(s_Objs[j], cap); t[i]; i = (i + 1) & (cap - 1))
                    ;
                t[i] = s_Objs[j];
                s_ObjUsed++;
            }
        free(s_Objs);
        s_Objs = t;
        s_ObjCap = cap;
    }
    for (i = obj_slot(p, s_ObjCap); s_Objs[i] > 1; i = (i + 1) & (s_ObjCap - 1))
        ;
    s_Objs[i] = p;
    s_ObjUsed++;
}

static int obj_find(uintptr_t p, size_t *at)
{
    size_t i;

    if (!s_ObjCap)
        return 0;
    for (i = obj_slot(p, s_ObjCap); s_Objs[i]; i = (i + 1) & (s_ObjCap - 1))
        if (s_Objs[i] == p) {
            if (at)
                *at = i;
            return 1;
        }
    return 0;
}

void *w32_new(enum w32_kind kind, size_t size)
{
    w32_object *o = (w32_object *)calloc(1, size);
    if (!o) {
        w32_set_error(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    o->kind = kind;
    pthread_mutex_lock(&s_ObjLock);
    obj_add((uintptr_t)o);
    pthread_mutex_unlock(&s_ObjLock);
    return o;
}

void w32_free(void *o)
{
    size_t at;

    if (!o)
        return;
    pthread_mutex_lock(&s_ObjLock);
    if (obj_find((uintptr_t)o, &at))
        s_Objs[at] = 1;
    pthread_mutex_unlock(&s_ObjLock);
    free(o);
}

static int obj_live(const void *o)
{
    int r;

    pthread_mutex_lock(&s_ObjLock);
    r = obj_find((uintptr_t)o, NULL);
    pthread_mutex_unlock(&s_ObjLock);
    return r;
}


static __thread DWORD t_LastError;

void w32_set_error(DWORD e) { t_LastError = e; }
DWORD GetLastError(void) { return t_LastError; }
void SetLastError(DWORD e) { t_LastError = e; }

DWORD w32_errno_error(int e)
{
    switch (e) {
    case 0: return ERROR_SUCCESS;
    case ENOENT: return ERROR_FILE_NOT_FOUND;
    case ENOTDIR: return ERROR_PATH_NOT_FOUND;
    case EACCES: case EPERM: case EISDIR: return ERROR_ACCESS_DENIED;
    case EEXIST: return ERROR_FILE_EXISTS;
    case EMFILE: case ENFILE: return ERROR_TOO_MANY_OPEN_FILES;
    case EBADF: return ERROR_INVALID_HANDLE;
    case ENOMEM: return ERROR_NOT_ENOUGH_MEMORY;
    case ENOSPC: return ERROR_DISK_FULL;
    case EROFS: return ERROR_WRITE_PROTECT;
    case ENOTEMPTY: return ERROR_DIR_NOT_EMPTY;
    case EINVAL: return ERROR_INVALID_PARAMETER;
    default: return ERROR_NOT_SUPPORTED;
    }
}

/* the standard streams: file objects that are never freed */
static struct { w32_object o; int fd; } s_Std[3] = {
    { { W32_FILE }, 0 }, { { W32_FILE }, 1 }, { { W32_FILE }, 2 },
};

void *w32_get(HANDLE h, enum w32_kind kind)
{
    w32_object *o = (w32_object *)h;
    if (!o || h == INVALID_HANDLE_VALUE || h == W32_PSEUDO_THREAD)
        return NULL;
    if (!(o >= &s_Std[0].o && o <= &s_Std[2].o) && !obj_live(o))
        return NULL;
    return o->kind == kind ? o : NULL;
}

HANDLE GetStdHandle(DWORD which)
{
    switch (which) {
    case STD_INPUT_HANDLE: return (HANDLE)&s_Std[0];
    case STD_OUTPUT_HANDLE: return (HANDLE)&s_Std[1];
    case STD_ERROR_HANDLE: return (HANDLE)&s_Std[2];
    default: return INVALID_HANDLE_VALUE;
    }
}

typedef struct w32_thread w32_thread;
typedef struct w32_mutex w32_mutex;
static BOOL close_thread(w32_thread *t);
static BOOL close_mutex(w32_mutex *m);

BOOL CloseHandle(HANDLE h)
{
    w32_object *o = (w32_object *)h;
    if (!o || h == INVALID_HANDLE_VALUE) {
        w32_set_error(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    if (h == W32_PSEUDO_THREAD || h == W32_PSEUDO_PROCESS)
        return TRUE;
    if (o >= &s_Std[0].o && o <= &s_Std[2].o)
        return TRUE;
    if (!obj_live(o)) {         /* (not a handle of ours) */
        w32_set_error(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    switch (o->kind) {
    case W32_FILE: case W32_MAPPING: case W32_FIND:
        return w32_close_file_object(h);
    case W32_THREAD:
        return close_thread((w32_thread *)o);
    case W32_MUTEX:
        return close_mutex((w32_mutex *)o);
    default:
        w32_set_error(ERROR_INVALID_HANDLE);
        return FALSE;
    }
}

/* --- time -------------------------------------------------------------- */

static uint64_t now_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000u + (uint64_t)ts.tv_nsec / 1000u;
}

/* ms since the start of the program (Windows: since the boot; the game
 * only takes differences). Wraps after 49.7 days, as Windows. */
static uint64_t s_Start;
__attribute__((constructor)) static void time_init(void) { s_Start = now_us(); }

DWORD GetTickCount(void)
{
    return (DWORD)((now_us() - s_Start) / 1000u);
}

/* the counter in µs: 1 MHz, as the frequency that Windows gives on many
 * machines (3.579545 MHz and 1.193182 MHz are others); a 32-bit part of it
 * wraps after 71 minutes, as the game expects of Windows' too. */
BOOL QueryPerformanceCounter(LARGE_INTEGER *c)
{
    c->QuadPart = (LONGLONG)(now_us() - s_Start);
    return TRUE;
}

BOOL QueryPerformanceFrequency(LARGE_INTEGER *f)
{
    f->QuadPart = 1000000;
    return TRUE;
}

void Sleep(DWORD ms)
{
    struct timespec ts;
    if (ms == 0) {
        sched_yield();
        return;
    }
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    while (nanosleep(&ts, &ts) != 0 && errno == EINTR)
        ;
}

static void to_systemtime(const struct tm *tm, long ms, SYSTEMTIME *st)
{
    st->wYear = (WORD)(tm->tm_year + 1900);
    st->wMonth = (WORD)(tm->tm_mon + 1);
    st->wDayOfWeek = (WORD)tm->tm_wday;
    st->wDay = (WORD)tm->tm_mday;
    st->wHour = (WORD)tm->tm_hour;
    st->wMinute = (WORD)tm->tm_min;
    st->wSecond = (WORD)tm->tm_sec;
    st->wMilliseconds = (WORD)ms;
}

void GetLocalTime(SYSTEMTIME *st)
{
    struct timespec ts;
    struct tm tm;
    clock_gettime(CLOCK_REALTIME, &ts);
    localtime_r(&ts.tv_sec, &tm);
    to_systemtime(&tm, ts.tv_nsec / 1000000L, st);
}

void GetSystemTime(SYSTEMTIME *st)
{
    struct timespec ts;
    struct tm tm;
    clock_gettime(CLOCK_REALTIME, &ts);
    gmtime_r(&ts.tv_sec, &tm);
    to_systemtime(&tm, ts.tv_nsec / 1000000L, st);
}

/* --- threads ----------------------------------------------------------- */

struct w32_thread {
    w32_object o;
    pthread_t thread;
    LPTHREAD_START_ROUTINE fn;
    void *arg;
    pthread_mutex_t lock;
    pthread_cond_t done_cond;
    int done;
    int detached;       /* CloseHandle came first: the thread frees itself */
    DWORD code;
};

static __thread w32_thread *t_Self;

static void thread_finish(w32_thread *t, DWORD code)
{
    int free_it;
    pthread_mutex_lock(&t->lock);
    t->code = code;
    t->done = 1;
    free_it = t->detached;
    pthread_cond_broadcast(&t->done_cond);
    pthread_mutex_unlock(&t->lock);
    if (free_it) {
        t->o.kind = 0;
        w32_free(t);
    }
}

static void *thread_main(void *p)
{
    w32_thread *t = (w32_thread *)p;
    t_Self = t;
    thread_finish(t, t->fn(t->arg));
    return NULL;
}

HANDLE CreateThread(LPSECURITY_ATTRIBUTES sa, SIZE_T stack, LPTHREAD_START_ROUTINE fn, void *arg,
                    DWORD flags, LPDWORD id)
{
    w32_thread *t;
    pthread_attr_t attr;
    (void)sa; (void)flags;      /* CREATE_SUSPENDED: not used by the game */
    t = (w32_thread *)w32_new(W32_THREAD, sizeof(*t));
    if (!t)
        return NULL;
    t->fn = fn;
    t->arg = arg;
    t->code = STILL_ACTIVE;
    pthread_mutex_init(&t->lock, NULL);
    pthread_cond_init(&t->done_cond, NULL);
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    if (stack)
        pthread_attr_setstacksize(&attr, stack < 65536 ? 65536 : stack);
    if (pthread_create(&t->thread, &attr, thread_main, t) != 0) {
        pthread_attr_destroy(&attr);
        w32_free(t);
        w32_set_error(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    pthread_attr_destroy(&attr);
    if (id)
        *id = (DWORD)(uintptr_t)t;
    return (HANDLE)t;
}

void ExitThread(DWORD code)
{
    if (t_Self)
        thread_finish(t_Self, code);
    pthread_exit(NULL);
}

static BOOL close_thread(w32_thread *t)
{
    int free_it;
    pthread_mutex_lock(&t->lock);
    free_it = t->done;
    t->detached = 1;
    pthread_mutex_unlock(&t->lock);
    if (free_it) {
        t->o.kind = 0;
        w32_free(t);
    }
    return TRUE;
}

HANDLE GetCurrentThread(void) { return W32_PSEUDO_THREAD; }
DWORD GetCurrentThreadId(void) { return (DWORD)(uintptr_t)pthread_self(); }
HANDLE GetCurrentProcess(void) { return W32_PSEUDO_PROCESS; }

/* priorities: kept, not applied (a normal user cannot raise them) */
BOOL SetThreadPriority(HANDLE t, int prio) { (void)t; (void)prio; return TRUE; }
int GetThreadPriority(HANDLE t) { (void)t; return THREAD_PRIORITY_NORMAL; }
static DWORD s_PriorityClass = NORMAL_PRIORITY_CLASS;
BOOL SetPriorityClass(HANDLE p, DWORD cls) { (void)p; s_PriorityClass = cls; return TRUE; }
DWORD GetPriorityClass(HANDLE p) { (void)p; return s_PriorityClass; }
DWORD ResumeThread(HANDLE t) { (void)t; return 0; }

/* --- mutexes and waits ------------------------------------------------- */

struct w32_mutex {
    w32_object o;
    pthread_mutex_t m;
};

HANDLE CreateMutexA(LPSECURITY_ATTRIBUTES sa, BOOL owner, LPCSTR name)
{
    pthread_mutexattr_t attr;
    w32_mutex *m;
    (void)sa; (void)name;   /* a named mutex is one of this process only */
    m = (w32_mutex *)w32_new(W32_MUTEX, sizeof(*m));
    if (!m)
        return NULL;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&m->m, &attr);
    pthread_mutexattr_destroy(&attr);
    if (owner)
        pthread_mutex_lock(&m->m);
    w32_set_error(ERROR_SUCCESS);
    return (HANDLE)m;
}

BOOL ReleaseMutex(HANDLE h)
{
    w32_mutex *m = (w32_mutex *)w32_get(h, W32_MUTEX);
    return m && pthread_mutex_unlock(&m->m) == 0;
}

static BOOL close_mutex(w32_mutex *m)
{
    pthread_mutex_destroy(&m->m);
    m->o.kind = 0;
    w32_free(m);
    return TRUE;
}

static void deadline(struct timespec *ts, DWORD ms)
{
    clock_gettime(CLOCK_REALTIME, ts);
    ts->tv_sec += ms / 1000;
    ts->tv_nsec += (long)(ms % 1000) * 1000000L;
    if (ts->tv_nsec >= 1000000000L) {
        ts->tv_sec++;
        ts->tv_nsec -= 1000000000L;
    }
}

DWORD WaitForSingleObject(HANDLE h, DWORD ms)
{
    w32_object *o = (w32_object *)h;
    struct timespec ts;
    if (!o || h == INVALID_HANDLE_VALUE || h == W32_PSEUDO_THREAD || h == W32_PSEUDO_PROCESS)
        return WAIT_FAILED;
    if (o->kind == W32_MUTEX) {
        w32_mutex *m = (w32_mutex *)o;
        int r;
        if (ms == INFINITE)
            r = pthread_mutex_lock(&m->m);
        else if (ms == 0)
            r = pthread_mutex_trylock(&m->m);
        else {
            deadline(&ts, ms);
            r = pthread_mutex_timedlock(&m->m, &ts);
        }
        return r == 0 ? WAIT_OBJECT_0 : (r == ETIMEDOUT || r == EBUSY) ? WAIT_TIMEOUT : WAIT_FAILED;
    }
    if (o->kind == W32_THREAD) {
        w32_thread *t = (w32_thread *)o;
        int r = 0;
        pthread_mutex_lock(&t->lock);
        if (ms != INFINITE)
            deadline(&ts, ms);
        while (!t->done && r == 0)
            r = ms == INFINITE ? pthread_cond_wait(&t->done_cond, &t->lock)
                               : pthread_cond_timedwait(&t->done_cond, &t->lock, &ts);
        r = t->done;
        pthread_mutex_unlock(&t->lock);
        return r ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
    }
    return WAIT_FAILED;
}

/* --- critical sections and the interlocked functions ------------------- */

void InitializeCriticalSection(CRITICAL_SECTION *cs)
{
    pthread_mutexattr_t attr;
    pthread_mutex_t *m = (pthread_mutex_t *)malloc(sizeof(*m));
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);  /* as Windows' */
    pthread_mutex_init(m, &attr);
    pthread_mutexattr_destroy(&attr);
    memset(cs, 0, sizeof(*cs));
    cs->impl = m;
}

void DeleteCriticalSection(CRITICAL_SECTION *cs)
{
    if (cs->impl) {
        pthread_mutex_destroy((pthread_mutex_t *)cs->impl);
        free(cs->impl);
        cs->impl = NULL;
    }
}

void EnterCriticalSection(CRITICAL_SECTION *cs) { pthread_mutex_lock((pthread_mutex_t *)cs->impl); }
void LeaveCriticalSection(CRITICAL_SECTION *cs) { pthread_mutex_unlock((pthread_mutex_t *)cs->impl); }

LONG InterlockedIncrement(LONG volatile *p) { return __atomic_add_fetch(p, 1, __ATOMIC_SEQ_CST); }
LONG InterlockedDecrement(LONG volatile *p) { return __atomic_sub_fetch(p, 1, __ATOMIC_SEQ_CST); }
LONG InterlockedExchange(LONG volatile *p, LONG v) { return __atomic_exchange_n(p, v, __ATOMIC_SEQ_CST); }

/* --- memory ------------------------------------------------------------ */

static int to_prot(DWORD protect)
{
    switch (protect & 0xff) {
    case 0x01: return PROT_NONE;                            /* PAGE_NOACCESS */
    case PAGE_READONLY: return PROT_READ;
    case PAGE_READWRITE: return PROT_READ | PROT_WRITE;
    case 0x10: return PROT_EXEC;                            /* PAGE_EXECUTE */
    case 0x20: return PROT_EXEC | PROT_READ;                /* PAGE_EXECUTE_READ */
    case PAGE_EXECUTE_READWRITE: return PROT_EXEC | PROT_READ | PROT_WRITE;
    default: return PROT_READ | PROT_WRITE;
    }
}

/* the reservations, for MEM_RELEASE (which gives no size) */
#define MAX_REGIONS 256
static struct { void *addr; size_t size; } s_Regions[MAX_REGIONS];
static pthread_mutex_t s_RegionLock = PTHREAD_MUTEX_INITIALIZER;

void *VirtualAlloc(void *p, SIZE_T n, DWORD type, DWORD protect)
{
    int i;
    size_t page = (size_t)sysconf(_SC_PAGESIZE);
    if (p && !(type & MEM_RESERVE)) {
        /* commit in a reservation: the pages become usable */
        uintptr_t a = (uintptr_t)p & ~(page - 1);
        size_t len = ((uintptr_t)p + n - a + page - 1) & ~(page - 1);
        if (mprotect((void *)a, len, to_prot(protect)) != 0) {
            w32_set_error(ERROR_INVALID_PARAMETER);
            return NULL;
        }
        return p;
    }
    n = (n + page - 1) & ~(page - 1);
    p = mmap(p, n, (type & MEM_COMMIT) ? to_prot(protect) : PROT_NONE,
             MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (p == MAP_FAILED) {
        w32_set_error(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    pthread_mutex_lock(&s_RegionLock);
    for (i = 0; i < MAX_REGIONS; i++)
        if (!s_Regions[i].addr) {
            s_Regions[i].addr = p;
            s_Regions[i].size = n;
            break;
        }
    pthread_mutex_unlock(&s_RegionLock);
    return p;
}

BOOL VirtualFree(void *p, SIZE_T n, DWORD type)
{
    int i;
    BOOL ok = FALSE;
    if (type & MEM_DECOMMIT) {
        /* the pages are given back and become unusable */
        return madvise(p, n, MADV_DONTNEED) == 0 && mprotect(p, n, PROT_NONE) == 0;
    }
    pthread_mutex_lock(&s_RegionLock);
    for (i = 0; i < MAX_REGIONS; i++)
        if (s_Regions[i].addr == p) {
            ok = munmap(p, s_Regions[i].size) == 0;
            s_Regions[i].addr = NULL;
            break;
        }
    pthread_mutex_unlock(&s_RegionLock);
    return ok;
}

/* Windows tests the pages; here only the null pointer is bad. */
BOOL IsBadReadPtr(const void *p, UINT_PTR n) { return n && !p; }
BOOL IsBadWritePtr(void *p, UINT_PTR n) { return n && !p; }
BOOL IsBadCodePtr(FARPROC p) { return !p; }

void GlobalMemoryStatus(MEMORYSTATUS *ms)
{
    struct sysinfo si;
    uint64_t total = 0, avail = 0;
    if (sysinfo(&si) == 0) {
        total = (uint64_t)si.totalram * si.mem_unit;
        avail = (uint64_t)(si.freeram + si.bufferram) * si.mem_unit;
    }
    /* 32-bit fields: at most 2 GB, as Windows gives a 32-bit program */
    if (total > 0x7fffffff) total = 0x7fffffff;
    if (avail > 0x7fffffff) avail = 0x7fffffff;
    memset(ms, 0, sizeof(*ms));
    ms->dwLength = sizeof(*ms);
    ms->dwMemoryLoad = total ? (DWORD)(100 - avail * 100 / total) : 0;
    ms->dwTotalPhys = (SIZE_T)total;
    ms->dwAvailPhys = (SIZE_T)avail;
    ms->dwTotalPageFile = (SIZE_T)total;
    ms->dwAvailPageFile = (SIZE_T)avail;
    ms->dwTotalVirtual = 0x7ffe0000;
    ms->dwAvailVirtual = 0x7ffe0000;
}

/* --- the system -------------------------------------------------------- */

void GetSystemInfo(SYSTEM_INFO *si)
{
    memset(si, 0, sizeof(*si));
    si->dwPageSize = (DWORD)sysconf(_SC_PAGESIZE);
    si->lpMinimumApplicationAddress = (void *)0x10000;
    si->lpMaximumApplicationAddress = (void *)0x7ffeffff;
    si->dwNumberOfProcessors = (DWORD)sysconf(_SC_NPROCESSORS_ONLN);
    si->dwActiveProcessorMask = ((DWORD_PTR)1 << (si->dwNumberOfProcessors > 31 ? 31 : si->dwNumberOfProcessors)) - 1;
    si->dwProcessorType = 586;      /* PROCESSOR_INTEL_PENTIUM */
    si->dwAllocationGranularity = 65536;
    si->wProcessorLevel = 6;
}

/* Windows XP (5.1), NT: what the game knows of */
BOOL GetVersionExA(OSVERSIONINFO *vi)
{
    vi->dwMajorVersion = 5;
    vi->dwMinorVersion = 1;
    vi->dwBuildNumber = 2600;
    vi->dwPlatformId = VER_PLATFORM_WIN32_NT;
    snprintf(vi->szCSDVersion, sizeof(vi->szCSDVersion), "Linux");
    return TRUE;
}

DWORD GetVersion(void)
{
    return 5 | (1 << 8) | (2600u << 16);
}

BOOL GetVolumeInformationA(LPCSTR root, LPSTR name, DWORD namesize, LPDWORD serial, LPDWORD maxlen,
                           LPDWORD flags, LPSTR fs, DWORD fssize)
{
    (void)root;
    if (name && namesize)
        snprintf(name, namesize, "LINUX");
    if (serial)
        *serial = 0x4c494e58;
    if (maxlen)
        *maxlen = 255;
    if (flags)
        *flags = 0;
    if (fs && fssize)
        snprintf(fs, fssize, "NTFS");
    return TRUE;
}

DWORD GetEnvironmentVariableA(LPCSTR name, LPSTR buf, DWORD size)
{
    const char *v = getenv(name);
    size_t n;
    if (!v) {
        w32_set_error(203);     /* ERROR_ENVVAR_NOT_FOUND */
        return 0;
    }
    n = strlen(v);
    if (n + 1 > size)
        return (DWORD)(n + 1);
    memcpy(buf, v, n + 1);
    return (DWORD)n;
}

void OutputDebugStringA(LPCSTR s)
{
    if (getenv("DFSRC_DEBUG_OUTPUT"))
        fputs(s, stderr);
}

DWORD FormatMessageA(DWORD flags, LPCVOID src, DWORD id, DWORD lang, LPSTR buf, DWORD size, va_list *args)
{
    (void)flags; (void)src; (void)lang; (void)args;
    if (!buf || !size)
        return 0;
    return (DWORD)snprintf(buf, size, "Error %lu", (unsigned long)id);
}

int MulDiv(int a, int b, int c)
{
    int64_t r, q, rem;
    if (c == 0)
        return -1;
    r = (int64_t)a * b;
    q = r / c;
    rem = r % c;
    /* rounded half away from zero, as Windows */
    if (2 * (rem < 0 ? -rem : rem) >= (c < 0 ? -(int64_t)c : c))
        q += ((r < 0) != (c < 0)) ? -1 : 1;
    if (q > 0x7fffffff || q < -0x7fffffffLL - 1)
        return -1;
    return (int)q;
}

/* (SetUnhandledExceptionFilter: seh.c) */

void ExitProcess(UINT code) { exit((int)code); }
BOOL TerminateProcess(HANDLE p, UINT code)
{
    if (p == W32_PSEUDO_PROCESS)
        _exit((int)code);
    return FALSE;
}

/* CreateProcess: the game starts its updater with it; not on Linux */
BOOL CreateProcessA(LPCSTR app, LPSTR cmd, LPSECURITY_ATTRIBUTES pa, LPSECURITY_ATTRIBUTES ta,
                    BOOL inherit, DWORD flags, void *env, LPCSTR dir, STARTUPINFO *si,
                    PROCESS_INFORMATION *pi)
{
    (void)app; (void)cmd; (void)pa; (void)ta; (void)inherit; (void)flags; (void)env; (void)dir;
    (void)si;
    if (pi)
        memset(pi, 0, sizeof(*pi));
    w32_set_error(ERROR_NOT_SUPPORTED);
    return FALSE;
}

BOOL GetExitCodeProcess(HANDLE p, LPDWORD code)
{
    (void)p;
    if (code)
        *code = 0;
    return FALSE;
}

/* --- modules ----------------------------------------------------------- */

/* The game's module: its name is ".\dfbhd.exe" in the working directory,
 * the game's directory (main.c goes there). Its paths are made from it
 * with backslashes, in buffers as short as 128 bytes. */
static const char s_ModuleName[] = ".\\dfbhd.exe";
#define W32_MAIN_MODULE ((HMODULE)(uintptr_t)0x400000)

DWORD GetModuleFileNameA(HMODULE m, LPSTR name, DWORD size)
{
    Dl_info info;
    const char *s = s_ModuleName;
    if (m && m != W32_MAIN_MODULE) {
        void *sym = dlsym(m, "_init");
        if (sym && dladdr(sym, &info) && info.dli_fname)
            s = info.dli_fname;
    }
    if (!size)
        return 0;
    snprintf(name, size, "%s", s);
    return (DWORD)strlen(name);
}

/* the DLLs of Windows that this layer is: kernel32, user32, ... */
static int is_system_dll(const char *name)
{
    static const char *const dlls[] = { "kernel32", "user32", "gdi32", "advapi32", "winmm",
                                        "shlwapi", "ole32", "wsock32", "ws2_32",
                                        "cmprssh1",             /* (dlls.c) */
                                        "dpnhpast",             /* (gdevice.cpp loads it to
                                                                 * find DirectX 8.1, no more) */
                                        NULL };
    const char *b = strrchr(name, '\\');
    int i;
    b = b ? b + 1 : name;
    for (i = 0; dlls[i]; i++) {
        size_t n = strlen(dlls[i]);
        if (!strncasecmp(b, dlls[i], n) && (!b[n] || !strcasecmp(b + n, ".dll")))
            return 1;
    }
    return 0;
}

HMODULE GetModuleHandleA(LPCSTR name)
{
    if (!name || is_system_dll(name))
        return W32_MAIN_MODULE;
    w32_set_error(ERROR_MOD_NOT_FOUND);
    return NULL;
}

static BOOL IsDebuggerPresent_(void) { return FALSE; }

/* A DLL's name to the Linux libraries to try, in turn: the known ones,
 * then lib<name>.so and <name>.so beside the game and in the system. */
HMODULE LoadLibraryA(LPCSTR name)
{
    static const struct { const char *dll; const char *so[3]; } known[] = {
        { "sdl2.dll", { "libSDL2-2.0.so.0", "libSDL2.so", NULL } },
        { "binkw32.dll", { "./libbinkw32.so", "libbinkw32.so", NULL } },
    };
    char base[256], try_[300], *dot;
    const char *slash;
    void *h;
    size_t i;

    if (is_system_dll(name))
        return W32_MAIN_MODULE;
    slash = strrchr(name, '\\');
    if (!slash)
        slash = strrchr(name, '/');
    snprintf(base, sizeof(base), "%s", slash ? slash + 1 : name);
    for (i = 0; base[i]; i++)
        base[i] = (char)tolower((unsigned char)base[i]);
    for (i = 0; i < sizeof(known) / sizeof(known[0]); i++)
        if (!strcmp(base, known[i].dll)) {
            int k;
            for (k = 0; k < 3 && known[i].so[k]; k++)
                if ((h = dlopen(known[i].so[k], RTLD_NOW)) != NULL)
                    return (HMODULE)h;
        }
    dot = strrchr(base, '.');
    if (dot && !strcmp(dot, ".dll"))
        *dot = 0;
    snprintf(try_, sizeof(try_), "./lib%s.so", base);
    if ((h = dlopen(try_, RTLD_NOW)) != NULL)
        return (HMODULE)h;
    snprintf(try_, sizeof(try_), "lib%s.so", base);
    if ((h = dlopen(try_, RTLD_NOW)) != NULL)
        return (HMODULE)h;
    w32_set_error(ERROR_MOD_NOT_FOUND);
    return NULL;
}

FARPROC w32_builtin_proc(const char *name);    /* user32.c */
FARPROC w32_dll_proc(const char *name);        /* dlls.c */

FARPROC GetProcAddress(HMODULE m, LPCSTR name)
{
    void *p;
    if (!m || (uintptr_t)name < 0x10000) {     /* (an ordinal: none here) */
        w32_set_error(ERROR_PROC_NOT_FOUND);
        return NULL;
    }
    /* the functions of the system's DLLs that the game finds by name */
    if (m == W32_MAIN_MODULE) {
        if (!strcmp(name, "IsDebuggerPresent"))
            return (FARPROC)IsDebuggerPresent_;
        if ((p = (void *)w32_builtin_proc(name)) != NULL)
            return (FARPROC)p;
        if ((p = (void *)w32_dll_proc(name)) != NULL)
            return (FARPROC)p;
    }
    p = dlsym(m == W32_MAIN_MODULE ? RTLD_DEFAULT : (void *)m, name);
    if (!p)
        w32_set_error(ERROR_PROC_NOT_FOUND);
    return (FARPROC)p;
}

BOOL FreeLibrary(HMODULE m)
{
    if (!m)
        return FALSE;
    if (m == W32_MAIN_MODULE)       /* (a built-in DLL: nothing to free) */
        return TRUE;
    return dlclose(m) == 0;
}

/* --- the command line -------------------------------------------------- */

static char s_CommandLine[4096] = "dfbhd.exe";

/* main.c: the command line of Windows from argv: the program, then each
 * argument, quoted when it has a space */
void w32_set_command_line(int argc, char **argv)
{
    size_t n = 0;
    int i;
    n += (size_t)snprintf(s_CommandLine, sizeof(s_CommandLine), "dfbhd.exe");
    for (i = 1; i < argc && n < sizeof(s_CommandLine); i++)
        n += (size_t)snprintf(s_CommandLine + n, sizeof(s_CommandLine) - n,
                              strchr(argv[i], ' ') ? " \"%s\"" : " %s", argv[i]);
}

LPSTR GetCommandLineA(void)
{
    return s_CommandLine;
}

/* --- profile (.ini) files ---------------------------------------------- */

/* The file read whole into memory; sections and keys in any case, as
 * Windows. A null section or key lists the sections or the keys, each
 * ended by a 0, the list by another. */
static char *read_whole(const char *file, size_t *len)
{
    char path[4096];
    FILE *f;
    char *buf;
    long n;
    /* (Windows: a bare name is in the Windows directory; here, in the
     * working directory, the game's) */
    f = fopen(w32_path(file, path, sizeof(path)), "rb");
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = (char *)malloc((size_t)n + 1);
    if (buf) {
        *len = fread(buf, 1, (size_t)n, f);
        buf[*len] = 0;
    }
    fclose(f);
    return buf;
}

static char *trim(char *s)
{
    char *e;
    while (*s == ' ' || *s == '\t')
        s++;
    e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n'))
        *--e = 0;
    return s;
}

/* to out (size), as Windows: a list of names, or the value */
static DWORD put_list(char *out, DWORD size, DWORD n, const char *name)
{
    size_t len = strlen(name);
    if (n + len + 2 > size)
        return n;
    memcpy(out + n, name, len + 1);
    return n + (DWORD)len + 1;
}

DWORD GetPrivateProfileStringA(LPCSTR sec, LPCSTR key, LPCSTR def, LPSTR out, DWORD size, LPCSTR file)
{
    size_t len = 0;
    char *buf, *line, *next, *cur = NULL;
    DWORD n = 0;
    int found = 0;

    if (!out || !size)
        return 0;
    out[0] = 0;
    buf = file ? read_whole(file, &len) : NULL;
    for (line = buf; line && *line; line = next) {
        char *s;
        next = strchr(line, '\n');
        if (next)
            *next++ = 0;
        s = trim(line);
        if (*s == '[') {
            char *e = strchr(s, ']');
            if (e)
                *e = 0;
            cur = trim(s + 1);
            if (!sec)
                n = put_list(out, size, n, cur);
            continue;
        }
        if (!sec || !cur || strcasecmp(cur, sec) || !*s || *s == ';')
            continue;
        {
            char *eq = strchr(s, '=');
            char *k, *v;
            if (!eq)
                continue;
            *eq = 0;
            k = trim(s);
            v = trim(eq + 1);
            if (!key) {
                n = put_list(out, size, n, k);
            } else if (!strcasecmp(k, key)) {
                size_t vl = strlen(v);
                /* quotes around the whole value are dropped, as Windows */
                if (vl >= 2 && ((v[0] == '"' && v[vl - 1] == '"') || (v[0] == '\'' && v[vl - 1] == '\''))) {
                    v[vl - 1] = 0;
                    v++;
                }
                snprintf(out, size, "%s", v);
                n = (DWORD)strlen(out);
                found = 1;
                break;
            }
        }
    }
    free(buf);
    if (!sec || !key) {
        out[n] = 0;     /* the second 0 of the list */
        return n ? n : 0;
    }
    if (!found) {
        snprintf(out, size, "%s", def ? def : "");
        n = (DWORD)strlen(out);
    }
    return n;
}

BOOL WritePrivateProfileStringA(LPCSTR sec, LPCSTR key, LPCSTR val, LPCSTR file)
{
    size_t len = 0, cap;
    char *buf = read_whole(file, &len), *line, *next, *cur = NULL;
    char *out;
    size_t n = 0;
    int insec = 0, done = 0, seen_sec = 0;
    char path[4096];
    FILE *f;

    if (!sec || !file)
        return FALSE;
    cap = len + strlen(sec) + (key ? strlen(key) : 0) + (val ? strlen(val) : 0) + 64;
    out = (char *)malloc(cap);
    if (!out) {
        free(buf);
        return FALSE;
    }
#define EMIT(...) (n += (size_t)snprintf(out + n, cap - n, __VA_ARGS__))
    for (line = buf; line && *line; line = next) {
        char copy[4096], *s;
        next = strchr(line, '\n');
        if (next)
            *next++ = 0;
        snprintf(copy, sizeof(copy), "%s", line);
        s = trim(copy);
        if (*s == '[') {
            char *e = strchr(s, ']');
            if (insec && !done && key && val) {     /* the key was not there: at the end of its section */
                EMIT("%s=%s\n", key, val);
                done = 1;
            }
            if (e)
                *e = 0;
            cur = trim(s + 1);
            insec = !strcasecmp(cur, sec);
            seen_sec |= insec;
            if (insec && !key)  /* a null key deletes the section */
                continue;
        } else if (insec) {
            char *eq = strchr(s, '=');
            if (!key)
                continue;
            if (eq) {
                *eq = 0;
                if (!strcasecmp(trim(s), key)) {
                    if (val && !done)
                        EMIT("%s=%s\n", key, val);
                    done = 1;
                    continue;   /* a null value deletes the key */
                }
            }
        }
        EMIT("%s\n", line);
    }
    if (!done && key && val) {
        if (!seen_sec)
            EMIT("[%s]\n", sec);
        EMIT("%s=%s\n", key, val);
    }
#undef EMIT
    free(buf);
    f = fopen(w32_path(file, path, sizeof(path)), "wb");
    if (!f) {
        free(out);
        return FALSE;
    }
    fwrite(out, 1, n, f);
    fclose(f);
    free(out);
    return TRUE;
}
