/* ibrowse.cpp -- IBrowse.dll: DllMain, the 43 exports (IBrowse.def) and
 * the error log _iberr.txt. 0x10015ca0..0x10016663 in the retail DLL.
 *
 * The game (dfbhd.exe, mnucursor.cpp and menus.cpp) uses InitEx2,
 * EnableRender, SetCallback, Wake, Sleep, OpenURL, Render, OnMouse, the
 * key events, GetTitle, GetMetaValue and the cookies (docs/IBROWSE.md).
 */
#include <stdio.h>
#include "ibrowse.h"

#define IBEXPORT extern "C"

HINSTANCE g_hInstance;                  /* 0x10048610 */
CBrowser *g_Browser;                    /* 0x10048614 */
extern HANDLE g_hWakeEvent;             /* 0x10048638 */
extern int g_NoWakeEvent;               /* 0x1004863c */
extern void (*g_Callbacks[8])(void);    /* 0x1004864c */
extern int g_Sleeping;                  /* 0x1004866c */
int g_RenderOff = 1;                    /* 0x10044094 */
int g_FirstInit = 1;                    /* 0x10044098 */

/* the empty functions of the release build (all one function, 0x10012710) */
void ibmem_Init(void);
void ibmem_Dump(const char *file);
void ibmem_Shutdown(void);

void ibcache_Init(void);                /* 0x10014940 */
void ibcache_Flush(void);               /* 0x10014f40 */
void ibcache_Shutdown(void);            /* 0x10014e30 */
void ibcookie_Init(void);               /* 0x10013860 */
int ibcfg_Load(void);                   /* 0x1001b300 */
void ibcfg_Save(void);                  /* 0x1001cc30 */
void ibnovax_Init(void);                /* 0x10016f70 */
void ibnovax_Shutdown(void);            /* 0x10016fb0 */
int ibnovax_Scan(const char *dir);      /* 0x100170f0 */

void ib_ErrOpen(void);
void ib_ErrClose(void);

/* 0x10015ca0 */
BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID reserved)
{
    switch (reason)
    {
    case DLL_PROCESS_ATTACH:
        g_hInstance = hinst;
        ibmem_Init();
        ib_ErrOpen();
        return TRUE;
    case DLL_PROCESS_DETACH:
        ibmem_Dump("allocdmp.txt");
        ibmem_Shutdown();
        ib_ErrClose();
        break;
    }
    return TRUE;
}

/* 0x10015cf0 */
IBEXPORT int ibrowse_InitEx(HWND hwnd, int width, int height, int flags)
{
    IBSURFACE s;

    if (width <= 0)
        return 0;
    if (height <= 0)
        return 0;
    s.height = height;
    s.width = width;
    if (flags & 2)
    {
        s.bits = 8;
        s.pitch = width;
    }
    else
    {
        s.bits = 32;
        s.pitch = width * 4;
    }
    s.unknown10 = 0;
    s.rmask = 0xff0000;
    s.gmask = 0xff00;
    s.bmask = 0xff;
    if (g_FirstInit)
    {
        ibcache_Init();
        ibcookie_Init();
        if (ibcfg_Load() < 0)
            return -1;
        ibnovax_Init();
        if (ibnovax_Scan("novax/") < 0)
            CreateDirectoryA("novax/", 0);
        g_NoWakeEvent = 0;
        if (flags & 4)
            g_NoWakeEvent = 1;
        g_Browser = new CBrowser;
        if (!g_Browser)
            return -1;
        g_FirstInit = 0;
    }
    g_Browser->Stop();
    g_Browser->SetSize(width, height, &s);
    g_RenderOff = 0;
    return 1;
}

/* 0x10015e30 */
IBEXPORT int ibrowse_InitEx2(int width, int height, int flags)
{
    IBSURFACE s;

    s.height = height;
    s.width = width;
    s.pitch = width * 4;
    s.bits = 32;
    s.unknown10 = 0;
    s.rmask = 0xff0000;
    s.gmask = 0xff00;
    s.bmask = 0xff;
    if (g_FirstInit)
    {
        ibcache_Init();
        ibcookie_Init();
        ibcfg_Load();
        ibnovax_Init();
        if (ibnovax_Scan("novax/") < 0)
            CreateDirectoryA("novax/", 0);
        g_NoWakeEvent = 0;
        if (flags & 4)
            g_NoWakeEvent = 1;
        g_Browser = new CBrowser;
        if (!g_Browser)
            return E_FAIL;
        g_FirstInit = 0;
    }
    g_Browser->Stop();
    g_Browser->SetSize(width, height, &s);
    g_RenderOff = 0;
    return 1;
}

/* 0x10015f30 */
IBEXPORT int ibrowse_Sleep(void)
{
    if (!g_Sleeping)
    {
        ibcfg_Save();
        g_Browser->Stop();
        g_Sleeping = 1;
        return 0;
    }
    return E_FAIL;
}

/* 0x10015f60: the configuration is read again; the callbacks stay. */
IBEXPORT int ibrowse_Wake(void)
{
    if (g_Sleeping)
    {
        void (*cb0)(void) = g_Callbacks[0];
        void (*cb1)(void) = g_Callbacks[1];
        void (*cb2)(void) = g_Callbacks[2];
        void (*cb3)(void) = g_Callbacks[3];
        void (*cb4)(void) = g_Callbacks[4];
        void (*cb5)(void) = g_Callbacks[5];
        void (*cb6)(void) = g_Callbacks[6];
        void (*cb7)(void) = g_Callbacks[7];
        ibcfg_Load();
        g_Callbacks[0] = cb0;
        g_Callbacks[1] = cb1;
        g_Callbacks[2] = cb2;
        g_Callbacks[3] = cb3;
        g_Callbacks[4] = cb4;
        g_Callbacks[5] = cb5;
        g_Callbacks[6] = cb6;
        g_Callbacks[7] = cb7;
        g_Browser->Stop();
        g_Sleeping = 0;
        return 0;
    }
    return E_FAIL;
}

/* 0x10016020 */
IBEXPORT void ibrowse_SetSize(int width, int height)
{
    IBSURFACE s;

    if (g_Browser)
    {
        s.height = height;
        s.width = width;
        s.pitch = width * 4;
        s.bits = 32;
        s.unknown10 = 0;
        s.rmask = 0xff0000;
        s.gmask = 0xff00;
        s.bmask = 0xff;
        g_Browser->SetSize(width, height, &s);
    }
}

/* 0x10016090 */
IBEXPORT int ibrowse_SetCallback(int which, void (*fn)(void))
{
    return ibrowse_SetCallbackFn(which, fn);
}

/* 0x100160a0 */
IBEXPORT int ibrowse_GetColor(void)
{
    return 0;
}

/* 0x100160b0 */
IBEXPORT void ibrowse_OpenURL(const char *url)
{
    if (g_Browser)
        g_Browser->OpenURL(url);
}

/* 0x100160d0 */
IBEXPORT int ibrowse_Invalidate2(int all)
{
    if (!g_Browser)
        return E_FAIL;
    return g_Browser->Invalidate(all);
}

/* 0x100160f0 */
IBEXPORT void ibrowse_Render(void *pixels)
{
    if (g_Browser)
    {
        g_Browser->Render(pixels, 0, 0);
        if (!g_NoWakeEvent)
            SetEvent(g_hWakeEvent);
    }
}

/* 0x10016120 */
IBEXPORT void ibrowse_RenderEx(void *pixels, void *pal, int palsize)
{
    if (g_Browser)
    {
        g_Browser->Render(pixels, pal, palsize);
        if (!g_NoWakeEvent)
            SetEvent(g_hWakeEvent);
    }
}

/* 0x10016160 */
IBEXPORT int ibrowse_RenderEx2(void *pixels, RECT *rc)
{
    int r;

    if (!g_Browser)
        return E_FAIL;
    r = g_Browser->RenderRect(pixels, rc);
    if (!g_NoWakeEvent)
        SetEvent(g_hWakeEvent);
    return r;
}

/* 0x100161a0 */
IBEXPORT int ibrowse_GetInvalidRect(RECT *rc, int flags)
{
    if (!g_Browser)
        return E_FAIL;
    return g_Browser->GetInvalidRect(rc, flags);
}

/* 0x100161c0 */
IBEXPORT void ibrowse_GetCookieValue(char *name, char *buf, int size)
{
    if (g_Browser)
        g_Browser->GetCookieValue(name, buf, size);
}

/* 0x100161e0 */
IBEXPORT int ibrowse_GetCookieBufferSize(char *name)
{
    int size;

    if (!g_Browser)
        return 0;
    size = 0;
    g_Browser->GetCookieBuffer(name, 0, &size);
    return size;
}

/* 0x10016210 */
IBEXPORT int ibrowse_GetCookieBufferData(char *name, char *buf, int size)
{
    if (!g_Browser)
        return 0;
    return g_Browser->GetCookieBuffer(name, buf, &size);
}

/* 0x10016240 */
IBEXPORT void ibrowse_GetMetaValue(char *name, char *buf, int size)
{
    if (g_Browser)
        g_Browser->GetMetaValue(name, buf, size);
}

/* 0x10016260 */
IBEXPORT void ibrowse_GetTitle(char *buf)
{
    unsigned size = 0x7fffffff;

    if (g_Browser)
        g_Browser->GetTitle(buf, &size);
}

/* 0x10016290 */
IBEXPORT int ibrowse_GetTitleEx(char *buf, unsigned *size)
{
    if (!g_Browser)
        return E_FAIL;
    return g_Browser->GetTitle(buf, size);
}

/* 0x100162b0 */
IBEXPORT void ibrowse_Stop(void)
{
    g_Browser->StopAndBack();
}

/* 0x100162c0 */
IBEXPORT void ibrowse_Prev(void)
{
    g_Browser->Prev();
}

/* 0x100162d0 */
IBEXPORT void ibrowse_Next(void)
{
    g_Browser->Next();
}

/* 0x100162e0 */
IBEXPORT int ibrowse_OnMouse(int x, int y, int type)
{
    if (!g_Browser)
        return E_FAIL;
    return g_Browser->PostMouse(x, y, type);
}

/* 0x10016310 */
IBEXPORT int ibrowse_OnKey(int key, int type)
{
    if (!g_Browser)
        return E_FAIL;
    return g_Browser->PostKey(key, type);
}

/* 0x10016330 */
IBEXPORT void ibrowse_EnableRender(int on)
{
    g_RenderOff = on == 0;
}

/* 0x10016350 */
IBEXPORT void ibrowse_Invalidate(void)
{
    if (g_Browser)
        g_Browser->Invalidate(0);
}

/* 0x10016370 */
IBEXPORT void ibrowse_OnLMouseDrag(int x, int y)
{
    if (g_Browser)
        g_Browser->OnMouse(x, y, 0x11);
}

/* 0x10016390 */
IBEXPORT void ibrowse_OnRMouseDrag(int x, int y)
{
    if (g_Browser)
        g_Browser->OnMouse(x, y, 0x14);
}

/* 0x100163b0 */
IBEXPORT void ibrowse_OnMouseMove(int x, int y)
{
    int type;

    if (g_Browser)
    {
        type = 0x10;
        if (GetKeyState(VK_LBUTTON) < 0)
            type = 0x11;
        else if (GetKeyState(VK_RBUTTON) < 0)
            type = 0x14;
        g_Browser->OnMouse(x, y, type);
    }
}

/* 0x10016400 */
IBEXPORT void ibrowse_OnLMouseDown(int x, int y)
{
    if (g_Browser)
        g_Browser->OnMouse(x, y, 1);
}

/* 0x10016420 */
IBEXPORT void ibrowse_OnRMouseDown(int x, int y)
{
    if (g_Browser)
        g_Browser->OnMouse(x, y, 4);
}

/* 0x10016440 */
IBEXPORT void ibrowse_OnLMouseUp(int x, int y)
{
    if (g_Browser)
        g_Browser->OnMouse(x, y, 2);
}

/* 0x10016460 */
IBEXPORT void ibrowse_OnRMouseUp(int x, int y)
{
    if (g_Browser)
        g_Browser->OnMouse(x, y, 8);
}

/* 0x10016480 */
IBEXPORT void ibrowse_OnKeyDown(int key)
{
    if (g_Browser)
        g_Browser->OnKey(key, 0x20);
}

/* 0x100164a0 */
IBEXPORT void ibrowse_OnKeyUp(int key)
{
    if (g_Browser)
        g_Browser->OnKey(key, 0x40);
}

/* 0x100164c0 */
IBEXPORT void ibrowse_OnSysKeyDown(int key)
{
    if (g_Browser)
        g_Browser->OnKey(key, 0x80);
}

/* 0x100164e0 */
IBEXPORT void ibrowse_OnSysKeyUp(int key)
{
    if (g_Browser)
        g_Browser->OnKey(key, 0x100);
}

/* 0x10016500 */
IBEXPORT void ibrowse_OnChar(int c)
{
    if (g_Browser)
        g_Browser->OnKey(c, 0x200);
}

/* 0x10016520 */
IBEXPORT int ibrowse_Init(HWND hwnd, int width, int height)
{
    return ibrowse_InitEx(hwnd, width, height, 1);
}

/* 0x10016540 */
IBEXPORT void ibrowse_ShutDown(void)
{
    g_Sleeping = 0;
    g_RenderOff = 1;
    g_FirstInit = 1;
    if (g_Browser)
    {
        delete g_Browser;
        g_Browser = 0;
    }
    ibcache_Flush();
    ibcache_Shutdown();
    ibcfg_Save();
    ibnovax_Shutdown();
}

/* the exports that do nothing (folded into 0x10012710) */
IBEXPORT void ibrowse_OnCancel(void)
{
}

IBEXPORT void ibrowse_SetColor(void)
{
}

IBEXPORT void ibrowse_SetPrefValue(void)
{
}
