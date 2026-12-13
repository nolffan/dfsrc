/* tests/win32/test_user32.c -- checks of the window, the messages and
 * GDI's text (src/platform/linux/user32.c, keymap.c, gdi32.c), on SDL's
 * dummy video driver: SDL's events are pushed as a user's would come, and
 * the messages that the game's window procedure would get are checked.
 *
 *   tests/win32/run.sh
 */
#include <windows.h>
#include <SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_Fail, g_Count;
#define CHECK(x) do { g_Count++; if (!(x)) { g_Fail++; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

/* what the window procedure got */
static UINT g_Got[64];
static WPARAM g_GotW[64];
static int g_NGot;
static int g_Destroyed;

static LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    if (g_NGot < 64) {
        g_Got[g_NGot] = msg;
        g_GotW[g_NGot] = wp;
        g_NGot++;
    }
    if (msg == WM_DESTROY) {
        g_Destroyed = 1;
        PostQuitMessage(7);
        return 0;
    }
    return DefWindowProcA(h, msg, wp, lp);
}

static int got(UINT msg)
{
    int i;
    for (i = 0; i < g_NGot; i++)
        if (g_Got[i] == msg)
            return 1;
    return 0;
}

static void push_key(SDL_Window *w, SDL_Scancode sc, int down, int repeat)
{
    SDL_Event e;
    memset(&e, 0, sizeof(e));
    e.type = down ? SDL_KEYDOWN : SDL_KEYUP;
    e.key.windowID = SDL_GetWindowID(w);
    e.key.state = down ? SDL_PRESSED : SDL_RELEASED;
    e.key.repeat = (Uint8)repeat;
    e.key.keysym.scancode = sc;
    SDL_PushEvent(&e);
}

static void push_window(SDL_Window *w, Uint8 ev)
{
    SDL_Event e;
    memset(&e, 0, sizeof(e));
    e.type = SDL_WINDOWEVENT;
    e.window.windowID = SDL_GetWindowID(w);
    e.window.event = ev;
    SDL_PushEvent(&e);
}

typedef BOOL (*REGRAWFN)(const void *, UINT, UINT);
typedef UINT (*GETRAWFN)(HANDLE, UINT, void *, UINT *, UINT);

static void test_window(void)
{
    WNDCLASS wc;
    HWND h;
    RECT r, c, adj;
    MSG m;
    SDL_Window *sw;
    BYTE keys[256];
    SDL_Event e;

    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = proc;
    wc.lpszClassName = "DFBHD";
    CHECK(RegisterClassA(&wc) != 0);
    h = CreateWindowExA(0, "dfbhd", "Black Hawk Down", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
                        100, 50, 646, 505, NULL, NULL, NULL, NULL);
    CHECK(h != NULL);
    if (!h)
        return;
    sw = (SDL_Window *)h;       /* DXVK Native's HWND */
    CHECK(SDL_GetWindowID(sw) != 0);
    ShowWindow(h, SW_SHOWNORMAL);
    CHECK(IsWindow(h));
    /* the client area and the frame around it */
    GetClientRect(h, &c);
    CHECK(c.left == 0 && c.top == 0 && c.right == 640 && c.bottom == 480);
    GetWindowRect(h, &r);
    CHECK(r.right - r.left == 646 && r.bottom - r.top == 505);
    SetRect(&adj, 0, 0, 640, 480);
    AdjustWindowRect(&adj, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, FALSE);
    CHECK(adj.right - adj.left == 646 && adj.bottom - adj.top == 505);
    /* a borderless window has no frame */
    SetWindowLongA(h, GWL_STYLE, WS_POPUP);
    SetWindowPos(h, HWND_TOP, 0, 0, 800, 600, SWP_FRAMECHANGED);
    GetClientRect(h, &c);
    CHECK(c.right == 800 && c.bottom == 600);
    CHECK((GetWindowLongA(h, GWL_STYLE) & WS_POPUP) && (GetWindowLongA(h, GWL_STYLE) & WS_VISIBLE));
    CHECK(GetSystemMetrics(SM_CXSCREEN) > 0 && GetSystemMetrics(SM_CYSCREEN) > 0);

    /* keys: virtual key, scan code, the bits of lParam */
    while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE))
        ;
    push_key(sw, SDL_SCANCODE_W, 1, 0);
    CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.message == WM_KEYDOWN && m.wParam == 'W');
    CHECK(((m.lParam >> 16) & 0xff) == 0x11 && !(m.lParam & (1 << 30)) && (m.lParam & 0xffff) == 1);
    CHECK(GetKeyboardState(keys) && (keys['W'] & 0x80));
    push_key(sw, SDL_SCANCODE_W, 1, 1);
    CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.message == WM_KEYDOWN && (m.lParam & (1 << 30)));
    push_key(sw, SDL_SCANCODE_W, 0, 0);
    CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.message == WM_KEYUP && m.wParam == 'W');
    CHECK((m.lParam & (1u << 31)) && (m.lParam & (1 << 30)));
    CHECK(GetKeyboardState(keys) && !(keys['W'] & 0x80));
    /* an extended key */
    push_key(sw, SDL_SCANCODE_RIGHT, 1, 0);
    CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.wParam == VK_RIGHT && (m.lParam & (1 << 24)));
    push_key(sw, SDL_SCANCODE_RIGHT, 0, 0);
    PeekMessageA(&m, NULL, 0, 0, PM_REMOVE);
    /* Alt and a key with it: WM_SYSKEYDOWN */
    push_key(sw, SDL_SCANCODE_LALT, 1, 0);
    push_key(sw, SDL_SCANCODE_F4, 1, 0);
    CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.message == WM_SYSKEYDOWN && m.wParam == VK_MENU);
    CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.message == WM_SYSKEYDOWN && m.wParam == 0x73);
    push_key(sw, SDL_SCANCODE_F4, 0, 0);
    push_key(sw, SDL_SCANCODE_LALT, 0, 0);
    while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE))
        ;
    /* Enter: TranslateMessage gives its WM_CHAR */
    push_key(sw, SDL_SCANCODE_RETURN, 1, 0);
    CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.wParam == VK_RETURN);
    TranslateMessage(&m);
    CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.message == WM_CHAR && m.wParam == '\r');
    push_key(sw, SDL_SCANCODE_RETURN, 0, 0);
    PeekMessageA(&m, NULL, 0, 0, PM_REMOVE);
    /* text: WM_CHAR in the 1252 code page */
    memset(&e, 0, sizeof(e));
    e.type = SDL_TEXTINPUT;
    e.text.windowID = SDL_GetWindowID(sw);
    strcpy(e.text.text, "a\xc3\xa9\xe2\x82\xac");   /* a, e acute, the euro */
    SDL_PushEvent(&e);
    CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.message == WM_CHAR && m.wParam == 'a');
    CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.message == WM_CHAR && m.wParam == 0xe9);
    CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.message == WM_CHAR && m.wParam == 0x80);

    /* the mouse, and its raw input (rawmouse.c finds the functions by name) */
    {
        HMODULE u = GetModuleHandleA("user32.dll");
        REGRAWFN reg = (REGRAWFN)GetProcAddress(u, "RegisterRawInputDevices");
        GETRAWFN get = (GETRAWFN)GetProcAddress(u, "GetRawInputData");
        struct { USHORT page, usage; DWORD flags; HWND target; } dev = { 1, 2, 0, h };
        struct { DWORD type, size; HANDLE dev; WPARAM wp; USHORT flags, pad; ULONG b, rb; LONG x, y; ULONG extra; } ri;
        UINT size = sizeof(ri);
        CHECK(u && reg && get);
        if (reg && get) {
            CHECK(reg(&dev, 1, sizeof(dev)));
            memset(&e, 0, sizeof(e));
            e.type = SDL_MOUSEMOTION;
            e.motion.windowID = SDL_GetWindowID(sw);
            e.motion.x = 320;
            e.motion.y = 200;
            e.motion.xrel = 5;
            e.motion.yrel = -3;
            SDL_PushEvent(&e);
            CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.message == WM_INPUT);
            CHECK(get((HANDLE)m.lParam, 0x10000003, &ri, &size, 16) == sizeof(ri));
            CHECK(ri.type == 0 && ri.x == 5 && ri.y == -3);
            CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.message == WM_MOUSEMOVE);
            CHECK(LOWORD(m.lParam) == 320 && HIWORD(m.lParam) == 200);
        }
        memset(&e, 0, sizeof(e));
        e.type = SDL_MOUSEBUTTONDOWN;
        e.button.windowID = SDL_GetWindowID(sw);
        e.button.button = SDL_BUTTON_LEFT;
        e.button.x = 10;
        e.button.y = 20;
        SDL_PushEvent(&e);
        CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.message == WM_LBUTTONDOWN && (m.wParam & MK_LBUTTON));
        CHECK(LOWORD(m.lParam) == 10 && HIWORD(m.lParam) == 20);
        e.type = SDL_MOUSEBUTTONUP;
        SDL_PushEvent(&e);
        CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.message == WM_LBUTTONUP && !(m.wParam & MK_LBUTTON));
        memset(&e, 0, sizeof(e));
        e.type = SDL_MOUSEWHEEL;
        e.wheel.windowID = SDL_GetWindowID(sw);
        e.wheel.y = -1;
        SDL_PushEvent(&e);
        CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.message == WM_MOUSEWHEEL && (short)HIWORD(m.wParam) == -120);
    }

    /* posted messages, a filter of PeekMessage, PM_NOREMOVE */
    PostMessageA(h, WM_USER + 5, 1, 2);
    PostMessageA(h, WM_USER + 6, 3, 4);
    CHECK(PeekMessageA(&m, NULL, WM_USER + 6, WM_USER + 6, PM_NOREMOVE) && m.wParam == 3);
    CHECK(PeekMessageA(&m, NULL, WM_USER + 6, WM_USER + 6, PM_REMOVE) && m.wParam == 3);
    CHECK(PeekMessageA(&m, NULL, 0, 0, PM_REMOVE) && m.message == WM_USER + 5 && m.lParam == 2);
    g_NGot = 0;
    DispatchMessageA(&m);
    CHECK(g_NGot == 1 && g_Got[0] == WM_USER + 5);

    /* focus: sent to the procedure from within PeekMessage */
    g_NGot = 0;
    push_window(sw, SDL_WINDOWEVENT_FOCUS_GAINED);
    PeekMessageA(&m, NULL, 0, 0, PM_REMOVE);
    CHECK(got(WM_ACTIVATEAPP) && got(WM_ACTIVATE) && got(WM_SETFOCUS));
    CHECK(g_Got[0] == WM_ACTIVATEAPP && g_GotW[0] == TRUE);
    g_NGot = 0;
    push_window(sw, SDL_WINDOWEVENT_FOCUS_LOST);
    PeekMessageA(&m, NULL, 0, 0, PM_REMOVE);
    CHECK(got(WM_KILLFOCUS) && got(WM_ACTIVATEAPP));

    /* closing: WM_SYSCOMMAND SC_CLOSE, WM_CLOSE, WM_DESTROY, then WM_QUIT */
    g_NGot = 0;
    push_window(sw, SDL_WINDOWEVENT_CLOSE);
    CHECK(GetMessageA(&m, NULL, 0, 0) == FALSE && m.message == WM_QUIT && m.wParam == 7);
    CHECK(got(WM_SYSCOMMAND) && got(WM_CLOSE) && g_Destroyed);
    CHECK(!IsWindow(h));

    CHECK(MapVirtualKeyA('A', 0) == 0x1e && MapVirtualKeyA(0x1e, 1) == 'A');
    CHECK(MapVirtualKeyA(0xbd, 2) == '-');
    CHECK(ShowCursor(FALSE) == -1 && ShowCursor(TRUE) == 0);
    CHECK(DialogBoxParamA(NULL, "VIDEO_TEST", NULL, NULL, 0) == -1);
    setenv("DFSRC_NO_MESSAGEBOX", "1", 1);
    CHECK(MessageBoxA(NULL, "test", "test", MB_YESNO) == IDYES);
}

/* --- GDI's text, as gfont.cpp draws its glyphs ------------------------- */
static void test_gdi(void)
{
    BITMAPINFO bi;
    HDC dc;
    HBITMAP bmp;
    HFONT font, bold;
    BYTE *bits = NULL;
    SIZE w, i, sz, szb;
    int x, y, inside = 0, outside = 0, h;

    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = 256;
    bi.bmiHeader.biHeight = -128;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    dc = CreateCompatibleDC(0);
    bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&bits, 0, 0);
    CHECK(dc && bmp && bits);
    h = -MulDiv(12, GetDeviceCaps(dc, LOGPIXELSY), 72);
    CHECK(h == -16);
    font = CreateFontA(h, 0, 0, 0, FW_NORMAL, 0, 0, 0, ANSI_CHARSET, OUT_TT_PRECIS,
                       CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, VARIABLE_PITCH, "Arial");
    CHECK(font != NULL);
    if (!font)
        return;
    SelectObject(dc, bmp);
    SelectObject(dc, font);
    SetTextColor(dc, 0xffffff);
    SetBkColor(dc, 0);
    SetTextAlign(dc, TA_LEFT | TA_TOP);
    CHECK(GetTextExtentPoint32A(dc, "W", 1, &w) && GetTextExtentPoint32A(dc, "i", 1, &i));
    /* Arial (or Liberation Sans, the same metrics) at 16 pixels: W 15,
     * i 4, a cell 18 or 19 high */
    CHECK(w.cx >= 13 && w.cx <= 16 && i.cx >= 3 && i.cx <= 5 && w.cy >= 17 && w.cy <= 20);
    CHECK(GetTextExtentPoint32A(dc, "Wi", 2, &sz) && sz.cx == w.cx + i.cx);
    CHECK(ExtTextOutA(dc, 20, 30, ETO_OPAQUE, 0, "W", 1, 0));
    for (y = 0; y < 128; y++)
        for (x = 0; x < 256; x++) {
            BYTE *p = bits + (y * 256 + x) * 4;
            int lit = p[0] | p[1] | p[2];
            if (!lit)
                continue;
            if (x >= 20 && x < 20 + w.cx + 1 && y >= 30 && y < 30 + w.cy)
                inside++;
            else
                outside++;
            CHECK(p[0] == p[1] && p[1] == p[2] && p[3] == 0);   /* grey, alpha 0 */
        }
    CHECK(inside > 20 && outside == 0);
    /* the 1252 code page: the euro is not empty */
    CHECK(GetTextExtentPoint32A(dc, "\x80", 1, &sz) && sz.cx > 3);
    bold = CreateFontA(h, 0, 0, 0, FW_BOLD, 0, 0, 0, ANSI_CHARSET, OUT_TT_PRECIS,
                       CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, VARIABLE_PITCH, "Arial");
    SelectObject(dc, bold);
    CHECK(GetTextExtentPoint32A(dc, "Wi", 2, &szb) && szb.cx >= sz.cx);
    DeleteObject(bmp);
    DeleteObject(font);
    DeleteObject(bold);
    DeleteDC(dc);
    CHECK(GetDeviceCaps(GetDC(GetDesktopWindow()), BITSPIXEL) == 32);
}

int main(void)
{
    setenv("SDL_VIDEODRIVER", "dummy", 1);
    test_window();
    test_gdi();
    printf("%d checks, %d failed\n", g_Count, g_Fail);
    return g_Fail != 0;
}
