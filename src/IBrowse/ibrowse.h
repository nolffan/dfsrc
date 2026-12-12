/* ibrowse.h -- IBrowse.dll, NovaLogic's in-game web browser ("IBrowse 2.0").
 *
 * The declarations that the source files share. The names are ours: the
 * retail DLL has no symbols, only its 43 exports (IBrowse.def). The
 * addresses are those of the retail IBrowse.dll (image base 0x10000000).
 */
#ifndef IBROWSE_H
#define IBROWSE_H

#include <windows.h>
#include <string.h>
#include <stdlib.h>

/* The surface that the browser draws into (a DirectDraw-like description:
 * the height comes before the width). 0x24 bytes. */
typedef struct IBSURFACE
{
    int height;
    int width;
    int pitch;          /* bytes per row */
    int bits;           /* 8 or 32 */
    int unknown10;
    unsigned long rmask;
    unsigned long gmask;
    unsigned long bmask;
    int unknown20;
} IBSURFACE;

/* A stack of pointers that grows and shrinks by m_grow entries. */
template <class T> class IBStack
{
public:
    T *m_data;
    unsigned m_size;        /* entries allocated */
    unsigned m_count;       /* entries used */
    unsigned m_grow;

    IBStack() { m_data = 0; m_size = 0; m_count = 0; m_grow = 0x19; }
    ~IBStack() { Free(); }
    void Free()
    {
        if (m_data) { delete m_data; m_data = 0; }
        m_size = 0;
        m_count = 0;
    }
    int Shrink();
    int Push(T v);
    int Pop(T &v)
    {
        if (m_count <= 0)
            return -1;
        m_count--;
        v = m_data[m_count];
        if (m_size - m_count > m_grow)
            return Shrink();
        return 0;
    }
};

/* 0x10001230 */
template <class T> int IBStack<T>::Shrink()
{
    T *p = (T *)new char[(m_size - m_grow) * sizeof(T)];
    if (!p)
        return E_OUTOFMEMORY;
    memcpy(p, m_data, m_count * sizeof(T));
    if (m_data) { delete m_data; m_data = 0; }
    m_data = p;
    m_size -= m_grow;
    return 0;
}

/* 0x10001730 */
template <class T> int IBStack<T>::Push(T v)
{
    while (m_count >= m_size)
    {
        T *p = (T *)new char[(m_grow + m_size) * sizeof(T)];
        if (!p)
            return E_OUTOFMEMORY;
        memcpy(p, m_data, m_count * sizeof(T));
        if (m_data) { delete m_data; m_data = 0; }
        m_data = p;
        m_size += m_grow;
    }
    m_data[m_count] = v;
    m_count++;
    return 0;
}

/* A ring queue under a mutex. */
template <class T> class IBQueue
{
public:
    T *m_data;
    unsigned m_size;
    unsigned m_head;        /* the next entry to take */
    unsigned m_tail;        /* the next free entry */
    unsigned m_grow;
    HANDLE m_mutex;

    IBQueue()
    {
        m_data = 0; m_size = 0; m_head = 0; m_tail = 0; m_grow = 0x19;
        m_mutex = CreateMutexA(0, 0, 0);
    }
    ~IBQueue();
    void Empty()
    {
        WaitForSingleObject(m_mutex, INFINITE);
        if (m_data) { delete m_data; m_data = 0; }
        m_size = 0;
        m_head = 0;
        m_tail = 0;
        ReleaseMutex(m_mutex);
    }
    int Grow();
    int Put(const T *e);
    unsigned Count()
    {
        unsigned n;
        WaitForSingleObject(m_mutex, INFINITE);
        if (m_tail == m_head)
            n = 0;
        else if (m_tail > m_head)
            n = m_tail - m_head;
        else
            n = m_size - m_head + m_tail;
        ReleaseMutex(m_mutex);
        return n;
    }
    int Get(T *e)
    {
        int r = S_FALSE;
        WaitForSingleObject(m_mutex, INFINITE);
        if (m_head != m_tail)
        {
            *e = m_data[m_head];
            m_head++;
            if (m_head >= m_size)
                m_head = 0;
            r = S_OK;
        }
        ReleaseMutex(m_mutex);
        return r;
    }
};

/* 0x100017d0 */
template <class T> IBQueue<T>::~IBQueue()
{
    Empty();
    CloseHandle(m_mutex);
}

/* 0x100012a0. RETAIL BUG: when the entries wrap round the end of the
 * buffer, the second copy reads from the queue object itself, not from
 * m_data (docs/RETAIL_BUGS.md). */
template <class T> int IBQueue<T>::Grow()
{
    WaitForSingleObject(m_mutex, INFINITE);
    T *p = (T *)new char[(m_size + m_grow) * sizeof(T)];
    if (!p)
    {
        ReleaseMutex(m_mutex);
        return E_OUTOFMEMORY;
    }
    if (m_data)
    {
        if (m_tail >= m_head)
        {
            memcpy(p, &m_data[m_head], (m_tail - m_head) * sizeof(T));
            m_tail = m_tail - m_head;
        }
        else
        {
            memcpy(p, &m_data[m_head], (m_size - m_head) * sizeof(T));
            memcpy(&p[m_size - m_head], this, m_tail * sizeof(T));
            m_tail = m_tail + (m_size - m_head);
        }
        m_head = 0;
        if (m_data) { delete m_data; m_data = 0; }
    }
    m_data = p;
    m_size = m_size + m_grow;
    ReleaseMutex(m_mutex);
    return 0;
}

/* 0x10001820 */
template <class T> int IBQueue<T>::Put(const T *e)
{
    WaitForSingleObject(m_mutex, INFINITE);
    if (m_size == 0 || m_head == m_tail + 1 || (m_head == 0 && m_tail == m_size - 1))
        Grow();
    m_data[m_tail] = *e;
    m_tail++;
    if (m_tail >= m_size)
        m_tail = 0;
    ReleaseMutex(m_mutex);
    return 0;
}

/* A queued input event of CBrowser's thread. */
typedef struct IBEVENT
{
    int type;           /* 1 mouse, 2 key */
    int a, b, c;
} IBEVENT;

/* The page: its document, its layout and its drawing (CBrowser + 0x10). */
class CHtmlView
{
public:
    CHtmlView();                                                /* 0x100065c0 */
    ~CHtmlView();                                               /* 0x10005b60 */
    void SetViewport(int x, int y, int w, int h);               /* 0x10004df0 */
    int OnKey(int key, int type);                               /* 0x10004a10 */
    int SetLocation(const char *url);                           /* 0x10004fb0 */
    const char *GetTitle();                                     /* 0x10005030 */
    int Render(IBSURFACE *s, void *pixels, RECT *rc);           /* 0x10005180 */
    int GetInvalidRect(RECT *rc, int flags);                    /* 0x10005660 */
    int Invalidate(int all);                                    /* 0x10005770 */
    int GetCookieValue(char *name, char *buf, int size);        /* 0x10005900 */
    int GetMetaValue(char *name, char *buf, int size);          /* 0x10005940 */
    int GetCookieBuffer(char *name, char *buf, int *size);      /* 0x100059f0 */
    void Reset();                                               /* 0x10005a20 */
    void Stop();                                                /* 0x10005e80 */
    int Open(const char *url);                                  /* 0x100066f0 */
    int OnMouse(int x, int y, int type);                        /* 0x10006940 */

    char m_body[0x1328];
};

/* An object that takes the mouse or the keys instead of the page. */
class IBInputHook
{
public:
    virtual void f0();
    virtual void f1();
    virtual void f2();
    virtual void f3();
    virtual void f4();
    virtual int OnMouse(int x, int y, int type);
    virtual int OnKey(int key, int type);
};

/* The browser: the history, the page, the surface and the input thread.
 * 0x1398 bytes (ibrowse.cpp's g_Browser). */
class CBrowser
{
public:
    IBStack<char *> m_history;          /* the addresses, the current last */
    CHtmlView m_view;
    int m_width;
    int m_height;
    IBSURFACE m_surf;
    unsigned long *m_buffer;            /* 32-bit pixels for an 8-bit surface */
    IBInputHook *m_mouseHook;
    IBInputHook *m_keyHook;
    HANDLE m_thread;
    IBQueue<IBEVENT> m_events;
    HANDLE m_event;
    int m_quit;
    int m_unknown1394;

    int GetTitle(char *buf, unsigned *size);                    /* 0x10001000 */
    int Invalidate(int all);                                    /* 0x10001070 */
    int RenderRect(void *pixels, RECT *rc);                     /* 0x10001080 */
    int GetInvalidRect(RECT *rc, int flags);                    /* 0x100010b0 */
    int SetSize(int w, int h, IBSURFACE *s);                    /* 0x100010e0 */
    int OnMouse(int x, int y, int type);                        /* 0x10001160 */
    int OnKey(int key, int type);                               /* 0x100011a0 */
    void SetMouseHook(IBInputHook *h);                          /* 0x100011e0 */
    void SetKeyHook(IBInputHook *h);                            /* 0x100011f0 */
    int GetCookieValue(char *name, char *buf, int size);        /* 0x10001200 */
    int GetMetaValue(char *name, char *buf, int size);          /* 0x10001210 */
    int GetCookieBuffer(char *name, char *buf, int *size);      /* 0x10001220 */
    int Render(void *pixels, void *pal, int palsize);           /* 0x100013a0 */
    void Clear();                                               /* 0x100014c0 */
    void Stop();                                                /* 0x10001520 */
    static unsigned __stdcall ThreadProc(void *p);              /* 0x10001580 */
    CBrowser();                                                 /* 0x100018a0 */
    ~CBrowser();                                                /* 0x10001980 */
    int OpenURL(const char *url);                               /* 0x10001aa0 */
    int PostMouse(int x, int y, int type);                      /* 0x10001b20 */
    int PostKey(int key, int type);                             /* 0x10001b70 */
    void Prev();                                                /* 0x10001bc0 */
    void Next();                                                /* 0x10012710 (empty) */
    void StopAndBack();                                         /* 0x10001c30 */
};

/* A growing array of structures (realloc), grown by m_grow (at least 5). */
template <class T> class IBArray
{
public:
    T *m_data;
    unsigned m_size;
    unsigned m_count;
    unsigned m_grow;

    void Free()
    {
        if (m_data) { free(m_data); m_data = 0; }
        m_size = 0;
        m_count = 0;
    }
    int Add(T e);
};

template <class T> int IBArray<T>::Add(T e)
{
    while (m_count >= m_size)
    {
        if (m_grow < 5)
            m_grow = 5;
        T *p = (T *)realloc(m_data, (m_size + m_grow) * sizeof(T));
        if (!p)
            return E_OUTOFMEMORY;
        m_data = p;
        m_size += m_grow;
    }
    m_data[m_count] = e;
    m_count++;
    return 0;
}

/* The string helpers (new and delete). */
static __forceinline char *ibs_Dup(const char *s)
{
    if (!s)
        return 0;
    char *p = new char[strlen(s) + 1];
    strcpy(p, s);
    return p;
}

/* the length of a string, 0 for none (ib_strlen, inline) */
static __forceinline unsigned ibs_Len(const char *s)
{
    if (!s)
        return 0;
    return strlen(s);
}

/* a + b in a new string; a is deleted */
static __forceinline char *ibs_Cat(char *a, const char *b)
{
    char *p = new char[strlen(a) + strlen(b) + 1];
    strcpy(p, a);
    strcat(p, b);
    if (a)
        delete a;
    return p;
}

/* the page plug-ins (ibdll.cpp) */
typedef int (*IBDLLMSGFN)(void *msg);

struct IBDLLMGR;

typedef struct IBDLL
{
    struct IBDLLMGR *mgr;
    struct IBDLL *prev;
    struct IBDLL *next;
    char *name;
    HMODULE module;
    IBDLLMSGFN fn;
    char namebuf[1];
} IBDLL;

typedef struct IBDLLMGR
{
    HANDLE mutex;
    IBDLL *head;
    IBDLL *tail;
    int count;
    IBDLL *current;
} IBDLLMGR;

/* the first message: the version of the plug-in (0x10000 = 1.0) */
typedef struct IBDLLMSG
{
    int type;
    int *version;
    int unknown[14];
} IBDLLMSG;

IBDLLMGR *ibdll_Create(void);                                   /* 0x100158e0 */
void ibdll_Unload(IBDLLMGR *m);                                 /* 0x100159a0 */
void ibdll_Free(IBDLLMGR *m);                                   /* 0x10015a70 */
IBDLL *ibdll_Get(IBDLLMGR *m, const char *name, int setcurrent); /* 0x10015c50 */
int ibdll_Send(IBDLL *d, void *msg);                            /* 0x10015a20 */
void ib_WriteProfileInt(const char *section, const char *key, int value, const char *file); /* 0x100158a0 */

/* the functions of other source files */
unsigned ib_strlen(const char *s);                              /* 0x1001b2e0 */
void ibdl_StopAll(void);                                        /* 0x10014d10 */
void ib_Quantize(unsigned long *src, void *dst, int w, int h, void *pal, int palsize); /* 0x100188a0 */
int ibrowse_IsAsleep(void);                                     /* 0x100189e0 */
int ibrowse_SetCallbackFn(int which, void (*fn)(void));         /* 0x10018a00 */
void ib_Callback(int which, int arg, int wait);                 /* 0x10018a20 */
int ib_ShellOpen(const char *file);                             /* 0x10018ad0 */
void ib_SetAbort(int abort);                                    /* 0x10018af0 */

/* the shared state of the browser (ibwake.cpp) */
extern HANDLE g_hWakeEvent;             /* 0x10048638 */
extern int g_NoWakeEvent;               /* 0x1004863c */
extern int g_Abort;                     /* 0x10048640 */
extern void (*g_Callbacks[8])(void);    /* 0x1004864c */
extern int g_Sleeping;                  /* 0x1004866c */
extern int g_RenderOff;                 /* 0x10044094 */
extern CBrowser *g_Browser;             /* 0x10048614 */

int ibnovax_Query(const char *name, int *result);               /* 0x10016e80 */
int ibnovax_Init(void);                                         /* 0x10016f70 */
void ibnovax_Shutdown(void);                                    /* 0x10016fb0 */
int ibnovax_Scan(const char *dir);                              /* 0x100170f0 */

#endif
