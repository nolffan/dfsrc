// mnucursor.cpp -- the in-game browser of the menus (ibrowse): its
// callbacks (the cursors, the picture of the browser in a button), the
// start and the end of the browser; the sensitivity of the mouse.
// Reconstructed for dfsrc from dfbhd.exe (0x4e1a60..0x4e28d0). The name of
// the file is ours. It starts at 0x4e1a60: initibrowse (0x4e21f0) gives
// 0x4e1a60, 0x4e1a70, browse_SetCursor and browse_ResetCursor to the browser.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "menu.h"
#include "display.h"

// DFSRC_LC: dfbhdlc.exe has no browser. Of this file it has only the
// globals and the sensitivity of the mouse.
#ifndef DFSRC_LC
// 0x4e1a60: a callback of the browser.
void browse_Unknown4e1a60(void)
{
    g_a78f9c++;
}

// 0x4e1a70: a callback of the browser.
void browse_Unknown4e1a70(void)
{
    g_a78fa0 = 1;
    g_a78f9c++;
}

// 0x4e1a90: the cursor that the browser asks for.
void browse_SetCursor(int type)
{
    switch (type) {
    case 0:
        cursor_Set("HAND_CURSOR");
        break;
    case 1:
        cursor_Set("IBAR_CURSOR");
        break;
    case 2:
        cursor_Set("HOURGLASS_CURSOR");
        break;
    default:
        cursor_Set("CURSOR_1");
        break;
    }
}

// 0x4e1ae0
void browse_ResetCursor(void)
{
    cursor_Set("CURSOR_1");
}

// 0x4e1af0: copies the picture of the browser into the image of its
// button (with the mutex of the menus).
int browse_UpdateImage(void)
{
    IMAGEPRIM *img;

    if (!g_BrowsePixels)
        return 0;
    if (!g_MenuMutex)
        return 0;
    img = g_BrowseButton->img;
    if (!img)
        return 0;
    if (!img->gimage)
        return 0;
    if (WaitForSingleObject(g_MenuMutex, 1))
        return 0;
    if (g_BrowsePixels) {
        ibrowse_Render(g_BrowsePixels);
        GImage_CreateFrames(g_BrowseButton->img->gimage, g_BrowsePixels, g_BrowseW, g_BrowseH,
                            g_BrowseH, 0x600, 0x40000);
    }
    ReleaseMutex(g_MenuMutex);
    return 1;
}
#endif // DFSRC_LC

extern char g_LocalAddr[];                                   // 0x9dda50 (client.cpp)
extern char g_LocalPort[];                                   // 0x9dda70
extern char g_9dda90[];                                      // 0x9dda90
extern char g_MasterAddr[];                                  // 0x9ddab0
extern char g_MasterPort[];                                  // 0x9ddad0
extern char g_MasterKey[];                                   // 0x9ddaf0
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_9f218c;                                         // 0x9f218c
extern int g_Replay;                                         // 0x9f2190
extern int g_9f2194;                                         // 0x9f2194
extern int g_MissionsOver;                                   // 0x9f52bc
extern int g_aa7a48;                                         // 0xaa7a48
extern int g_aa7a4c;                                         // 0xaa7a4c

// The globals of this file (menu.h; .bss 0xa78f18..0xa78fa4).
unsigned int g_a78f18;                                       // 0xa78f18
unsigned int g_BrowseShift;                                  // 0xa78f1c (the next global is at 0xa78f24)
int g_a78f20;                                                // 0xa78f20 (not used)
int g_a78f24;                                                // 0xa78f24
int g_a78f28;                                                // 0xa78f28, the browser is open
int g_a78f2c;                                                // 0xa78f2c
int g_a78f30;                                                // 0xa78f30 (mnupost.cpp; the next global is at 0xa78f40)
void *g_BrowsePixels;                                        // 0xa78f40
BUTTONPRIM *g_BrowseButton;                                  // 0xa78f44
int g_BrowseX;                                               // 0xa78f48
int g_BrowseY;                                               // 0xa78f4c
int g_BrowseW;                                               // 0xa78f50
int g_BrowseH;                                               // 0xa78f54
char g_a78f58[0x40];                                         // 0xa78f58, the screen after the login
int g_a78f98;                                                // 0xa78f98, the update runs
int g_a78f9c;                                                // 0xa78f9c (menu.h; mnupost.cpp and 0x4e1a60 use it)
int g_a78fa0;                                                // 0xa78fa0 (menu.h)
extern "C" {
unsigned int Crc32(char *p, int n);                          // 0x4c6010 (tokfile.cpp)
void Unknown4b8fb0(void);                                    // 0x4b8fb0
void ibrowse_OpenURL(char *url);                               // 0x56f1a8 (IBrowse.dll): the browser opens the address
void ibrowse_GetMetaValue(char *name, char *value, int size);       // 0x56f1ae (IBrowse.dll): a meta value of the page
void ibrowse_GetTitle(char *title);                             // 0x56f1b4 (IBrowse.dll): the title of the page
void ibrowse_Wake(void);                                    // 0x56f1cc
void ibrowse_InitEx2(int width, int height, int bytes);        // 0x56f1d8 (IBrowse.dll): the size of the picture
}
void browse_ParseLogin(char *url, char *nk, char *port, char *ck, char *ni, char *np, char *bk, int size); // 0x4e1e50

#ifndef DFSRC_LC
// 0x4e1b90: the title of the page of the browser: "UC=" starts the update
// (a retail bug: the command line is made, but not run), "UK=" compares
// the CRC of df3.cmd with its value and opens the page GOODCRC or BADCRC,
// "NK=" is the login of NovaWorld: the multiplayer game starts.
int Unknown4e1b90(void)
{
    char title[0x100] = "";
    char good[0x400];
    char bad[0x400];
    char *p;
    HANDLE h;
    DWORD size, read;
    char *buf;
    unsigned int crc;
    int fail;

    ibrowse_GetTitle(title);
    if (strstr(title, "UC=")) {
        if (!g_a78f98) {
            g_a78f98 = 1;
            sprintf(title, "update.exe %lu /force /log", g_hWnd);
            if (!g_af65550) {
                g_a78f98 = 0;
                ShowWindow(g_hWnd, SW_RESTORE);
            }
        }
        txt_SetBuffer("tNWTitle", "NW", 0x80, menus_TextDone, menus_TextDone);
        return 1;
    }
    p = strstr(title, "UK=");
    if (p) {
        fail = 1;
        sscanf(p + 3, "%x", &crc);
        bad[0] = 0;
        good[0] = 0;
        ibrowse_GetMetaValue("GOODCRC", good, 0x400);
        ibrowse_GetMetaValue("BADCRC", bad, 0x400);
        h = CreateFile("df3.cmd", GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
        if (h != INVALID_HANDLE_VALUE) {
            size = GetFileSize(h, 0);
            if (size != (DWORD)-1) {
                buf = (char *)malloc(size);
                if (buf) {
                    ReadFile(h, buf, size, &read, 0);
                    if (size == read && crc == Crc32(buf, size))
                        fail = 0;
                    free(buf);
                }
            }
            CloseHandle(h);
        }
        if (fail) {
            if (bad[0])
                ibrowse_OpenURL(bad);
            return 1;
        }
        if (good[0])
            ibrowse_OpenURL(good);
        return 1;
    }
    if (strstr(title, "NK=")) {
        ibrowse_EnableRender(0);
        g_Multiplayer = 1;
        g_9f2194 = 1;
        g_Replay = 0;
        g_9f218c = 1;
        g_MissionsOver = 0;
        Unknown4b8fb0();
        browse_ParseLogin(title, g_LocalAddr, g_LocalPort, g_9dda90, g_MasterAddr, g_MasterPort, g_MasterKey, 0x20);
        g_aa7a4c = 0;
        g_aa7a48 = 0;
        g_a34718 = g_Menus.top;
        ScreenGoto(g_a78f58);
        if (g_CurMenu->unknown2c)
            g_CurMenu->unknown2c();
        return 1;
    }
    return 1;
}

// 0x4e1e50: the login of NovaWorld from the address that the browser
// opens: "NK=" (the key and ":port", coded with a key text), "CK=" (coded),
// "NI=", "NP=" and "BK=", each up to the next '&'.
void browse_ParseLogin(char *url, char *nk, char *port, char *ck, char *ni, char *np, char *bk, int size)
{
    char key[0x80];
    char *p;
    char *c;
    int len;
    int i;

    len = strlen(url);
    memset(nk, 0, size);
    memset(port, 0, size);
    memset(ck, 0, size);
    memset(ni, 0, size);
    memset(np, 0, size);
    memset(bk, 0, size);
    sprintf(key, "diheijefhgcdjcgcjcfbd");
    p = strstr(url, "NK=");
    if (!p)
        return;
    p += strlen("NK=");
    for (i = 0; *p != '&' && p < url + len; i++)
        nk[i] = *p++ - key[i] + '0';
    c = strstr(nk, ":");
    if (c) {
        sprintf(port, "%s", c + 1);
        *c = 0;
    }
    sprintf(key, "cfhdcegjigecjehcgjdhe");
    p = strstr(url, "CK=");
    if (!p)
        return;
    p += strlen("CK=");
    for (i = 0; *p != '&' && p < url + len; i++)
        ck[i] = *p++ - key[i] + '0';
    p = strstr(url, "NI=");
    if (!p)
        return;
    p += strlen("NI=");
    for (i = 0; *p != '&' && p < url + len; i++)
        ni[i] = *p++;
    p = strstr(url, "NP=");
    if (!p)
        return;
    p += strlen("NP=");
    for (i = 0; *p != '&' && p < url + len; i++)
        np[i] = *p++;
    p = strstr(url, "BK=");
    if (!p)
        return;
    p += strlen("BK=");
    for (i = 0; *p != '&' && p < url + len; i++)
        bk[i] = *p++;
}
#endif // DFSRC_LC

// 0x4e2730: the scroll bar "MSense_slider": the sensitivity of the mouse
// (4..0x1ff).
int MSense_slider(SCROLLPRIM *s, int pos)
{
    char buf[12];

    if (pos == -1) {
        s->pos = g_Pilot->unknown23f8 - 4;
        return 0x1fb;
    }
#ifdef DFSRC_MODERN
    if (g_Pilot->unknown23f8 != pos + 4) {  // the stored value (RETAIL_BUGS.md)
#else
    if (g_Pilot->unknown23f8 != pos) {
#endif
        g_Pilot->unknown23f8 = pos + 4;
        sprintf(buf, "%3i", g_Pilot->unknown23f8);
        txt_SetText(s->button, buf);
    }
    return 0;
}

// 0x4e27b0: the buttons "MSense_up" and "MSense_dn".
void MSense_up(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, atoi(b->param1));
        g_Pilot->unknown23f8 = b->scroll->pos + 4;
    }
}

// 0x4e2800: the scroll bar "SMSense_slider".
int SMSense_slider(SCROLLPRIM *s, int pos)
{
    char buf[12];

    if (pos == -1) {
        s->pos = g_Pilot->unknown2430;
        return 0xff;
    }
    if (g_Pilot->unknown2430 != pos) {
        g_Pilot->unknown2430 = pos;
        sprintf(buf, "%3i", g_Pilot->unknown2430);
        txt_SetText(s->button, buf);
    }
    return 0;
}

// 0x4e2880: the buttons "SMSense_up" and "SMSense_dn".
void SMSense_up(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, atoi(b->param1));
        g_Pilot->unknown2430 = b->scroll->pos;
    }
}

#ifndef DFSRC_LC
// 0x4e20a0: reads a page of the browser (startup.htm) into a new buffer:
// the two characters of key replace the first copy of the text key + 2.
// Without the file, a page of the error.
void browse_ReadPage(char *name, char *key, char **buf, DWORD *size)
{
    int ok = 0;
    HANDLE h;
    DWORD n;
    DWORD got;
    char *p;

    h = CreateFile(name, GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (h != INVALID_HANDLE_VALUE) {
        n = GetFileSize(h, 0);
        *buf = (char *)malloc(n + 0x800);
        *size = n;
        ReadFile(h, *buf, n, &got, 0);
        if (got == n) {
            (*buf)[n] = 0;
            p = strstr(*buf, key + 2);
            if (p) {
                p[0] = key[0];
                p[1] = key[1];
            }
            *size = strlen(*buf);
            ok = 1;
        } else
            free(*buf);
        CloseHandle(h);
        if (ok)
            return;
    }
    *buf = _strdup("<HTML>\n<BODY>\n<H1>Fatal Error</H1>\nCannot locate or parse STARTUP.HTM\n</BODY>\n</HTML>\n");
    *size = strlen(*buf);
}

// 0x4e21a0: the keys of the menus while the browser is open (the low byte
// the virtual key, the high byte the character); not Escape.
int browse_Key(int key)
{
    unsigned char c;

    c = ((unsigned char *)&key)[1];
    if (c == 0x1b)
        return 0;
    ibrowse_OnKeyDown(key & 0xff);
    if (c)
        ibrowse_OnChar(c);
    ibrowse_OnKeyUp(key & 0xff);
    return 1;
}

// 0x4e21f0: the screen "initibrowse": the browser in the button
// "NWBrowser" (a picture of half the size when it is wider than 1024), its
// callbacks and cursors, and its first page: startup.htm with the key of
// CC.BIN (or "usqq"), written to lstartup.htm. The data of the screen is
// the screen after the login.
void initibrowse(SCREENITEM *s)
{
    WNDPRIM *w;
    int n;
    int *p;
    char key[5];
    int ok;
    HANDLE h;
    DWORD got;

    g_a78f18 = 0;
    mouse_AddHandler(browse_Mouse, &g_a78f18);
    g_ButtonKeyFunc = browse_Key;
    strcpy(g_a78f58, s->u.cb.data);
    g_BrowseButton = button_Find("NWBrowser");
    if (g_BrowseButton) {
        cursor_MakeImage((MNUPICTURE *)g_BrowseButton);
        g_BrowseButton->img->frames = 1;
        g_BrowseW = (int)(atoi(g_BrowseButton->param1) * g_MnuScaleX + 0.5);
        g_BrowseH = (int)(atoi(g_BrowseButton->param2) * g_MnuScaleY + 0.5);
        g_BrowseShift = 0;
        if (g_BrowseW > 0x400) {
            g_BrowseShift = 1;
            g_BrowseW >>= 1;
            g_BrowseH >>= 1;
        }
        w = wnd_Find(g_BrowseButton->wnd);
        if (w) {
            g_BrowseX = w->x;
            g_BrowseY = w->y;
        } else {
            g_BrowseX = 0;
            g_BrowseY = 0;
        }
        g_BrowsePixels = fmem_AllocNamed(g_BrowseW * g_BrowseH * 4, 4, 0, "ibrowse");
        if (g_BrowsePixels) {
            memset(g_BrowsePixels, 0, g_BrowseW * g_BrowseH * 4);
            n = g_BrowseH * g_BrowseW;
            p = (int *)g_BrowsePixels;
            while (n-- > 0)
                *p++ = 0x431300;
            GImage_CreateFrames(g_BrowseButton->img->gimage, g_BrowsePixels, g_BrowseW, g_BrowseH,
                                g_BrowseH, 0x600, 0);
        }
    }
    g_a78f2c = 1;
    ibrowse_InitEx2(g_BrowseW, g_BrowseH, 4);
    ibrowse_EnableRender(1);
    ibrowse_SetCallback(5, browse_Unknown4e1a60);
    ibrowse_SetCallback(1, browse_Unknown4e1a70);
    ibrowse_SetCallback(2, (void (*)(void))browse_SetCursor);
    ibrowse_SetCallback(3, browse_ResetCursor);
    cursor_Set("HAND_CURSOR");
    cursor_Set("IBAR_CURSOR");
    cursor_Set("HOURGLASS_CURSOR");
    cursor_Set("CURSOR_1");
    ibrowse_Wake();
    g_a78f30 = 1;
    memset(key, 0, sizeof(key));
    ok = 0;
    h = CreateFile("CC.BIN", GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (h != INVALID_HANDLE_VALUE) {
        if (GetFileSize(h, 0) >= 4) {
            ReadFile(h, key, 4, &got, 0);
            if (got == 4)
                ok = 1;
        }
        CloseHandle(h);
    }
    if (!ok)
        strcpy(key, "usqq");
    {
        char *buf;
        DWORD size;

        browse_ReadPage("startup.htm", key, &buf, &size);
        h = CreateFile("lstartup.htm", GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, 0);
        if (h != INVALID_HANDLE_VALUE) {
            WriteFile(h, buf, size, &size, 0);
            free(buf);
            CloseHandle(h);
        }
    }
    ibrowse_OpenURL("file://lstartup.htm");
    g_a78f24 = 0;
    g_a78f28 = 1;
}

// 0x4e2580: the screen "uninitibrowse".
void uninitibrowse(void)
{
    g_a78f28 = 0;
    mouse_AddHandler(NULL, &g_a78f18);
    g_ButtonKeyFunc = NULL;
    ibrowse_EnableRender(0);
    ibrowse_SetCallback(5, NULL);
    ibrowse_SetCallback(1, NULL);
    ibrowse_SetCallback(2, NULL);
    ibrowse_SetCallback(3, NULL);
    ibrowse_Sleep();
    if (WaitForSingleObject(g_MenuMutex, INFINITE) == 0) {
        fmem_Free(g_BrowsePixels);
        g_BrowsePixels = NULL;
        ReleaseMutex(g_MenuMutex);
    }
    menus_Unknown4e92a0();
}

// 0x4e2610: the mouse handler of the browser: the position in the
// picture of the browser and the buttons.
void browse_Mouse(UINT event, int buttons)
{
    int x;
    int y;
    int f;

    if (!g_BrowseW || !g_BrowseH)
        return;
#ifdef DFSRC_MODERN
    x = (int)(((int)((g_MouseX - g_MnuOffsetX) * g_MouseScaleX) - g_BrowseX) * g_MnuScaleX + 0.5);
#else
    x = (int)(((int)(g_MouseX * g_MouseScaleX) - g_BrowseX) * g_MnuScaleX + 0.5);
#endif
    y = (int)(((int)(g_MouseY * g_MouseScaleY) - g_BrowseY) * g_MnuScaleY + 0.5);
    f = 0;
    switch (event) {
    case 1:
        f = 0x10;
        if (buttons & 1)
            f = 0x11;
        if (buttons & 2)
            f |= 4;
        break;
    case 2:
        f = 1;
        break;
    case 8:
        f = 4;
        break;
    case 4:
        f = 2;
        break;
    case 16:
        f = 8;
        break;
    }
    if (g_BrowseShift > 0) {
        x >>= g_BrowseShift;
        y >>= g_BrowseShift;
    }
    ibrowse_OnMouse(x, y, f);
}
#endif // DFSRC_LC
