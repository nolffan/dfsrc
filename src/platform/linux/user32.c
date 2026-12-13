/* user32.c -- Linux: the windows of user32 on SDL2, as the game uses them:
 * one window (its HWND is the SDL_Window, as DXVK Native wants for
 * Direct3D), its class and procedure, the message queue fed by SDL's
 * events (keys, mouse, focus, close), the raw input of the mouse
 * (rawmouse.c), the cursor, the metrics of the screen, the message box.
 * The dialogs (the video test, the cinematic editor) do not open.
 *
 * The geometry: the SDL window's size is the client area. The frame that
 * Windows would add (AdjustWindowRect) is added around it for the window
 * rectangle, so that the game's arithmetic of frames comes out right; the
 * real frame is the window manager's. */
#include "user32_internal.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --- classes ----------------------------------------------------------- */

#define MAX_CLASSES 16
static struct { char name[64]; WNDPROC proc; } s_Classes[MAX_CLASSES];

ATOM RegisterClassA(const WNDCLASS *wc)
{
    int i;
    for (i = 0; i < MAX_CLASSES; i++)
        if (!s_Classes[i].proc || !strcasecmp(s_Classes[i].name, wc->lpszClassName)) {
            snprintf(s_Classes[i].name, sizeof(s_Classes[i].name), "%s", wc->lpszClassName);
            s_Classes[i].proc = wc->lpfnWndProc;
            return (ATOM)(0xc000 + i);
        }
    return 0;
}

static WNDPROC class_proc(const char *name)
{
    int i;
    if ((uintptr_t)name < 0x10000) {        /* an atom */
        i = (int)((uintptr_t)name - 0xc000);
        return i >= 0 && i < MAX_CLASSES ? s_Classes[i].proc : NULL;
    }
    for (i = 0; i < MAX_CLASSES; i++)
        if (s_Classes[i].proc && !strcasecmp(s_Classes[i].name, name))
            return s_Classes[i].proc;
    return NULL;
}

/* --- windows ----------------------------------------------------------- */

typedef struct {
    SDL_Window *sdl;
    WNDPROC proc;
    LONG style;
    LONG exstyle;
    LONG_PTR userdata;
    int visible;
} window;

#define MAX_WINDOWS 4
static window s_Windows[MAX_WINDOWS];
static int s_SdlUp;

static window *find_window(HWND h)
{
    int i;
    if (!h)
        return NULL;
    for (i = 0; i < MAX_WINDOWS; i++)
        if (s_Windows[i].sdl && (HWND)s_Windows[i].sdl == h)
            return &s_Windows[i];
    return NULL;
}

static int sdl_up(void)
{
    if (!s_SdlUp) {
        if (SDL_InitSubSystem(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
            fprintf(stderr, "dfbhd: SDL: %s\n", SDL_GetError());
            return 0;
        }
        s_SdlUp = 1;
    }
    return 1;
}

/* the frame that Windows XP would put around a client area of this style */
static void frame_of(LONG style, LONG exstyle, RECT *f)
{
    int border = 0, caption = 0;
    (void)exstyle;
    if (style & WS_THICKFRAME)
        border = 4;
    else if (style & (WS_BORDER | WS_DLGFRAME))
        border = 3;
    if ((style & WS_CAPTION) == WS_CAPTION)
        caption = 19;
    f->left = border;
    f->right = border;
    f->top = border + caption;
    f->bottom = border;
}

BOOL AdjustWindowRectEx(RECT *r, DWORD style, BOOL menu, DWORD exstyle)
{
    RECT f;
    frame_of((LONG)style, (LONG)exstyle, &f);
    r->left -= f.left;
    r->top -= f.top;
    r->right += f.right;
    r->bottom += f.bottom + (menu ? 19 : 0);
    return TRUE;
}

BOOL AdjustWindowRect(RECT *r, DWORD style, BOOL menu)
{
    return AdjustWindowRectEx(r, style, menu, 0);
}

static void apply_style(window *w)
{
    SDL_SetWindowBordered(w->sdl, (w->style & WS_CAPTION) ? SDL_TRUE : SDL_FALSE);
    SDL_SetWindowResizable(w->sdl, (w->style & WS_THICKFRAME) ? SDL_TRUE : SDL_FALSE);
}

HWND CreateWindowExA(DWORD exstyle, LPCSTR cls, LPCSTR title, DWORD style, int x, int y, int w,
                     int h, HWND parent, HMENU menu, HINSTANCE inst, void *param)
{
    window *win = NULL;
    RECT f;
    int i, cw, ch;
    Uint32 flags = SDL_WINDOW_HIDDEN | SDL_WINDOW_ALLOW_HIGHDPI;
    (void)parent; (void)menu; (void)inst; (void)param;

    if (!sdl_up())
        return NULL;
    for (i = 0; i < MAX_WINDOWS; i++)
        if (!s_Windows[i].sdl) {
            win = &s_Windows[i];
            break;
        }
    if (!win)
        return NULL;
    memset(win, 0, sizeof(*win));
    win->proc = class_proc(cls);
    win->style = (LONG)style;
    win->exstyle = (LONG)exstyle;
    frame_of(win->style, win->exstyle, &f);
    cw = (w == CW_USEDEFAULT || w <= 0) ? 640 : w - f.left - f.right;
    ch = (h == CW_USEDEFAULT || h <= 0) ? 480 : h - f.top - f.bottom;
    if (cw < 1) cw = 1;
    if (ch < 1) ch = 1;
    if (x == CW_USEDEFAULT) {
        x = SDL_WINDOWPOS_CENTERED;
        y = SDL_WINDOWPOS_CENTERED;
    } else {
        x += f.left;
        y += f.top;
    }
    if (!(style & WS_CAPTION))
        flags |= SDL_WINDOW_BORDERLESS;
    /* DXVK draws through Vulkan into the window; without Vulkan (a test
     * with SDL's dummy driver) the window is made without it */
    win->sdl = SDL_CreateWindow(title ? title : "", x, y, cw, ch, flags | SDL_WINDOW_VULKAN);
    if (!win->sdl)
        win->sdl = SDL_CreateWindow(title ? title : "", x, y, cw, ch, flags);
    if (!win->sdl) {
        fprintf(stderr, "dfbhd: SDL_CreateWindow: %s\n", SDL_GetError());
        return NULL;
    }
    SDL_StartTextInput();      /* the characters of WM_CHAR */
    if (style & WS_VISIBLE)
        ShowWindow((HWND)win->sdl, SW_SHOW);
    return (HWND)win->sdl;
}

BOOL DestroyWindow(HWND h)
{
    window *w = find_window(h);
    if (!w)
        return FALSE;
    SendMessageA(h, WM_DESTROY, 0, 0);
    SDL_DestroyWindow(w->sdl);
    w->sdl = NULL;
    return TRUE;
}

BOOL IsWindow(HWND h)
{
    return find_window(h) != NULL || h == W32_DESKTOP;
}

BOOL ShowWindow(HWND h, int cmd)
{
    window *w = find_window(h);
    int was;
    if (!w)
        return FALSE;
    was = w->visible;
    switch (cmd) {
    case SW_HIDE:
        SDL_HideWindow(w->sdl);
        w->visible = 0;
        break;
    case SW_MINIMIZE: case SW_SHOWMINIMIZED: case SW_SHOWMINNOACTIVE:
        SDL_MinimizeWindow(w->sdl);
        break;
    case SW_MAXIMIZE:
        SDL_ShowWindow(w->sdl);
        SDL_MaximizeWindow(w->sdl);
        w->visible = 1;
        break;
    case SW_RESTORE:
        SDL_RestoreWindow(w->sdl);
        /* fall through */
    default:
        SDL_ShowWindow(w->sdl);
        w->visible = 1;
        break;
    }
    return was;
}

BOOL UpdateWindow(HWND h) { return find_window(h) != NULL; }

BOOL SetWindowTextA(HWND h, LPCSTR text)
{
    window *w = find_window(h);
    if (!w)
        return FALSE;
    SDL_SetWindowTitle(w->sdl, text ? text : "");
    return TRUE;
}

BOOL SetForegroundWindow(HWND h)
{
    window *w = find_window(h);
    if (!w)
        return FALSE;
    SDL_RaiseWindow(w->sdl);
    return TRUE;
}

HWND GetDesktopWindow(void) { return W32_DESKTOP; }
HWND GetParent(HWND h) { (void)h; return NULL; }

LONG GetWindowLongA(HWND h, int index)
{
    window *w = find_window(h);
    if (!w)
        return 0;
    switch (index) {
    case GWL_STYLE: return w->style | (w->visible ? WS_VISIBLE : 0);
    case GWL_EXSTYLE: return w->exstyle;
    case GWL_USERDATA: return (LONG)w->userdata;
    case GWL_WNDPROC: return (LONG)(intptr_t)w->proc;
    default: return 0;
    }
}

LONG SetWindowLongA(HWND h, int index, LONG v)
{
    window *w = find_window(h);
    LONG old;
    if (!w)
        return 0;
    old = GetWindowLongA(h, index);
    switch (index) {
    case GWL_STYLE:
        w->style = v & ~WS_VISIBLE;
        apply_style(w);
        break;
    case GWL_EXSTYLE:
        w->exstyle = v;
        break;
    case GWL_USERDATA:
        w->userdata = v;
        break;
    case GWL_WNDPROC:
        w->proc = (WNDPROC)(intptr_t)v;
        break;
    }
    return old;
}

/* the rectangles: the client area at SDL's position, the frame around it */
static void client_rect_screen(window *w, RECT *r)
{
    int x, y, cw, ch;
    SDL_GetWindowPosition(w->sdl, &x, &y);
    SDL_GetWindowSize(w->sdl, &cw, &ch);
    r->left = x;
    r->top = y;
    r->right = x + cw;
    r->bottom = y + ch;
}

static void desktop_rect(RECT *r)
{
    SDL_Rect b = { 0, 0, 1920, 1080 };
    if (sdl_up())
        SDL_GetDisplayBounds(0, &b);
    r->left = b.x;
    r->top = b.y;
    r->right = b.x + b.w;
    r->bottom = b.y + b.h;
}

BOOL GetWindowRect(HWND h, RECT *r)
{
    window *w = find_window(h);
    RECT f;
    if (h == W32_DESKTOP) {
        desktop_rect(r);
        return TRUE;
    }
    if (!w)
        return FALSE;
    client_rect_screen(w, r);
    frame_of(w->style, w->exstyle, &f);
    r->left -= f.left;
    r->top -= f.top;
    r->right += f.right;
    r->bottom += f.bottom;
    return TRUE;
}

BOOL GetClientRect(HWND h, RECT *r)
{
    window *w = find_window(h);
    int cw, ch;
    if (h == W32_DESKTOP) {
        desktop_rect(r);
        r->right -= r->left;
        r->bottom -= r->top;
        r->left = r->top = 0;
        return TRUE;
    }
    if (!w)
        return FALSE;
    SDL_GetWindowSize(w->sdl, &cw, &ch);
    r->left = 0;
    r->top = 0;
    r->right = cw;
    r->bottom = ch;
    return TRUE;
}

BOOL ClientToScreen(HWND h, POINT *p)
{
    window *w = find_window(h);
    int x, y;
    if (!w)
        return FALSE;
    SDL_GetWindowPosition(w->sdl, &x, &y);
    p->x += x;
    p->y += y;
    return TRUE;
}

/* x, y, cx, cy: the window's rectangle, frame included */
static void place(window *w, int x, int y, int cx, int cy, int move, int size)
{
    RECT f;
    frame_of(w->style, w->exstyle, &f);
    if (size)
        SDL_SetWindowSize(w->sdl, cx - f.left - f.right > 0 ? cx - f.left - f.right : 1,
                          cy - f.top - f.bottom > 0 ? cy - f.top - f.bottom : 1);
    if (move)
        SDL_SetWindowPosition(w->sdl, x + f.left, y + f.top);
}

BOOL MoveWindow(HWND h, int x, int y, int cx, int cy, BOOL repaint)
{
    window *w = find_window(h);
    (void)repaint;
    if (!w)
        return FALSE;
    place(w, x, y, cx, cy, 1, 1);
    return TRUE;
}

BOOL SetWindowPos(HWND h, HWND after, int x, int y, int cx, int cy, UINT flags)
{
    window *w = find_window(h);
    if (!w)
        return FALSE;
    if (flags & SWP_FRAMECHANGED)
        apply_style(w);
    place(w, x, y, cx, cy, !(flags & SWP_NOMOVE), !(flags & SWP_NOSIZE));
    if (!(flags & SWP_NOZORDER)) {
        if (after == HWND_TOPMOST)
            SDL_SetWindowAlwaysOnTop(w->sdl, SDL_TRUE);
        else if (after == HWND_NOTOPMOST)
            SDL_SetWindowAlwaysOnTop(w->sdl, SDL_FALSE);
    }
    if (flags & SWP_SHOWWINDOW)
        ShowWindow(h, SW_SHOW);
    return TRUE;
}

BOOL GetWindowPlacement(HWND h, WINDOWPLACEMENT *wp)
{
    window *w = find_window(h);
    Uint32 fl;
    if (!w)
        return FALSE;
    memset(wp, 0, sizeof(*wp));
    wp->length = sizeof(*wp);
    fl = SDL_GetWindowFlags(w->sdl);
    wp->showCmd = (fl & SDL_WINDOW_MINIMIZED) ? SW_SHOWMINIMIZED
                : (fl & SDL_WINDOW_MAXIMIZED) ? SW_MAXIMIZE : SW_SHOWNORMAL;
    GetWindowRect(h, &wp->rcNormalPosition);
    return TRUE;
}

/* --- metrics ----------------------------------------------------------- */

int GetSystemMetrics(int index)
{
    RECT r;
    desktop_rect(&r);
    switch (index) {
    case SM_CXSCREEN: case 78: return r.right - r.left;     /* 78, 79: the virtual screen */
    case SM_CYSCREEN: case 79: return r.bottom - r.top;
    case 4: return 19;      /* SM_CYCAPTION */
    case 5: case 6: return 1;   /* SM_CXBORDER, SM_CYBORDER */
    case 32: case 33: return 4;  /* SM_CXFRAME, SM_CYFRAME */
    default: return 0;
    }
}

BOOL SystemParametersInfoA(UINT action, UINT param, void *pv, UINT winini)
{
    (void)param; (void)winini;
    if (action == SPI_GETWORKAREA && pv) {
        SDL_Rect b;
        RECT *r = (RECT *)pv;
        if (sdl_up() && SDL_GetDisplayUsableBounds(0, &b) == 0) {
            r->left = b.x;
            r->top = b.y;
            r->right = b.x + b.w;
            r->bottom = b.y + b.h;
        } else {
            desktop_rect(r);
        }
        return TRUE;
    }
    return FALSE;
}

BOOL SetRect(RECT *r, int l, int t, int rr, int b)
{
    r->left = l;
    r->top = t;
    r->right = rr;
    r->bottom = b;
    return TRUE;
}

BOOL PtInRect(const RECT *r, POINT p)
{
    return p.x >= r->left && p.x < r->right && p.y >= r->top && p.y < r->bottom;
}

/* --- the message queue ------------------------------------------------- */

#define QUEUE 1024
static MSG s_Queue[QUEUE];
static int s_Head, s_Tail;          /* dequeue at the head */
static pthread_mutex_t s_QueueLock = PTHREAD_MUTEX_INITIALIZER;
static BYTE s_Keys[256];            /* GetKeyboardState: 0x80 down, 1 toggled */
static int s_Buttons;               /* MK_ flags */
static HWND s_Capture;

static int post(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    int next;
    pthread_mutex_lock(&s_QueueLock);
    next = (s_Tail + 1) % QUEUE;
    if (next == s_Head) {
        pthread_mutex_unlock(&s_QueueLock);
        return 0;   /* full: the message is lost, as Windows' full queue */
    }
    s_Queue[s_Tail].hwnd = h;
    s_Queue[s_Tail].message = msg;
    s_Queue[s_Tail].wParam = wp;
    s_Queue[s_Tail].lParam = lp;
    s_Queue[s_Tail].time = GetTickCount();
    s_Tail = next;
    pthread_mutex_unlock(&s_QueueLock);
    return 1;
}

BOOL PostMessageA(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    return post(h, msg, wp, lp);
}

void PostQuitMessage(int code)
{
    post(NULL, WM_QUIT, (WPARAM)code, 0);
}

LRESULT SendMessageA(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    window *w = find_window(h);
    if (!w || !w->proc)
        return 0;
    return w->proc(h, msg, wp, lp);
}

static HWND main_window(void)
{
    int i;
    for (i = 0; i < MAX_WINDOWS; i++)
        if (s_Windows[i].sdl)
            return (HWND)s_Windows[i].sdl;
    return NULL;
}

static HWND window_of(Uint32 id)
{
    SDL_Window *w = SDL_GetWindowFromID(id);
    return w && find_window((HWND)w) ? (HWND)w : main_window();
}

/* --- raw input of the mouse (rawmouse.c reads it through GetProcAddress) */

typedef struct {
    DWORD dwType;
    DWORD dwSize;
    HANDLE hDevice;
    WPARAM wParam;
} rawheader;

typedef struct {
    rawheader header;
    USHORT usFlags;
    USHORT pad;
    ULONG ulButtons;
    ULONG ulRawButtons;
    LONG lLastX;
    LONG lLastY;
    ULONG ulExtraInformation;
} rawmouse;

typedef struct {
    USHORT usUsagePage;
    USHORT usUsage;
    DWORD dwFlags;
    HWND hwndTarget;
} rawdevice;

#define RAW_RING 256
static rawmouse s_Raw[RAW_RING];
static unsigned s_RawNext;
static int s_RawOn;
static HWND s_RawTarget;

BOOL RegisterRawInputDevices(const rawdevice *devs, UINT n, UINT size)
{
    UINT i;
    (void)size;
    for (i = 0; i < n; i++)
        if (devs[i].usUsagePage == 1 && devs[i].usUsage == 2) {
            s_RawOn = !(devs[i].dwFlags & 1);   /* RIDEV_REMOVE */
            s_RawTarget = devs[i].hwndTarget;
        }
    return TRUE;
}

/* the record of a WM_INPUT: its handle is its number in the ring, + 1 */
UINT GetRawInputData(HANDLE h, UINT cmd, void *data, UINT *size, UINT header)
{
    unsigned i = (unsigned)(uintptr_t)h - 1;
    (void)header;
    if (i >= RAW_RING || cmd != 0x10000003)     /* RID_INPUT */
        return (UINT)-1;
    if (!data) {
        *size = sizeof(rawmouse);
        return 0;
    }
    if (*size < sizeof(rawmouse))
        return (UINT)-1;
    memcpy(data, &s_Raw[i], sizeof(rawmouse));
    return sizeof(rawmouse);
}

static void post_raw(HWND h, int dx, int dy)
{
    unsigned i = s_RawNext++ % RAW_RING;
    memset(&s_Raw[i], 0, sizeof(s_Raw[i]));
    s_Raw[i].header.dwType = 0;     /* RIM_TYPEMOUSE */
    s_Raw[i].header.dwSize = sizeof(rawmouse);
    s_Raw[i].lLastX = dx;
    s_Raw[i].lLastY = dy;
    post(s_RawTarget ? s_RawTarget : h, WM_INPUT, 0, (LPARAM)(i + 1));
}

/* the functions of user32 and kernel32 that the game finds by name
 * (GetProcAddress, kernel32_sys.c asks for it) */
FARPROC w32_builtin_proc(const char *name)
{
    if (!strcmp(name, "RegisterRawInputDevices"))
        return (FARPROC)RegisterRawInputDevices;
    if (!strcmp(name, "GetRawInputData"))
        return (FARPROC)GetRawInputData;
    return NULL;
}

/* --- SDL's events as messages ----------------------------------------- */

static LPARAM key_lparam(WORD scan, int up, int repeat)
{
    DWORD lp = 1 | ((DWORD)(scan & 0xff) << 16);
    if (scan & 0xe000)
        lp |= 1u << 24;
    if (repeat || up)
        lp |= 1u << 30;     /* the key was down before */
    if (up)
        lp |= 1u << 31;
    return (LPARAM)lp;
}

static void update_toggles(void)
{
    SDL_Keymod m = SDL_GetModState();
    s_Keys[VK_CAPITAL] = (BYTE)((s_Keys[VK_CAPITAL] & 0x80) | ((m & KMOD_CAPS) ? 1 : 0));
    s_Keys[VK_NUMLOCK] = (BYTE)((s_Keys[VK_NUMLOCK] & 0x80) | ((m & KMOD_NUM) ? 1 : 0));
}

static WPARAM mk_flags(void)
{
    WPARAM f = (WPARAM)s_Buttons;
    if (s_Keys[VK_SHIFT] & 0x80)
        f |= 0x0004;    /* MK_SHIFT */
    if (s_Keys[VK_CONTROL] & 0x80)
        f |= 0x0008;    /* MK_CONTROL */
    return f;
}

/* the 1252 code page's character of a Unicode one; 0: none */
static int to_cp1252(unsigned u)
{
    static const unsigned short hi[32] = {
        0x20ac, 0, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021, 0x02c6, 0x2030, 0x0160, 0x2039, 0x0152, 0, 0x017d, 0,
        0, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0, 0x017e, 0x0178,
    };
    int i;
    if (u < 0x80 || (u >= 0xa0 && u < 0x100))
        return (int)u;
    for (i = 0; i < 32; i++)
        if (hi[i] == u)
            return 0x80 + i;
    return 0;
}

static void text_input(HWND h, const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        unsigned u;
        int c;
        if (*p < 0x80) {
            u = *p++;
        } else if ((*p & 0xe0) == 0xc0 && p[1]) {
            u = ((unsigned)(p[0] & 0x1f) << 6) | (p[1] & 0x3f);
            p += 2;
        } else if ((*p & 0xf0) == 0xe0 && p[1] && p[2]) {
            u = ((unsigned)(p[0] & 0x0f) << 12) | ((unsigned)(p[1] & 0x3f) << 6) | (p[2] & 0x3f);
            p += 3;
        } else {
            p++;
            while ((*p & 0xc0) == 0x80)
                p++;
            continue;
        }
        c = to_cp1252(u);
        if (c)
            post(h, WM_CHAR, (WPARAM)c, 1);
    }
}

static void translate_event(const SDL_Event *e)
{
    HWND h;
    BYTE vk;
    WORD scan;

    switch (e->type) {
    case SDL_KEYDOWN:
    case SDL_KEYUP: {
        int up = e->type == SDL_KEYUP;
        int alt;
        UINT msg;
        h = window_of(e->key.windowID);
        if (!w32_key(e->key.keysym.scancode, &vk, &scan))
            break;
        /* the generic key, and its side as Windows keeps it too */
        s_Keys[vk] = (BYTE)(up ? (s_Keys[vk] & ~0x80) : (s_Keys[vk] | 0x80));
        if (vk == VK_SHIFT)
            s_Keys[e->key.keysym.scancode == SDL_SCANCODE_LSHIFT ? 0xa0 : 0xa1] = s_Keys[vk] & 0x80;
        if (vk == VK_CONTROL)
            s_Keys[e->key.keysym.scancode == SDL_SCANCODE_LCTRL ? 0xa2 : 0xa3] = s_Keys[vk] & 0x80;
        if (vk == VK_MENU)
            s_Keys[e->key.keysym.scancode == SDL_SCANCODE_LALT ? 0xa4 : 0xa5] = s_Keys[vk] & 0x80;
        update_toggles();
        /* Alt, F10, and keys with Alt held are "system" keys */
        alt = (s_Keys[VK_MENU] & 0x80) != 0;
        if (vk == VK_MENU || vk == 0x79 || (alt && !(s_Keys[VK_CONTROL] & 0x80)))
            msg = up ? WM_SYSKEYUP : WM_SYSKEYDOWN;
        else
            msg = up ? WM_KEYUP : WM_KEYDOWN;
        {
            LPARAM lp = key_lparam(scan, up, e->key.repeat);
            if (alt && msg != WM_KEYDOWN && msg != WM_KEYUP)
                lp |= (LPARAM)(1u << 29);   /* the context code: Alt is down */
            post(h, msg, vk, lp);
        }
        break;
    }
    case SDL_TEXTINPUT:
        text_input(window_of(e->text.windowID), e->text.text);
        break;
    case SDL_MOUSEMOTION:
        h = window_of(e->motion.windowID);
        if (s_RawOn && (e->motion.xrel || e->motion.yrel))
            post_raw(h, e->motion.xrel, e->motion.yrel);
        post(h, WM_MOUSEMOVE, mk_flags(), MAKELPARAM(e->motion.x, e->motion.y));
        break;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP: {
        int down = e->type == SDL_MOUSEBUTTONDOWN;
        UINT msg;
        int bit;
        h = window_of(e->button.windowID);
        switch (e->button.button) {
        case SDL_BUTTON_LEFT: bit = MK_LBUTTON; msg = down ? WM_LBUTTONDOWN : WM_LBUTTONUP; break;
        case SDL_BUTTON_RIGHT: bit = MK_RBUTTON; msg = down ? WM_RBUTTONDOWN : WM_RBUTTONUP; break;
        case SDL_BUTTON_MIDDLE: bit = MK_MBUTTON; msg = down ? WM_MBUTTONDOWN : WM_MBUTTONUP; break;
        default: return;
        }
        s_Buttons = down ? (s_Buttons | bit) : (s_Buttons & ~bit);
        post(h, msg, mk_flags(), MAKELPARAM(e->button.x, e->button.y));
        break;
    }
    case SDL_MOUSEWHEEL: {
        int x, y;
        h = window_of(e->wheel.windowID);
        SDL_GetGlobalMouseState(&x, &y);
        if (e->wheel.y)
            post(h, WM_MOUSEWHEEL, MAKEWPARAM(mk_flags(), (short)(e->wheel.y * 120)), MAKELPARAM(x, y));
        break;
    }
    case SDL_WINDOWEVENT:
        h = window_of(e->window.windowID);
        switch (e->window.event) {
        /* sent, as Windows sends them: from within PeekMessage */
        case SDL_WINDOWEVENT_FOCUS_GAINED:
            SendMessageA(h, WM_ACTIVATEAPP, TRUE, 0);
            SendMessageA(h, WM_ACTIVATE, 1, 0);     /* WA_ACTIVE */
            SendMessageA(h, WM_SETFOCUS, 0, 0);
            break;
        case SDL_WINDOWEVENT_FOCUS_LOST:
            memset(s_Keys, 0, sizeof(s_Keys));
            update_toggles();
            SendMessageA(h, WM_KILLFOCUS, 0, 0);
            SendMessageA(h, WM_ACTIVATE, 0, 0);
            SendMessageA(h, WM_ACTIVATEAPP, FALSE, 0);
            break;
        case SDL_WINDOWEVENT_CLOSE:
            SendMessageA(h, WM_SYSCOMMAND, SC_CLOSE, 0);
            break;
        case SDL_WINDOWEVENT_SIZE_CHANGED:
            SendMessageA(h, WM_SIZE, 0, MAKELPARAM(e->window.data1, e->window.data2));
            break;
        }
        break;
    case SDL_QUIT:
        if ((h = main_window()) != NULL)
            SendMessageA(h, WM_SYSCOMMAND, SC_CLOSE, 0);
        else
            PostQuitMessage(0);
        break;
    }
}

static void pump(void)
{
    SDL_Event e;
    if (!s_SdlUp)
        return;
    while (SDL_PollEvent(&e))
        translate_event(&e);
}

static int matches(const MSG *m, HWND h, UINT min, UINT max)
{
    if (h && m->hwnd != h && m->message != WM_QUIT)
        return 0;
    if (min == 0 && max == 0)
        return 1;
    return m->message >= min && m->message <= max;
}

/* the first matching message; remove: taken from the queue */
static int take(MSG *out, HWND h, UINT min, UINT max, int remove)
{
    int i, found = 0;
    pthread_mutex_lock(&s_QueueLock);
    for (i = s_Head; i != s_Tail; i = (i + 1) % QUEUE)
        if (matches(&s_Queue[i], h, min, max)) {
            *out = s_Queue[i];
            found = 1;
            if (remove) {
                int j;
                /* close the gap: the later messages move up */
                for (j = i; (j + 1) % QUEUE != s_Tail; j = (j + 1) % QUEUE)
                    s_Queue[j] = s_Queue[(j + 1) % QUEUE];
                s_Tail = (s_Tail + QUEUE - 1) % QUEUE;
            }
            break;
        }
    pthread_mutex_unlock(&s_QueueLock);
    return found;
}

BOOL PeekMessageA(MSG *m, HWND h, UINT min, UINT max, UINT remove)
{
    pump();
    return take(m, h, min, max, remove & PM_REMOVE);
}

BOOL GetMessageA(MSG *m, HWND h, UINT min, UINT max)
{
    for (;;) {
        pump();
        if (take(m, h, min, max, 1))
            return m->message != WM_QUIT;
        if (s_SdlUp)
            SDL_WaitEventTimeout(NULL, 10);
        else
            Sleep(10);
    }
}

/* WM_CHAR of the keys that SDL gives no text for */
BOOL TranslateMessage(const MSG *m)
{
    if (m->message == WM_KEYDOWN) {
        switch (m->wParam) {
        case VK_RETURN: case VK_BACK: case VK_TAB: case VK_ESCAPE:
            post(m->hwnd, WM_CHAR, m->wParam, m->lParam);
            return TRUE;
        }
    }
    return FALSE;
}

LRESULT DispatchMessageA(const MSG *m)
{
    if (!m->hwnd)
        return 0;
    return SendMessageA(m->hwnd, m->message, m->wParam, m->lParam);
}

LRESULT DefWindowProcA(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    window *w = find_window(h);
    (void)lp;
    switch (msg) {
    case WM_CLOSE:
        DestroyWindow(h);
        return 0;
    case WM_SYSCOMMAND:
        switch (wp & 0xfff0) {
        case SC_CLOSE:
            SendMessageA(h, WM_CLOSE, 0, 0);
            return 0;
        case SC_MINIMIZE:
            if (w)
                SDL_MinimizeWindow(w->sdl);
            return 0;
        case SC_MAXIMIZE:
            if (w)
                SDL_MaximizeWindow(w->sdl);
            return 0;
        case SC_RESTORE:
            if (w)
                SDL_RestoreWindow(w->sdl);
            return 0;
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    default:
        return 0;
    }
}

/* --- the keyboard ------------------------------------------------------ */

BOOL GetKeyboardState(BYTE *keys)
{
    pump();
    memcpy(keys, s_Keys, 256);
    return TRUE;
}

/* keyboard.c sends Caps Lock (and the others) to set the lights: the
 * state is kept here, the lights are left alone */
UINT SendInput(UINT n, void *inputs, int size)
{
    (void)inputs; (void)size;
    return n;
}

/* --- the cursor -------------------------------------------------------- */

static int s_CursorCount;

int ShowCursor(BOOL show)
{
    s_CursorCount += show ? 1 : -1;
    if (sdl_up())
        SDL_ShowCursor(s_CursorCount >= 0 ? SDL_ENABLE : SDL_DISABLE);
    return s_CursorCount;
}

/* screen coordinates, in the game's window */
BOOL SetCursorPos(int x, int y)
{
    HWND h = main_window();
    window *w = find_window(h);
    int wx, wy;
    if (!w)
        return FALSE;
    SDL_GetWindowPosition(w->sdl, &wx, &wy);
    SDL_WarpMouseInWindow(w->sdl, x - wx, y - wy);
    return TRUE;
}

/* a rectangle keeps the mouse in the window */
BOOL ClipCursor(const RECT *r)
{
    window *w = find_window(main_window());
    if (w)
        SDL_SetWindowGrab(w->sdl, r ? SDL_TRUE : SDL_FALSE);
    return TRUE;
}

HWND SetCapture(HWND h)
{
    HWND old = s_Capture;
    s_Capture = h;
    if (s_SdlUp)
        SDL_CaptureMouse(h ? SDL_TRUE : SDL_FALSE);
    return old;
}

HCURSOR LoadCursorA(HINSTANCE inst, LPCSTR name) { (void)inst; (void)name; return (HCURSOR)(uintptr_t)0x10020; }
HICON LoadIconA(HINSTANCE inst, LPCSTR name) { (void)inst; (void)name; return (HICON)(uintptr_t)0x10030; }

/* --- message boxes and dialogs ----------------------------------------- */

int MessageBoxA(HWND h, LPCSTR text, LPCSTR caption, UINT type)
{
    window *w = find_window(h);
    SDL_MessageBoxButtonData yesno[2] = {
        { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, IDYES, "Yes" },
        { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, IDNO, "No" },
    };
    SDL_MessageBoxButtonData okcancel[2] = {
        { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, IDOK, "OK" },
        { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, IDCANCEL, "Cancel" },
    };
    SDL_MessageBoxButtonData ok[1] = { { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, IDOK, "OK" } };
    SDL_MessageBoxData d;
    int button = IDOK;
    UINT kind = type & 0xf;

    fprintf(stderr, "dfbhd: %s: %s\n", caption ? caption : "", text ? text : "");
    memset(&d, 0, sizeof(d));
    d.flags = (type & 0xf0) == MB_ICONERROR ? SDL_MESSAGEBOX_ERROR
            : (type & 0xf0) == MB_ICONWARNING ? SDL_MESSAGEBOX_WARNING : SDL_MESSAGEBOX_INFORMATION;
    d.window = w ? w->sdl : NULL;
    d.title = caption ? caption : "";
    d.message = text ? text : "";
    d.buttons = kind == MB_YESNO ? yesno : kind == MB_OKCANCEL ? okcancel : ok;
    d.numbuttons = kind == MB_YESNO || kind == MB_OKCANCEL ? 2 : 1;
    /* no display (a test, a server): the default answer */
    if (getenv("DFSRC_NO_MESSAGEBOX") || SDL_ShowMessageBox(&d, &button) != 0)
        button = kind == MB_YESNO ? IDYES : IDOK;
    return button;
}

BOOL MessageBeep(UINT type) { (void)type; return TRUE; }

/* The game's dialogs (the video test, the cinematic editor, the web
 * server's) are Windows dialogs: they do not open on Linux. -1: as when
 * the dialog cannot be made. */
INT_PTR DialogBoxParamA(HINSTANCE inst, LPCSTR tmpl, HWND parent, DLGPROC proc, LPARAM lp)
{
    (void)inst; (void)parent; (void)proc; (void)lp;
    fprintf(stderr, "dfbhd: the dialog %s does not open on Linux\n",
            (uintptr_t)tmpl < 0x10000 ? "(by number)" : tmpl);
    return -1;
}

BOOL EndDialog(HWND d, INT_PTR result) { (void)d; (void)result; return TRUE; }
HWND GetDlgItem(HWND d, int id) { (void)d; (void)id; return NULL; }
BOOL SetDlgItemTextA(HWND d, int id, LPCSTR text) { (void)d; (void)id; (void)text; return FALSE; }
LRESULT SendDlgItemMessageA(HWND d, int id, UINT msg, WPARAM wp, LPARAM lp)
{
    (void)d; (void)id; (void)msg; (void)wp; (void)lp;
    return 0;
}
BOOL CheckRadioButton(HWND d, int first, int last, int check)
{
    (void)d; (void)first; (void)last; (void)check;
    return FALSE;
}
