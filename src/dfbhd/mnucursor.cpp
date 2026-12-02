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
        Unknown56f19c(g_BrowsePixels);
        GImage_CreateFrames(g_BrowseButton->img->gimage, g_BrowsePixels, g_BrowseW, g_BrowseH,
                            g_BrowseH, 0x600, 0x40000);
    }
    ReleaseMutex(g_MenuMutex);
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

// 0x4e2730: the scroll bar "MSense_slider": the sensitivity of the mouse
// (4..0x1ff).
int MSense_slider(SCROLLPRIM *s, int pos)
{
    char buf[12];

    if (pos == -1) {
        s->pos = g_Pilot->unknown23f8 - 4;
        return 0x1fb;
    }
    if (g_Pilot->unknown23f8 != pos) {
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
    Unknown56f1c6(key & 0xff);
    if (c)
        Unknown56f1c0(c);
    Unknown56f1ba(key & 0xff);
    return 1;
}

// 0x4e2580: the screen "uninitibrowse".
void uninitibrowse(void)
{
    g_a78f28 = 0;
    mouse_AddHandler(NULL, &g_a78f18);
    g_ButtonKeyFunc = NULL;
    Unknown56f1a2(0);
    Unknown56f1d2(5, NULL);
    Unknown56f1d2(1, NULL);
    Unknown56f1d2(2, NULL);
    Unknown56f1d2(3, NULL);
    Unknown56f1de();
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
    x = (int)(((int)(g_MouseX * g_MouseScaleX) - g_BrowseX) * g_MnuScaleX + 0.5);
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
    Unknown56f1e4(x, y, f);
}
