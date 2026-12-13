/* sysmgr.c -- the system manager of the game ("SysMgr"): the window and
 * its procedure, the multimedia timer, WinMain, and the report of an
 * exception (SYSDUMP.TXT) with the names of the functions from the map
 * file of the executable (.MAP).
 * Reconstructed for dfsrc from dfbhd.exe (0x5679c0..0x56a200); a C object
 * of NovaLogic's C library.
 */

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <locale.h>
#include "nlib.h"
#include "display.h"
#include "dfsrc_crash.h"    /* the debug build only */
#ifdef DFSRC_MODERN
#include "modern.h"
#endif

/* A function of the map file: its name, its address and its object. */
typedef struct MAPENTRY {
    struct MAPENTRY *prev;              /* +0x00 */
    struct MAPENTRY *next;              /* +0x04 */
    struct MAPFILE *map;                /* +0x08 */
    char *name;                         /* +0x0c */
    unsigned int addr;                  /* +0x10 */
    char *obj;                          /* +0x14 */
} MAPENTRY;

/* The map file (the module name and the list of the functions). */
typedef struct MAPFILE {
    char *file;                         /* +0x00 */
    char *module;                       /* +0x04 */
    MAPENTRY *first;                    /* +0x08 */
    MAPENTRY *last;                     /* +0x0c */
    int count;                          /* +0x10 */
} MAPFILE;

/* The statics (in the order of their names). */
static int s_Crashed;                   /* at 0xe9370c, in the filter */
static DWORD s_Esp;                     /* at 0xe93710, the stack of WinMain */
static char *s_MapData;                 /* at 0xe93714, the text of the map file */
static void (*s_MapNotify)(int done);   /* at 0xe93718 */
static char s_None[4];                  /* at 0xe9371c */

/* 0x5679c0: loads a text file (with a 0 at its end). */
char *map_LoadText(char *name, int *size)
{
    HFILE f;
    int len;
    char *buf;
    int n;

    f = _lopen(name, OF_READ);
    if (f == HFILE_ERROR)
        return 0;
    len = _llseek(f, 0, FILE_END);
    if (len == HFILE_ERROR) {
        _lclose(f);
        return 0;
    }
    n = _llseek(f, 0, FILE_BEGIN);
    if (n == HFILE_ERROR) {
        _lclose(f);
        return 0;
    }
    buf = malloc(len + 1);
    if (!buf) {
        _lclose(f);
        return 0;
    }
    n = _hread(f, buf, len);
    if (n != len) {
        free(buf);
        _lclose(f);
        return 0;
    }
    buf[n] = 0;
    _lclose(f);
    if (size)
        *size = len;
    return buf;
}

/* The body of str_Set, for the call sites where retail has it inline.
 * VC6 with the source of this file expands str_Set at all call sites
 * (the inline budget); retail does not. */
static __inline int str_SetInline(char **p, char *s)
{
    char *n;

    if (!p)
        return -1;
    if (*p && s && strlen(*p) == strlen(s)) {
        strcpy(*p, s);
        return 0;
    }
    if (s) {
        n = malloc(strlen(s) + 1);
        if (!n)
            return -1;
        strcpy(n, s);
    } else
        n = 0;
    if (*p)
        free(*p);
    *p = n;
    return 0;
}

#pragma auto_inline(off)
/* 0x567a80: sets a string of the heap to a copy of s (0 frees it). */
int str_Set(char **p, char *s)
{
    return str_SetInline(p, s);
}
#pragma auto_inline(on)

/* Retail does not expand these two functions inline. */
#pragma auto_inline(off)
/* 0x567b50: copies the line at src to dst (at most max - 1 characters);
 * *next is the line after it. */
int str_ReadLine(char *src, char **next, char *dst, int max)
{
    char *p;
    int n;
    char c;

    if (!src)
        return -1;
    if (!dst)
        return -1;
    if (max < 1)
        return -1;
    p = src;
    if (!*src) {
        if (next)
            *next = src;
        return -1;
    }
    n = 0;
    while (1) {
        int left = max;
        if (left <= 1)
            break;
        c = *p;
        if (!c || c == '\n')
            break;
        if (c == '\r') {
            if (p[1] == '\n')
                n++;
            break;
        }
        *dst++ = c;
        p++;
        n++;
        max--;
    }
    *dst = 0;
    if (next)
        *next = src + n + 1;
    return n;
}

/* 0x567be0: splits a line into its words (a word in quotes can have
 * spaces); the words are copied to out, argv points to them. */
int str_Split(char *s, char *out, char **argv)
{
    int quote;
    int n;
    int word;

    if (!s)
        return 0;
    if (!out)
        return 0;
    if (!argv)
        return 0;
    quote = 0;
    n = 0;
    word = 0;
    while (*s) {
        if (*s == ' ' && !quote) {
            if (word) {
                *out++ = 0;
                word = 0;
            }
        } else {
            if (!word) {
                n++;
                *argv++ = out;
                word = 1;
            }
            if (*s == '"')
                quote = !quote;
            else if (*s == '\\')
                *out++ = *s;
            else
                *out++ = *s;
        }
        s++;
    }
    if (word)
        *out = 0;
    return n;
}

/* The exit from the loop is `return v`, not `break`: then VC6 pushes ebx
 * (the constant 1 of the ctype tests) at the entry, as retail does (the
 * same as sysinfo.cpp HexNumber). The read of the character as a short
 * gives retail's loads of *s from memory. */
#pragma auto_inline(on)

/* 0x567c70: the value of a hexadecimal number. */
unsigned int str_Hex(char *s)
{
    unsigned int v;

    v = 0;
    if (!(*(short *)s & 0xff))
        return 0;
    do {
        if (!isdigit(*s) && !(*s >= 'A' && *s <= 'F') && !(*s >= 'a' && *s <= 'f'))
            return v;
        if (isdigit(*s))
            v = v * 16 + *s - '0';
        else if (isupper(*s))
            v = v * 16 + *s - 'A' + 10;
        else
            v = v * 16 + *s - 'a' + 10;

        s++;
    } while ((*(short *)s & 0xff));
    return v;
}

/* Two strings are the same (the case is ignored). */
static __inline int str_Same(char *a, char *b)
{
    if (!a || !b)
        return 0;
    while (*a && *b) {
        if (toupper(*a) != toupper(*b))
            break;
        a++;
        b++;
    }
    if (!*a && !*b)
        return 1;
    return 0;
}

/* The first sub in s. */
static __inline char *str_Find(char *s, char *sub)
{
    char *a, *b;

    if (!s || !sub)
        return 0;
    while (*s) {
        a = s;
        b = sub;
        while (*a && *b && *a == *b) {
            a++;
            b++;
        }
        if (!*b)
            return s;
        s++;
    }
    return 0;
}

int map_SetFile(MAPFILE *map, char *s);
int map_SetModule(MAPFILE *map, char *s);
MAPENTRY *map_Add(MAPFILE *map, char *name, unsigned int addr, char *obj);
void map_Remove(MAPENTRY *e);
int entry_SetName(MAPENTRY *e, char *s);
int entry_SetObj(MAPENTRY *e, char *s);

/* Unlinks the entry and frees it. */
static __inline void entry_Free(MAPENTRY *e)
{
    MAPFILE *map = e->map;

    if (e->prev)
        e->prev->next = e->next;
    else
        map->first = e->next;
    if (e->next)
        e->next->prev = e->prev;
    else
        map->last = e->prev;
    map->count--;
    entry_SetName(e, 0);
    e->addr = 0;
    entry_SetObj(e, 0);
    free(e);
}

/* Unlinks the entry and frees it (as map_Remove, without the test). */
static __inline void entry_Drop(MAPENTRY *e)
{
    MAPFILE *map = e->map;

    if (e->prev)
        e->prev->next = e->next;
    else
        map->first = e->next;
    if (e->next)
        e->next->prev = e->prev;
    else
        map->last = e->prev;
    map->count--;
    str_Set(&e->name, 0);
    e->addr = 0;
    str_Set(&e->obj, 0);
    free(e);
}

/* near (1076 / 1059 bytes): in the loop retail keeps n in ebp and the map
 * in its stack slot; ours keeps the map in ebp. Thus the two calls of
 * map_Add push in two orders in retail and ours merges their ends. Retail
 * has no test of p + 1 in the second str_Find. Tried: an inline function
 * for the creation of the map (the start then is not retail's). */
/* 0x567d60: reads the map file of the executable (its text): the module
 * name and the public functions after the line "Address". */
MAPFILE *map_Load(char *file, char *text)
{
    MAPFILE *map;
    char *next;
    int started;
    int n;
    char *p, *q;
    unsigned int addr;
    char *argv[100];
    char line[2048];
    char buf[1024];

    if (!file)
        return 0;
    map = malloc(sizeof(MAPFILE));
    if (!map)
        return 0;
    memset(map, 0, sizeof(MAPFILE));
    map->file = 0;
    map->first = 0;
    map->last = 0;
    map->count = 0;
    if (str_Set(&map->file, file) < 0) {
        while (map->last)
            entry_Free(map->last);
        map_SetFile(map, 0);
        map_SetModule(map, 0);
        free(map);
        return 0;
    }
    if (str_SetInline(&map->module, s_None) < 0) {
        while (map->last)
            map_Remove(map->last);
        str_Set(&map->file, 0);
        str_Set(&map->module, 0);
        free(map);
        return 0;
    }
    if (!text)
        return map;
    started = 0;
    next = text;
    if (str_ReadLine(text, &next, line, sizeof(line) - 1) < 0)
        return map;
    do {
        if (line[0] && (n = str_Split(line, buf, argv)) > 0) {
            if (n == 1)
                str_Set(&map->module, argv[0]);
            else if (n > 1 && str_Same(argv[0], "Address"))
                started = 1;
            else if (n >= 4 && started) {
                p = str_Find(argv[0], ":");
                if (p) {
                    while ((q = str_Find(p + 1, ":")) != 0)
                        p = q;
                }
                if (p) {
                    if (n == 4) {
                        addr = str_Hex(argv[2]);
                        map_Add(map, argv[1], addr, argv[3]);
                    } else if (n == 5) {
                        addr = str_Hex(argv[2]);
                        map_Add(map, argv[1], addr, argv[4]);
                    }
                }
            }
        }
    } while (str_ReadLine(next, &next, line, sizeof(line) - 1) >= 0);
    return map;
}

/* Retail does not expand these two functions inline. */
#pragma auto_inline(off)
/* 0x5681a0 */
int map_SetFile(MAPFILE *map, char *s)
{
    if (!map)
        return -1;
    if (str_SetInline(&map->file, s) < 0)
        return -1;
    return 0;
}

/* 0x568260 */
int map_SetModule(MAPFILE *map, char *s)
{
    if (!map)
        return -1;
    if (str_SetInline(&map->module, s) < 0)
        return -1;
    return 0;
}

#pragma auto_inline(on)

/* near (487 / 480 bytes, 191 / 190 instructions): retail keeps the map in
 * ebp, &e->name (then &e->obj) in esi and the name in its parameter slot,
 * and uses esi again for str_Set(p, 0) in the unlink block; ours keeps the
 * name in ebp and computes the address again. Tried: a local char **p for
 * the two addresses (no change); the unlink block as a macro. */
/* 0x568330: adds a function to the end of the list. */
MAPENTRY *map_Add(MAPFILE *map, char *name, unsigned int addr, char *obj)
{
    MAPENTRY *e;

    if (!map || !name || !obj)
        return 0;
    e = malloc(sizeof(MAPENTRY));
    if (!e)
        return 0;
    memset(e, 0, sizeof(MAPENTRY));
    e->name = 0;
    e->addr = 0;
    e->obj = 0;
    e->prev = map->last;
    e->next = 0;
    e->map = map;
    if (e->prev)
        e->prev->next = e;
    else
        map->first = e;
    if (e->next)
        e->next->prev = e;
    else
        map->last = e;
    map->count++;
    if (str_SetInline(&e->name, name) < 0) {
        entry_Drop(e);
        return 0;
    }
    e->addr = addr;
    if (str_Set(&e->obj, obj) < 0) {
        entry_Drop(e);
        return 0;
    }
    return e;
}

/* Retail does not expand this function inline. */
#pragma auto_inline(off)
/* 0x568520: removes the function from its list. */
void map_Remove(MAPENTRY *e)
{
    MAPFILE *map;

    if (!e)
        return;
    map = e->map;
    if (e->prev)
        e->prev->next = e->next;
    else
        map->first = e->next;
    if (e->next)
        e->next->prev = e->prev;
    else
        map->last = e->prev;
    map->count--;
    str_SetInline(&e->name, 0);
    e->addr = 0;
    str_SetInline(&e->obj, 0);
    free(e);
}

#pragma auto_inline(on)

/* Retail does not expand these two functions inline. */
#pragma auto_inline(off)
/* 0x5685b0 */
int entry_SetName(MAPENTRY *e, char *s)
{
    if (!e)
        return -1;
    if (str_SetInline(&e->name, s) < 0)
        return -1;
    return 0;
}

/* 0x568680 */
int entry_SetObj(MAPENTRY *e, char *s)
{
    if (!e)
        return -1;
    if (str_SetInline(&e->obj, s) < 0)
        return -1;
    return 0;
}

#pragma auto_inline(on)

/* The window and its messages. */

/* A handler of a message of the game (WM_USER + 1..0x7fff). */
typedef struct MSGHANDLER {
    struct MSGHANDLER *prev;
    struct MSGHANDLER *next;            /* +0x04 */
    UINT msg;                           /* +0x08 */
    LRESULT (*func)(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam); /* +0x0c */
} MSGHANDLER;

static MSGHANDLER *s_Queue;             /* at 0xe93720 */

SYSINFO g_Sys;
SYSTIMER g_Timer;
int g_AppActive = 1;                                               /* at 0x655d7c */
int g_TraceStack = 1;                                              /* at 0x655d80 */
char g_ErrorMsg[512] = "---";                                      /* at 0x655d84 */
int g_MinimizeOnSwitch = 1;                                        /* at 0x655f84 */

int sys_Idle(void);                     /* at 0x44dbe0, a "return 0" that the link folded */

/* 0x568750 */
void sys_SetOnDestroy(void (*func)(void))
{
    g_Sys.onDestroy = func;
}

/* 0x568760 */
void sys_SetOnCrash(void (*func)(void))
{
    g_Sys.onCrash = func;
}

/* 0x568770 */
void sys_SetOnExit(void (*func)(void))
{
    g_Sys.onExit = func;
}

/* near: registers (retail keeps wParam in ebx) and the merged tails. */
/* 0x568780: the procedure of the window. */
LRESULT CALLBACK sys_WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    LRESULT r;
    MSGHANDLER *h;

    if (g_Sys.wndHook && (r = g_Sys.wndHook(hwnd, msg, wParam, lParam)) != 0)
        return r;
#ifdef DFSRC_MODERN
    if (msg == 0x00ff)                  /* WM_INPUT (rawmouse.c), then DefWindowProc */
        rawmouse_Message(hwnd, msg, wParam, lParam);
#endif
    switch (msg) {
    case WM_DESTROY:
        snd_Shutdown();
        if (g_Timer.on) {
            timeEndPeriod(g_Timer.res);
            timeKillEvent(g_Timer.id);
            g_Timer.on = 0;
        }
        if (g_Sys.onDestroy)
            g_Sys.onDestroy();
        g_Sys.quit = 1;
        mouse_FreeHandlers();
        PostQuitMessage(0);
        g_Sys.hWnd = 0;
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_CLOSE:
        g_MinimizeOnSwitch = 0;
        DestroyWindow(hwnd);
        return 0;
    case WM_NCLBUTTONDOWN:
        g_Mouse.buttons |= 1;
        mouse_Event(g_Mouse.buttons, lParam, msg, 0);
        break;
    case WM_NCRBUTTONDOWN:
        g_Mouse.buttons |= 2;
        mouse_Event(g_Mouse.buttons, lParam, msg, 0);
        break;
    case WM_NCMBUTTONDOWN:
        g_Mouse.buttons |= 0x10;
        mouse_Event(g_Mouse.buttons, lParam, msg, 0);
        break;
    case WM_NCLBUTTONUP:
        g_Mouse.buttons &= ~1;
        mouse_Event(g_Mouse.buttons, lParam, msg, 0);
        break;
    case WM_NCRBUTTONUP:
        g_Mouse.buttons &= ~2;
        mouse_Event(g_Mouse.buttons, lParam, msg, 0);
        break;
    case WM_NCMBUTTONUP:
        g_Mouse.buttons &= ~0x10;
        mouse_Event(g_Mouse.buttons, lParam, msg, 0);
        break;
    case WM_KILLFOCUS:
        key_Clear();
        g_Sys.active = 0;
        if (g_Sys.onKillFocus)
            g_Sys.onKillFocus();
        return 0;
    case WM_SETFOCUS:
        key_Clear();
        g_Sys.active = 1;
        if (g_Sys.capture && !g_Sys.captured)
            sys_Capture();
        if (g_Sys.onSetFocus)
            g_Sys.onSetFocus();
        return 0;
    case WM_ACTIVATE:
        if (!wParam)
            ff_Pause(1);
        else
            ff_Pause(0);
        return 0;
    case WM_ACTIVATEAPP:
        if (wParam) {
            if (!g_Sys.windowed)
                SendMessage(hwnd, WM_SYSCOMMAND, SC_RESTORE, 0);
            g_AppActive = 1;
            dsnd_Restore();
        } else {
            if (!g_Sys.windowed && g_MinimizeOnSwitch)
                SendMessage(hwnd, WM_SYSCOMMAND, SC_MINIMIZE, 0);
            g_AppActive = 0;
            dsnd_Suspend();
        }
        return 0;
    case WM_KEYDOWN:
        key_Down(wParam, lParam);
        return 0;
    case WM_KEYUP:
        key_Up(wParam, lParam);
        return 0;
    case WM_CHAR:
        key_Char(wParam);
        return 0;
    case WM_SYSKEYDOWN:
        key_Down(wParam, lParam);
        break;
    case WM_SYSKEYUP:
        key_Up(wParam, lParam);
        break;
    case WM_SYSCOMMAND:
        switch (wParam & 0xfff0) {
        case SC_KEYMENU:
            return 0;
        case SC_MINIMIZE:
            if (g_Sys.noMinimize)
                return 0;
            break;
        case SC_NEXTWINDOW:
        case SC_PREVWINDOW:
            if (g_Sys.noTaskSwitch)
                return 0;
            break;
        case SC_TASKLIST:
            if (g_Sys.noTaskSwitch)
                return 0;
            break;
        case SC_SCREENSAVE:
            if (g_Sys.noScreenSave)
                return 0;
            break;
        }
        break;
    case WM_COMMAND:
        return 0;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
#ifdef DFSRC_MODERN
        /* the pixels of the back buffer (a borderless window can be
         * larger than it: display.cpp) */
        lParam = display_MapMouse(lParam);
#endif
        mouse_Event(wParam, lParam, msg, 1);
        return 0;
    case 0x20a:                         /* WM_MOUSEWHEEL */
        mouse_Event(wParam, lParam, 0x20a, 0);
        return 0;
    case WM_CAPTURECHANGED:
        g_Sys.captured = 0;
        return 0;
    case WM_USER:
        if (wParam) {
            ((void (*)(LPARAM))wParam)(lParam);
            return 0;
        }
        if (g_Sys.userHook && g_Sys.userHook(0, lParam, &lParam))
            return lParam;
        return 0;
    default:
        if (msg >= WM_USER + 1 && msg <= 0x7fff && s_Queue) {
            for (h = s_Queue; h; h = h->next)
                if (h->msg == msg)
                    break;
            if (h)
                return h->func(hwnd, msg, wParam, lParam);
        }
        break;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

/* 0x568de0: sets the hook of the messages (it returns the old one). */
WNDHOOK sys_SetWndHook(WNDHOOK hook)
{
    WNDHOOK old = g_Sys.wndHook;

    g_Sys.wndHook = hook;
    return old;
}

/* 0x568df0: makes the window (640x480 client area, in the middle of the
 * desktop). */
int sys_CreateWindow(HINSTANCE hInst, int nCmdShow)
{
    RECT r;
    RECT wr;
    char title[128];
    HWND desk;

#ifdef DFSRC_MODERN
    /* retail sets the title only when both are set (RETAIL_BUGS.md) */
    _snprintf(title, sizeof(title) - 1, "%s %s", g_Sys.title ? g_Sys.title : "",
              g_Sys.version ? g_Sys.version : "");
    title[sizeof(title) - 1] = 0;
#else
    if (g_Sys.title && g_Sys.version)
        sprintf(title, "%s %s", g_Sys.title, g_Sys.version);
#endif
    desk = GetDesktopWindow();
    GetWindowRect(desk, &r);
    r.left = ((r.right - r.left) >> 1) - 320;
    r.top = ((r.bottom - r.top) >> 1) - 240;
    g_Sys.hInst = hInst;
    wr.left = 0;
    wr.top = 0;
    wr.right = 639;
    wr.bottom = 479;
    AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW, FALSE);
    g_Sys.hWnd = CreateWindowEx(0, "NLGAMECLASS", title, g_Sys.style,
                                r.left + wr.left, r.top + wr.top,
                                wr.right - wr.left, wr.bottom - wr.top,
                                0, 0, hInst, 0);
    GetWindowRect(g_Sys.hWnd, &r);
    g_Sys.winLeft = r.left;
    g_Sys.winRight = r.right;
    g_Sys.winTop = r.top;
    g_Sys.winBottom = r.bottom;
    if (!g_Sys.hWnd)
        return 0;
    SetForegroundWindow(g_Sys.hWnd);
    ShowWindow(g_Sys.hWnd, nCmdShow);
    UpdateWindow(g_Sys.hWnd);
    return 1;
}

/* 0x568f60: the multimedia timer (each g_Sys.timerRate ms). */
void CALLBACK sys_TimerProc(UINT id, UINT msg, DWORD user, DWORD dw1, DWORD dw2)
{
    if (g_Sys.active || g_Sys.timerAlways) {
        g_Timer.ticks += g_Timer.step;
        dsound_Update();
#ifdef DFSRC_NOASM
        {
            /* (the 64-bit time and step with their high halves first) */
            unsigned int *t = (unsigned int *)&g_Timer.time, *s = (unsigned int *)&g_Timer.timeStep;
            uint64_t v = (((uint64_t)t[0] << 32) | t[1]) + (((uint64_t)s[0] << 32) | s[1]);

            t[0] = (unsigned int)(v >> 32);
            t[1] = (unsigned int)v;
        }
#else
        __asm {
            mov eax, dword ptr [g_Timer + 0x14]
            mov ebx, dword ptr [g_Timer + 0x10]
            add eax, dword ptr [g_Timer + 0x1c]
            adc ebx, dword ptr [g_Timer + 0x18]
            mov dword ptr [g_Timer + 0x14], eax
            mov dword ptr [g_Timer + 0x10], ebx
        }
#endif
    }
}

#pragma auto_inline(off)
/* 0x568fc0: gives the messages of the queue to the window. */
void sys_Pump(void)
{
    MSG msg;

    while (PeekMessage(&msg, 0, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT)
            return;
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    sys_Idle();
}
#pragma auto_inline(on)

/* 0x569020: a fatal error: the memory dump and the exit. */
void sys_Exit(void)
{
    mem_DumpMain("_audovr.txt");
    DestroyWindow(g_Sys.hWnd);
    exit(-1);
}

/* 0x569040 */
void sys_SetDumpFile(char *name)
{
    g_Sys.dumpFile = name;
}

/* 0x569050 */
void sys_SetDump(int on)
{
    g_Sys.dumpOn = on;
}

/* The function of the map that has addr (the nearest one before it). */
static __inline MAPENTRY *map_Lookup(MAPFILE *map, unsigned int addr)
{
    MAPENTRY *e, *best;
    unsigned int d, bestd;

    best = 0;
    if (map) {
        for (e = map->first; e; e = e->next) {
            if (addr >= e->addr) {
                d = addr - e->addr;
                if (!best || (int)d < (int)bestd) {
                    best = e;
                    bestd = d;
                }
            }
        }
    }
    return best;
}

/* The name of the map file: the name of the executable (from the command
 * line) with ".MAP", in capitals. */
static __inline void sys_MapName(char *out)
{
    char *p;
    char buf[520];

    if (!out)
        return;
#ifdef DFSRC_MODERN
    /* the name of the executable, without its extension. Retail copies the
     * command line (without a limit) and cuts it at the first ".", also
     * in a directory name (RETAIL_BUGS.md). */
    {
        char *s;

        buf[0] = 0;
        GetModuleFileName(0, buf, 500);
        buf[500] = 0;
        p = strrchr(buf, '.');
        s = strrchr(buf, '\\');
        if (p && (!s || p > s))
            *p = 0;
    }
#else
    p = GetCommandLine();
    if (*p == '"')
        p++;
    strcpy(buf, p);
    p = strstr(buf, ".");
    if (p)
        *p = 0;
#endif
    strcat(buf, ".MAP");
    for (p = buf; p && *p; p++)
        if (isupper(*p))
            *p = tolower(*p);
    strcpy(out, buf);
}

/* near (1120 / 1048 bytes): the frame of retail is 0x484 (ours 0x464): the
 * name is at -0x21c, five locals are below it and the buffer of the map
 * name is at -0x440, with 0x44 bytes more below it. Retail reads *p again
 * for each use in the loop of the map name; ours keeps it in al. The
 * inlined map_Lookup has other registers. */
/* 0x569060: the stack with the names of the functions (from the map file
 * that has the name of the executable). */
void sys_DumpStack(FILE *f, DWORD *stack, int count, DWORD eip)
{
    MAPFILE *map;
    MAPENTRY *e;
    char *text;
    int size;
    int i;
    int stop;
    DWORD v;
    char name[512];

    sys_MapName(name);
    if (s_MapData) {
        if (s_MapNotify)
            s_MapNotify(0);
        map = map_Load(name, s_MapData);
        if (s_MapNotify)
            s_MapNotify(1);
        if (!map)
            return;
    } else {
        text = map_LoadText(name, &size);
        if (!text)
            return;
        map = map_Load(name, text);
        if (!map) {
            free(text);
            return;
        }
        free(text);
    }
    e = map_Lookup(map, eip);
    if (e && eip - e->addr < 0x4000)
        fprintf(f, "EIP = $%8.8lx : $%8.8lx %s (%s) (%ld bytes [$%lx])\n",
                eip, e->addr, e->name, e->obj, eip - e->addr, eip - e->addr);
    else
        fprintf(f, "EIP = $%8.8lx :\n", eip);
    fprintf(f, "\n");
    fprintf(f, "Stack:\n");
    stop = 0;
    for (i = 0; !stop && i < count; i++) {
        __try {
            v = *stack++;
            e = map_Lookup(map, v);
            if (e && v - e->addr < 0x4000)
                fprintf(f, "$%8.8lx : $%8.8lx %s (%s) (%ld bytes [$%lx])\n",
                        v, e->addr, e->name, e->obj, v - e->addr, v - e->addr);
            else
                fprintf(f, "$%8.8lx :\n", v);
        } __except (1) {
            fprintf(f, "\nSTACK ERROR\n");
            stop = 1;
        }
    }
    if (map) {
        while (map->last)
            entry_Drop(map->last);
        str_Set(&map->file, 0);
        str_SetInline(&map->module, 0);
        free(map);
    }
}

/* 0x5694c0: writes the report of an exception (SYSDUMP.TXT): the
 * exception, the registers, the code bytes, the stack. */
void sys_DumpException(EXCEPTION_POINTERS *info, char *file)
{
    /* The names of the locals set the order of their stack slots (in
     * this function with __try, also the order of the arrays): these
     * names give retail's order, the order of the declarations. */
    unsigned char *v1;                          /* the code bytes */
    DWORD *v2;                                  /* the stack */
    unsigned int v3;                            /* the count of stack words */
    char v4[128];                               /* the exception text */
    FILE *v5;                                   /* the dump file */
    int v6;                                     /* a read failed */
    SYSTEMTIME v7;                              /* the time */
    unsigned int v8;
    unsigned int v9;

    if (!file)
        file = "SYSDUMP.TXT";
    v5 = fopen(file, "w+");
    if (!v5) {
        MessageBox(g_Sys.hWnd, "System Dump file could not be opened.",
                   "SysMgr sys_DumpException", MB_OK);
        return;
    }
    GetSystemTime(&v7);
    switch (info->ExceptionRecord->ExceptionCode) {
    case EXCEPTION_BREAKPOINT:
        strcpy(v4, "a breakpoint");
        break;
    case EXCEPTION_DATATYPE_MISALIGNMENT:
        strcpy(v4, "a datatype misalignment");
        break;
    case EXCEPTION_SINGLE_STEP:
        strcpy(v4, "a single step");
        break;
    case EXCEPTION_IN_PAGE_ERROR:
        strcpy(v4, "an in page error");
        break;
    case EXCEPTION_ACCESS_VIOLATION:
        strcpy(v4, "an access violation");
        break;
    case EXCEPTION_ILLEGAL_INSTRUCTION:
        strcpy(v4, "an illegal instruction");
        break;
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:
        strcpy(v4, "an array bounds exceeded");
        break;
    case EXCEPTION_FLT_DENORMAL_OPERAND:
        strcpy(v4, "a denormal float operand");
        break;
    case EXCEPTION_INVALID_DISPOSITION:
#ifdef DFSRC_MODERN
        strcpy(v4, "an invalid disposition");
#else
        strcpy(v4, "an invalid dispostion");
#endif
        break;
    case EXCEPTION_NONCONTINUABLE_EXCEPTION:
        strcpy(v4, "a noncontinuable");
        break;
    case EXCEPTION_FLT_DIVIDE_BY_ZERO:
        strcpy(v4, "a floating-point divide by zero");
        break;
    case EXCEPTION_FLT_INEXACT_RESULT:
        strcpy(v4, "a floating-point inexact result");
        break;
    case EXCEPTION_FLT_INVALID_OPERATION:
        strcpy(v4, "a floating-point invalid operation");
        break;
    case EXCEPTION_FLT_OVERFLOW:
        strcpy(v4, "a floating-point overflow");
        break;
    case EXCEPTION_FLT_STACK_CHECK:
        strcpy(v4, "a floating-point stack check");
        break;
    case EXCEPTION_FLT_UNDERFLOW:
        strcpy(v4, "a floating-point underflow");
        break;
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
        strcpy(v4, "an integer divide by zero");
        break;
    case EXCEPTION_INT_OVERFLOW:
        strcpy(v4, "an integer overflow");
        break;
    case EXCEPTION_PRIV_INSTRUCTION:
        strcpy(v4, "a priv instruction");
        break;
    case EXCEPTION_STACK_OVERFLOW:
        strcpy(v4, "a stack overflow");
        break;
    default:
        sprintf(v4, "an unknown exception: (%08xh)", info->ExceptionRecord->ExceptionCode);
        break;
    }
    fprintf(v5, "Context dump of %s (%s) on %u/%u/%u \n", g_Sys.title, g_Sys.version,
            v7.wMonth, v7.wDay, v7.wYear);
    fprintf(v5, "Use map file %s.map \n\n", g_Sys.mapName);
    fprintf(v5, "This program has caused %s exception at %08xh\n", v4,
            info->ExceptionRecord->ExceptionAddress);
    if (info->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION)
        fprintf(v5, "Attempting to %s from %08xh\n\n",
                !info->ExceptionRecord->ExceptionInformation[0] ? "read" : "write",
                info->ExceptionRecord->ExceptionInformation[1]);
    else
        fprintf(v5, "\n");
    fprintf(v5, "EAX: %08lxh\tEBX:%08lxh\n", info->ContextRecord->Eax, info->ContextRecord->Ebx);
    fprintf(v5, "ECX: %08lxh\tEDX:%08lxh\n", info->ContextRecord->Ecx, info->ContextRecord->Edx);
    fprintf(v5, "ESI: %08lxh\tEDI:%08lxh\n\n", info->ContextRecord->Esi, info->ContextRecord->Edi);
    fprintf(v5, "EBP: %08lxh\tESP:%08lxh\n", info->ContextRecord->Ebp, info->ContextRecord->Esp);
    fprintf(v5, "EIP: %08lxh\tEFlags:%08lxh\n", info->ContextRecord->Eip, info->ContextRecord->EFlags);
    fprintf(v5, "SegCS: %08lxh\nSegSs: %08lxh\n\n", info->ContextRecord->SegCs, info->ContextRecord->SegSs);
    fprintf(v5, "Message = \"%s\"\n\n", g_ErrorMsg);
    v3 = (s_Esp - info->ContextRecord->Esp) >> 2;
    v1 = (unsigned char *)info->ContextRecord->Eip - 0x80;
    fprintf(v5, "Code bytes before EIP:\n");
    v6 = 0;
    for (v8 = 1; !v6 && v8 <= 0x80; v8++) {
        __try {
            if (!(v8 & 0xf))
                fprintf(v5, "%02x\n", *v1++);
            else
                fprintf(v5, "%02x ", *v1++);
        } __except (1) {
            fprintf(v5, "<IP ERROR>");
            v6 = 1;
        }
    }
    fprintf(v5, "\n");
    v1 = (unsigned char *)info->ContextRecord->Eip;
    fprintf(v5, "Code bytes at EIP:\n");
    v6 = 0;
    for (v8 = 1; !v6 && v8 <= 0x80; v8++) {
        __try {
            if (!(v8 & 0xf))
                fprintf(v5, "%02x\n", *v1++);
            else
                fprintf(v5, "%02x ", *v1++);
        } __except (1) {
            fprintf(v5, "<IP ERROR>");
            v6 = 1;
        }
    }
    fprintf(v5, "\n\n");
    v2 = (DWORD *)info->ContextRecord->Esp;
    fprintf(v5, "Stack:");
    for (v8 = 0, v9 = 0; v8 < v3; v8++, v9++) {
        if (!(v9 & 7))
            fprintf(v5, "\n");
        __try {
            fprintf(v5, "%08lx ", *v2++);
        } __except (fprintf(v5, "\nSTACK ERROR\n"), 1) {
            break;
        }
    }
    fprintf(v5, "\n\n");
    if (g_TraceStack) {
        __try {
            sys_DumpStack(v5, (DWORD *)info->ContextRecord->Esp, v3, info->ContextRecord->Eip);
        } __except (fprintf(v5, "\nTRACE STACK ERROR\n"), 1) {
        }
        fprintf(v5, "\n\n");
    }
    fclose(v5);
}

/* 0x569e40: captures the mouse. */
void sys_Capture(void)
{
    g_Sys.capture = 1;
    g_Sys.captured = 1;
    SetCapture(g_Sys.hWnd);
}

/* The filter of the exceptions of the game: the report, then the exit. */
static __inline int sys_Filter(EXCEPTION_POINTERS *info)
{
    int unused[1];  /* not used: retail's frame has these 4 bytes (WinMain) */

    if (s_Crashed)
        return 0;
    s_Crashed = 1;
    if (info && g_Sys.dumpOn && g_Sys.dumpFile)
        sys_DumpException(info, g_Sys.dumpFile);
    if (g_Sys.waitOnCrash) {
        key_Flush();
        while (!key_Any()) {
            sys_Pump();
            MessageBeep(-1);
        }
    }
    input_ShowCursor();
    if (g_Timer.on) {
        timeEndPeriod(g_Timer.res);
        timeKillEvent(g_Timer.id);
        g_Timer.on = 0;
    }
    if (g_Sys.onCrash)
        g_Sys.onCrash();
    return 0;
}


/* Starts the multimedia timer (each g_Sys.timerRate ms). */
static __inline void sys_StartTimer(void)
{
    TIMECAPS caps;

    timeGetDevCaps(&caps, sizeof(caps));
    g_Timer.res = min(max(caps.wPeriodMin, 1), caps.wPeriodMax);
    timeBeginPeriod(g_Timer.res);
    if (g_Sys.timerRate) {
        g_Timer.id = timeSetEvent(g_Sys.timerRate, 0, sys_TimerProc, g_Timer.start, TIME_PERIODIC);
#ifdef DFSRC_NOASM
        {
            unsigned int *t = (unsigned int *)&g_Timer.time, *s = (unsigned int *)&g_Timer.timeStep;
            unsigned int q = (unsigned int)(int)((int64_t)0x78000000 * g_Sys.timerRate / 1000);

            s[0] = q >> 24;
            s[1] = q << 8;
            t[0] = 0;
            t[1] = 0;
        }
#else
        __asm {
            mov eax, 0x78000000
            imul g_Sys.timerRate
            mov ebx, 1000
            idiv ebx
            mov edx, eax
            shr edx, 24
            shl eax, 8
            mov dword ptr [g_Timer + 0x1c], eax
            mov dword ptr [g_Timer + 0x18], edx
            mov dword ptr [g_Timer + 0x10], 0
            mov dword ptr [g_Timer + 0x14], 0
        }
#endif
    } else
        g_Timer.id = timeSetEvent(25, 0, sys_TimerProc, g_Timer.start, TIME_PERIODIC);
    g_Timer.on = 1;
}

/* 0x569e60 */
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    MSG msg;

#ifdef DFSRC_NOASM
    s_Esp = (DWORD)(uintptr_t)__builtin_frame_address(0);
#else
    __asm mov s_Esp, esp
#endif
    DFSRC_INSTALL_CRASH_HANDLER();
    memset(&g_Sys, 0, sizeof(g_Sys));
    g_Sys.memSize = 0xf00000;
    g_Sys.tempMemSize = 0x100000;
    g_Sys.sysMemSize = 0x100000;
    g_Sys.style = WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    g_Sys.wc.hInstance = hInstance;
    g_Sys.wc.style = 0;
    g_Sys.wc.lpfnWndProc = sys_WndProc;
    g_Sys.wc.cbClsExtra = 0;
    g_Sys.wc.cbWndExtra = 0;
    g_Sys.wc.hIcon = LoadIcon(hInstance, IDI_APPLICATION);
    g_Sys.wc.hCursor = LoadCursor(0, IDC_ARROW);
    g_Sys.wc.hbrBackground = GetStockObject(BLACK_BRUSH);
    g_Sys.wc.lpszMenuName = 0;
    g_Sys.wc.lpszClassName = "NLGAMECLASS";
    if (GameInit()) {
    RegisterClass(&g_Sys.wc);
    if (sys_CreateWindow(hInstance, nCmdShow)) {
    memset(&g_Timer, 0, sizeof(g_Timer));
    g_Sys.active = 1;
    g_Timer.step = 1;
    mouse_Init();
#ifdef DFSRC_MODERN
    rawmouse_Init(g_Sys.hWnd);
#endif
    g_Timer.start = timeGetTime();
    setlocale(LC_ALL, ".ACP");
    setlocale(LC_NUMERIC, "C");
    g_Sys.dumpFile = 0;
    g_Sys.unknown6c = 0x40;
    g_Sys.dumpOn = 1;
    g_Sys.timerRate = 33;
    sys_StartTimer();
#ifdef DFSRC_LINUX
    /* (Linux: the filter runs at the fault, from the signal; then the
     * program dies, as here when the filter gives 0. src/platform/linux/seh.c) */
    SetUnhandledExceptionFilter((LPTOP_LEVEL_EXCEPTION_FILTER)sys_Filter);
    GameMain(GetCommandLine());
    if (g_Sys.onExit)
        g_Sys.onExit();
    if (g_Timer.on) {
        timeEndPeriod(g_Timer.res);
        timeKillEvent(g_Timer.id);
        g_Timer.on = 0;
    }
#else
    __try {
        __try {
            GameMain(GetCommandLine());
        } __finally {
            if (g_Sys.onExit)
                g_Sys.onExit();
            if (g_Timer.on) {
                timeEndPeriod(g_Timer.res);
                timeKillEvent(g_Timer.id);
                g_Timer.on = 0;
            }
        }
    } __except (sys_Filter(GetExceptionInformation())) {
    }
#endif
    if (g_Sys.hWnd) {
        PostMessage(g_Sys.hWnd, WM_CLOSE, 0, 0);
        while (GetMessage(&msg, 0, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        return msg.wParam;
    }
    }
    }
    return 0;
}
