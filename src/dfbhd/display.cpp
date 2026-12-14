// display.cpp -- the display of the modern build (docs/MODERN.md, "The
// display"): the list of the screen modes, the window modes, the
// anisotropic filter, the wide screen (Hor+ field of view, the 2D layers of
// the menus and the HUD, the movies) and the settings of the display in
// modern.ini ([Display], modcfg.c). display.h has the interface.
//
// The scored build does not have this file's code: its whole text is in
// #ifdef DFSRC_MODERN.

#ifdef DFSRC_MODERN

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <d3d8.h>
#include "glib.h"
#include "display.h"
#include "modern.h"

extern "C" {
DISPLAYCFG g_Display;
int g_MnuOffsetX;
}

// ---------------------------------------------------------------------
// The settings

void display_Reset(void)
{
    g_Display.width = 0;
    g_Display.height = 0;
    g_Display.fov = 0;
    g_Display.aniso = 16;
    g_Display.movies43 = 1;
    g_Display.menus43 = 1;
    g_Display.hud43 = 0;
    g_Display.lod = 400;
}

// The settings are in the section [Display] of modern.ini, beside the
// exe (modcfg.c). windowed and antialias_mode are also fields of retail's
// dfv.cfg: modern.ini sets them after dfv.cfg is read, and the game
// writes them into both files.
#define SECTION "Display"

static int Clamp(int v, int lo, int hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

void display_LoadOptions(int *windowed, int *aa)
{
    *windowed = Clamp(cfg_GetInt(SECTION, "windowed", DISPLAY_BORDERLESS), 0, 2);
    *aa = Clamp(cfg_GetInt(SECTION, "antialias_mode", 1), 1, DISPLAY_MAX_AA);
    g_Display.width = cfg_GetInt(SECTION, "screen_width", 0);
    g_Display.height = cfg_GetInt(SECTION, "screen_height", 0);
    if (g_Display.width < 0 || g_Display.height < 0)
        g_Display.width = g_Display.height = 0;
    g_Display.aniso = Clamp(cfg_GetInt(SECTION, "anisotropy", 16), 1, 16);
    g_Display.fov = cfg_GetInt(SECTION, "fov", 0);
    if (g_Display.fov && (g_Display.fov < 50 || g_Display.fov > 130))
        g_Display.fov = 0;
    g_Display.movies43 = cfg_GetInt(SECTION, "movies_4x3", 1) != 0;
    g_Display.menus43 = cfg_GetInt(SECTION, "menus_4x3", 1) != 0;
    g_Display.hud43 = cfg_GetInt(SECTION, "hud_4x3", 0) != 0;
    g_Display.lod = Clamp(cfg_GetInt(SECTION, "model_detail", 400), 25, 1600);
}

void display_SaveOptions(int windowed, int aa)
{
    cfg_SetInt(SECTION, "windowed", windowed);
    cfg_SetInt(SECTION, "screen_width", g_Display.width);
    cfg_SetInt(SECTION, "screen_height", g_Display.height);
    cfg_SetInt(SECTION, "antialias_mode", aa);
    cfg_SetInt(SECTION, "anisotropy", g_Display.aniso);
    cfg_SetInt(SECTION, "fov", g_Display.fov);
    cfg_SetInt(SECTION, "movies_4x3", g_Display.movies43);
    cfg_SetInt(SECTION, "menus_4x3", g_Display.menus43);
    cfg_SetInt(SECTION, "hud_4x3", g_Display.hud43);
    cfg_SetInt(SECTION, "model_detail", g_Display.lod);
}

// Retail scales the size of a model on the screen by 640 / the width of
// the view, thus the detail does not change with the resolution. Two
// changes: the width is at most the 4:3 width of the height (with Hor+
// a wider view does not make the models larger, and retail's scale lowered
// the detail by 25% at 16:9), and model_detail (percent) moves the
// changes of detail further away. Retail's high-quality screenshots
// (g_ShotFlags) use 4.0, the default 400% at the high detail.
float display_LodScale(int w, int h)
{
    int w43 = h * 4 / 3;
    int lod = g_Display.lod ? g_Display.lod : 100;

    if (w43 > 0 && w43 < w)
        w = w43;
    if (w <= 0)
        w = 640;
    return 640.0f / w * (lod / 100.0f);
}

// ---------------------------------------------------------------------
// The screen modes

#define MAX_MODES 128

struct DISPMODE {
    int w, h;
};
static DISPMODE s_Modes[MAX_MODES];
static int s_NumModes;
static int s_DeskW, s_DeskH;

static int ModeCmp(const void *a, const void *b)
{
    const DISPMODE *x = (const DISPMODE *)a;
    const DISPMODE *y = (const DISPMODE *)b;

    if (x->w != y->w)
        return x->w - y->w;
    return x->h - y->h;
}

static void AddMode(int w, int h)
{
    int i;

    if (w < 640 || h < 480)
        return;
    for (i = 0; i < s_NumModes; i++)
        if (s_Modes[i].w == w && s_Modes[i].h == h)
            return;
    if (s_NumModes < MAX_MODES) {
        s_Modes[s_NumModes].w = w;
        s_Modes[s_NumModes].h = h;
        s_NumModes++;
    }
}

// The 32-bit modes of the adapter, each size one time, smallest first.
static void ListModes(unsigned adapter)
{
    IDirect3D8 *d3d = g_Ghw.m_pD3D;
    D3DDISPLAYMODE m;
    unsigned i, n;

    s_NumModes = 0;
    if (!d3d)
        return;
    if (adapter >= d3d->GetAdapterCount())
        adapter = 0;
    n = d3d->GetAdapterModeCount(adapter);
    for (i = 0; i < n; i++)
        if (SUCCEEDED(d3d->EnumAdapterModes(adapter, i, &m))
            && (m.Format == D3DFMT_X8R8G8B8 || m.Format == D3DFMT_A8R8G8B8))
            AddMode(m.Width, m.Height);
    s_DeskW = GetSystemMetrics(SM_CXSCREEN);
    s_DeskH = GetSystemMetrics(SM_CYSCREEN);
    if (SUCCEEDED(d3d->GetAdapterDisplayMode(adapter, &m))) {
        s_DeskW = m.Width;
        s_DeskH = m.Height;
    }
    // the desktop is always a mode (a window or a borderless window can
    // use it when the adapter gives no list)
    AddMode(s_DeskW, s_DeskH);
    if (!s_NumModes)
        AddMode(640, 480);
    qsort(s_Modes, s_NumModes, sizeof(DISPMODE), ModeCmp);
}

static int FindMode(int w, int h)
{
    int i;

    for (i = 0; i < s_NumModes; i++)
        if (s_Modes[i].w == w && s_Modes[i].h == h)
            return i + 1;
    return 0;
}

int display_SetResolutions(int adapter, int cur)
{
    int i;

    if (!g_Ghw.m_pD3D)
        return cur;
    ListModes(adapter);
    i = 0;
    if (g_Display.width && g_Display.height)
        i = FindMode(g_Display.width, g_Display.height);
    if (!i)
        i = FindMode(s_DeskW, s_DeskH);
    if (!i)
        i = s_NumModes;
    return i;
}

int display_NumModes(void)
{
    return s_NumModes;
}

int display_ModeSize(int index, int *w, int *h)
{
    if (index < 1 || index > s_NumModes) {
        *w = s_DeskW ? s_DeskW : 640;
        *h = s_DeskH ? s_DeskH : 480;
        return 0;
    }
    *w = s_Modes[index - 1].w;
    *h = s_Modes[index - 1].h;
    return 1;
}

int display_NextMode(int index, int step)
{
    if (!s_NumModes)
        return index;
    index += step < 0 ? -1 : 1;
    if (index < 1)
        index = s_NumModes;
    else if (index > s_NumModes)
        index = 1;
    return index;
}

void display_SelectMode(int index)
{
    int w, h;

    if (display_ModeSize(index, &w, &h)) {
        g_Display.width = w;
        g_Display.height = h;
    }
}

// The text of the button of the resolution (a STRINGPRIM of nlib.h: a
// name of 32 bytes, an index, the text, the hot key).
static struct {
    char name[32];
    int index;
    char *text;
    int hot;
} s_ResString;
static char s_ResText[32];
static void *s_ResFn;

void display_SetResButton(void *fn, int index)
{
    int w, h;

    s_ResFn = fn;
    display_ModeSize(index, &w, &h);
    sprintf(s_ResText, "%ix%i", w, h);
    s_ResString.text = s_ResText;
    s_ResString.hot = -1;
}

void *display_ResString(void *fn, void *str)
{
    if (fn && fn == s_ResFn && s_ResString.text)
        return &s_ResString;
    return str;
}

// ---------------------------------------------------------------------
// The window

// The styles of the modes: a full screen and a borderless window have no
// frame; a window has a title and a frame.
#define STYLE_FRAME (WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX)
#define STYLE_KEEP  (WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN)

void display_SetWindowStyle(void *hwnd, int windowed)
{
    HWND wnd = (HWND)hwnd;
    LONG style = GetWindowLong(wnd, GWL_STYLE) & STYLE_KEEP;

    if (windowed == DISPLAY_WINDOW)
        style |= WS_OVERLAPPED | STYLE_FRAME;
    else
        style |= WS_POPUP;
    SetWindowLong(wnd, GWL_STYLE, style);
}

void display_PlaceWindow(void *hwnd, int w, int h, int windowed)
{
    HWND wnd = (HWND)hwnd;
    RECT r;
    RECT work;
    int sw, sh;

    // the primary monitor (the headers of VC6 have no multi-monitor API)
    sw = GetSystemMetrics(SM_CXSCREEN);
    sh = GetSystemMetrics(SM_CYSCREEN);
    if (windowed == DISPLAY_BORDERLESS) {
        // the whole monitor: Direct3D scales the back buffer to it
        SetWindowPos(wnd, HWND_TOP, 0, 0, sw, sh, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        return;
    }
    if (windowed != DISPLAY_WINDOW)
        return;
    if (!SystemParametersInfo(SPI_GETWORKAREA, 0, &work, 0))
        SetRect(&work, 0, 0, sw, sh);
    // a client area of w x h, in the centre of the work area (not above
    // its top left corner)
    SetRect(&r, 0, 0, w, h);
    AdjustWindowRect(&r, GetWindowLong(wnd, GWL_STYLE), FALSE);
    {
        // a client that does not fit in the work area becomes smaller, with
        // the same aspect (Present scales the back buffer to it, and
        // display_MapMouse scales the mouse)
        int fw = (r.right - r.left) - w;
        int fh = (r.bottom - r.top) - h;
        int aw = (work.right - work.left) - fw;
        int ah = (work.bottom - work.top) - fh;

        if (aw > 0 && ah > 0 && (w > aw || h > ah)) {
            if (w * ah > h * aw) {
                h = h * aw / w;
                w = aw;
            } else {
                w = w * ah / h;
                h = ah;
            }
        }
        w += fw;
        h += fh;
    }
    r.left = work.left + ((work.right - work.left) - w) / 2;
    r.top = work.top + ((work.bottom - work.top) - h) / 2;
    if (r.left < work.left)
        r.left = work.left;
    if (r.top < work.top)
        r.top = work.top;
    SetWindowPos(wnd, HWND_NOTOPMOST, r.left, r.top, w, h, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
}

long display_MapMouse(long pos)
{
    RECT r;
    int x, y, cw, ch, bw, bh;

    if (!g_Ghw.m_pDevice || !g_Ghw.m_pp.Windowed)
        return pos;
    if (!GetClientRect(g_Ghw.m_pp.hDeviceWindow, &r))
        return pos;
    cw = r.right - r.left;
    ch = r.bottom - r.top;
    bw = g_Ghw.m_pp.BackBufferWidth;
    bh = g_Ghw.m_pp.BackBufferHeight;
    if (cw <= 0 || ch <= 0 || (cw == bw && ch == bh))
        return pos;
    x = (short)LOWORD(pos) * bw / cw;
    y = (short)HIWORD(pos) * bh / ch;
    return MAKELONG((short)x, (short)y);
}

// ---------------------------------------------------------------------
// The filters

// The caps of the device for the filters, read one time for each device.
static IDirect3DDevice8 *s_CapsDev;
static int s_MaxAniso;

void display_SetFilter(void *device, int stage, int f)
{
    IDirect3DDevice8 *dev = (IDirect3DDevice8 *)device;
    D3DCAPS8 caps;
    int a = g_Display.aniso;

    if (f == D3DTEXF_LINEAR && a > 1) {
        if (dev != s_CapsDev) {
            s_CapsDev = dev;
            s_MaxAniso = 1;
            if (SUCCEEDED(dev->GetDeviceCaps(&caps))
                && (caps.TextureFilterCaps & D3DPTFILTERCAPS_MINFANISOTROPIC))
                s_MaxAniso = caps.MaxAnisotropy;
        }
        if (a > s_MaxAniso)
            a = s_MaxAniso;
        if (a > 1) {
            dev->SetTextureStageState(stage, D3DTSS_MAXANISOTROPY, a);
            dev->SetTextureStageState(stage, D3DTSS_MINFILTER, D3DTEXF_ANISOTROPIC);
            dev->SetTextureStageState(stage, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
            dev->SetTextureStageState(stage, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);
            return;
        }
    }
    dev->SetTextureStageState(stage, D3DTSS_MINFILTER, f);
    dev->SetTextureStageState(stage, D3DTSS_MAGFILTER, f);
    dev->SetTextureStageState(stage, D3DTSS_MIPFILTER, D3DTEXF_POINT);
}

// ---------------------------------------------------------------------
// The 2D layers

extern GVertexBuffer g_VB;              // glib.cpp: the 2D vertices
static int s_2DOn;
static float s_2DX;
static void *s_LockData;

void display_Begin2D(int dx)
{
    s_2DOn = dx != 0;
    s_2DX = (float)dx;
}

void display_End2D(void)
{
    s_2DOn = 0;
}

void display_Locked(void *vb, void *data)
{
    s_LockData = vb == &g_VB ? data : 0;
}

void display_Unlocking(void *vb, unsigned count)
{
    GVERTEXDATA *v;
    unsigned i;

    if (!s_2DOn || vb != &g_VB || !s_LockData)
        return;
    v = (GVERTEXDATA *)s_LockData;
    for (i = 0; i < count; i++)
        v[i].x += s_2DX;
    s_LockData = 0;
}

// ---------------------------------------------------------------------
// The wide screen

float g_StretchAspect;

float display_Aspect(float w, float h)
{
    float a;

    if (g_StretchAspect > 0)
        return g_StretchAspect;
    if (w <= 0 || h <= 0)
        return 1.0f;
    a = w / h * 0.75f;
    return a > 1.0f ? a : 1.0f;
}

int display_PlayerFov(int mission)
{
    if (g_Display.fov)
        return g_Display.fov << 16;
    return mission;
}

int display_Width43(int w, int h)
{
    int w43 = h * 4 / 3;

    return w43 < w ? w43 : w;
}

// The dark ring around the lens of the scope goes to 1.5 times the
// radius: on a 4:3 screen past the corners, on a wide screen not. Thus at
// least to the corners (cx, cy: the centre, also the half size).
float display_ScopeOuter(float r, float cx, float cy)
{
    float d = (float)sqrt(cx * cx + cy * cy) + 2.0f;

    return r > d ? r : d;
}

// The loading screens (the picture of the mission, the bar, the texts,
// "click to continue"): with menus_4x3 they are 4:3 in the centre, as the
// menus. display_Load43(1) puts all the points of the HUD units in the
// 4:3 centre until display_Load43(0); it returns the old state.
static int s_Load43;

int display_Load43(int on)
{
    int old = s_Load43;

    s_Load43 = on && g_Display.menus43;
    return old;
}

void display_LoadRect(int *rect, int w, int h)
{
    int w43 = display_Width43(w, h);

    rect[0] = 0;
    rect[1] = 0;
    rect[2] = w;
    rect[3] = h;
    if (g_Display.menus43 && w43 < w) {
        rect[0] = (w - w43) / 2;
        rect[2] = rect[0] + w43;
    }
}

// The HUD: 1024 x 768 units. Retail scales x by w / 1024 and y by h / 768:
// on a wide screen the HUD is wider. Here both use h / 768, and a point
// keeps its place to the nearest edge: the left third of the units to the
// left edge of the screen, the right third to the right edge, the centre
// to the centre (hud_4x3: all to the centre, but 0 and 1024 stay at the
// edges of the screen, thus a full-screen picture stays full screen).
void display_HudPoint(int w, int h, int *x, int *y)
{
    int w43 = h * 4 / 3;
    int u = *x;

    *y = (h * *y + 0x180) / 768;
    if (w <= w43 + 1) {
        *x = (w * u + 0x180) / 1024;
        return;
    }
    if (!s_Load43 && (u <= 0 || u >= 1024))
        *x = u <= 0 ? (w43 * u + 0x180) / 1024 : w + (w43 * (u - 1024) + 0x180) / 1024;
    else if (g_Display.hud43 || s_Load43 || (u >= 1024 / 3 && u <= 2048 / 3))
        *x = (w - w43) / 2 + (w43 * u + 0x180) / 1024;
    else if (u < 1024 / 3)
        *x = (w43 * u + 0x180) / 1024;
    else
        *x = w - (w43 * (1024 - u) + 0x180) / 1024;
}

void display_HudPointInv(int w, int h, int *x, int *y)
{
    int w43 = h * 4 / 3;
    int px = *x;
    int l, r;

    *y = *y * 768 / h;
    if (w <= w43 + 1) {
        *x = (px << 10) / w;
        return;
    }
    l = (w - w43) / 2;
    r = w - w43;
    if (g_Display.hud43 || s_Load43 || (px >= l + w43 / 3 && px <= l + w43 * 2 / 3))
        *x = ((px - l) << 10) / w43;
    else if (px < w43 / 3)
        *x = (px << 10) / w43;
    else
        *x = ((px - r) << 10) / w43;
}

void display_MenuScale(int w, int h, float *sx, float *sy, float *mx, float *my)
{
    int w43 = w;

    if (g_Display.menus43)
        w43 = display_Width43(w, h);
    g_MnuOffsetX = (w - w43) / 2;
    *sx = (float)w43 * 0.00125f;
    *sy = (float)h * (1.0f / 600.0f);
    *mx = 800.0f / (float)w43;
    *my = 600.0f / (float)h;
}

void display_FitMovie(float *r, int mw, int mh)
{
    float w = r[2] - r[0];
    float h = r[3] - r[1];
    float fw, fh;

    if (!g_Display.movies43 || mw <= 0 || mh <= 0 || w <= 0 || h <= 0)
        return;
    fw = h * mw / mh;
    fh = h;
    if (fw > w) {
        fw = w;
        fh = w * mh / mw;
    }
    r[0] += (w - fw) * 0.5f;
    r[1] += (h - fh) * 0.5f;
    r[2] = r[0] + fw;
    r[3] = r[1] + fh;
}

#endif /* DFSRC_MODERN */
