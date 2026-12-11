/*
 * medtiler.c: the tiler page of the editor, the options of the view, the
 * entry point (WinMain) and the start of the game with the mission.
 *
 * Range e08 has the functions 0x430700..0x4312a0 of this file. The file
 * possibly starts in range e07 (the functions before 0x430700 use the
 * "Tiler" tab too). The trigger texts start at 0x4312a0 (a new run of
 * strings and tables at 0x4ab490).
 */
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <string.h>
#include <process.h>

/* The options that the editor keeps (the preferences). */
typedef struct MedOpts {
    int x0;                     /* 0x0 */
    int x4;                     /* 0x4 */
    int v[20];                  /* 0x8: the values of the options of the view */
    char recent[10][256];       /* 0x58: the recent files */
} MedOpts;

/* The main object of the editor (one global, g_8498380). */
typedef struct MedWnd {
    char pad0[0x20];
    HWND hwnd;                  /* 0x20 */
    char pad24[0x70 - 0x24];
    HMENU hmenu;                /* 0x70 */
    char pad74[0x758684 - 0x74];
    int x758684;                /* 0x758684 */
    char pad758688[0x76cb78 - 0x758688];
    int x76cb78[13];            /* 0x76cb78: by g_849833c */
    char x76cbac[7][64];        /* 0x76cbac: the tile file names, by g_849833c */
    char pad76cd6c[0x76d0e0 - 0x76cd6c];
    MedOpts *opts;              /* 0x76d0e0 */
} MedWnd;

/* An image of 32-bit pixels. */
typedef struct MedImage {
    char pad0[0x20];
    short w;                    /* 0x20 */
    short h;                    /* 0x22 */
    int x24;                    /* 0x24 */
    void *bits;                 /* 0x28 */
} MedImage;

/* An object of the map (0x17c bytes). */
typedef struct MedObj {
    int x0;                     /* 0x0 */
    int x4;                     /* 0x4 */
    int type;                   /* 0x8 */
    char pad[0x17c - 0xc];
} MedObj;

/* A map (0x1951ec8 bytes). */
typedef struct MedMap {
    char pad0[0x15c1380];
    MedObj objs[1];             /* 0x15c1380 */
    char pad15c14fc[0x18b0500 - 0x15c14fc];
    int numSel;                 /* 0x18b0500 */
    int sel[1];                 /* 0x18b0504 */
    char pad18b0508[0x1951ec8 - 0x18b0508];
} MedMap;

/* the calls of other ranges and of the shared files */
char *med_444c60(char *section, char *key);             /* 0x444c60 (textbin.c): a text */
void med_444f70(char *name, char *ext);                 /* 0x444f70: set the extension */
void med_41bda0(HWND hwnd);                             /* 0x41bda0 (e02): set up the file dialog */
int med_41bea0(HWND hwnd, char *path, char *title);     /* 0x41bea0 (e02): the open file dialog */
void med_4258a0(int tiles, char *name);                 /* 0x4258a0 (e07): load the tiles */
void med_43d350(MedMap *m, int obj);                    /* 0x43d350: remove an object */
void *med_48f680(int size);                             /* 0x48f680 (fastmem.c copy) */
void fmem_SysFree(void *p);                             /* 0x48f6c0 */
void med_42ab70(void);                                  /* 0x42ab70 */
int med_42c9d0(MedWnd *w, HINSTANCE inst, HINSTANCE prev,
               LPSTR cmd, int show, char *buf);         /* 0x42c9d0: the start of the editor */
void med_42d110(MedWnd *w);                             /* 0x42d110: the end of the editor */
int file_Exists(char *name);                            /* 0x48fa60 */

extern char g_567f60[];                 /* 0x567f60: the filter of the file dialog */
extern int g_849833c;                   /* 0x849833c: the current map */
extern OPENFILENAMEA g_8c09aa0;         /* 0x8c09aa0 */
extern char g_8c098a0[256];             /* 0x8c098a0: a path */
extern char g_8c099a0[];                /* 0x8c099a0: a file title */
extern HWND g_8bf0520;                  /* 0x8bf0520: the tab control */
extern MedMap g_38a25a0[];              /* 0x38a25a0: the maps */
extern unsigned int g_8498300;          /* 0x8498300: the flags of the view */
extern int g_8498330;                   /* 0x8498330 */
extern int g_8498334;                   /* 0x8498334 */
extern int g_8498338;                   /* 0x8498338 */
extern MedWnd g_8498380;                /* 0x8498380: the editor */
extern int g_8bf09f8;                   /* 0x8bf09f8: start the game at the end */
extern int g_8bf09fc;                   /* 0x8bf09fc */

/* 0x430700: select the tile file of the current map. */
void med_430700(MedWnd *w)
{
    int n;

    sprintf(g_567f60, "%s%c%s%c%c",
            med_444c60("File I/O", "TILER_FILTER_DES"), 0,
            med_444c60("File I/O", "TILER_FILTER_EXT"), 0, 0);
    med_41bda0(w->hwnd);
    g_8c09aa0.lpstrFilter = g_567f60;
    strcpy(g_8c098a0, w->x76cbac[g_849833c]);
    med_444f70(g_8c098a0, "til");
    g_8c099a0[0] = 0;
    while (1) {
        if (!med_41bea0(w->hwnd, g_8c098a0, g_8c099a0))
            break;
        n = 0;
        if (!strchr(g_8c099a0, '.'))
            n = 4;
        if (strlen(g_8c099a0) + n >= 32) {
            MessageBoxA(w->hwnd,
                        med_444c60("Dialog Message", "ERROR_NAMETOOLONG"),
                        med_444c60("Dialog Message", "ERROR"), 0);
            continue;
        }
        strcpy(w->x76cbac[g_849833c], g_8c098a0);
        med_4258a0(w->x76cb78[g_849833c], w->x76cbac[g_849833c]);
        break;
    }
}

/* 0x430880 */
int med_430880(MedWnd *w)
{
    if (w && w->x76cb78[g_849833c])
        return w->x758684;
    return 0;
}

/* 0x4308b0: name the tiler tab and remove the objects of the other kind. */
void med_4308b0(MedWnd *w)
{
    TCITEMA item;
    MedMap *m;
    MedObj *o;
    int i;

    m = &g_38a25a0[g_849833c];
    if (w && w->x76cb78[g_849833c]) {
        item.mask = TCIF_TEXT;
        item.iImage = -1;
        item.pszText = "Tiler";
        SendMessageA(g_8bf0520, TCM_SETITEMA, 2, (LPARAM)&item);
        for (i = 0; i < m->numSel; i++) {
            o = &m->objs[m->sel[i]];
            if (w->x76cb78[g_849833c] && w->x758684) {
                if (o->type == 0x65 && o->x0 >= 3)
                    continue;
            } else {
                if (o->type != 0x65 || o->x0 < 3)
                    continue;
            }
            med_43d350(m, m->sel[i--]);
        }
        return;
    }
    item.mask = TCIF_TEXT;
    item.iImage = -1;
    item.pszText = "Tiler";
    SendMessageA(g_8bf0520, TCM_SETITEMA, 2, (LPARAM)&item);
}

/* 0x4309d0: draw an image. */
void med_4309d0(MedImage *img, HDC dc, int x, int y, int w, int h)
{
    BITMAPINFO *bmi;

    if (!img->bits)
        return;
    bmi = (BITMAPINFO *)med_48f680(sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD));
    memset(bmi, 0, sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD));
    bmi->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi->bmiHeader.biWidth = img->w;
    bmi->bmiHeader.biHeight = -img->h;
    bmi->bmiHeader.biPlanes = 1;
    bmi->bmiHeader.biBitCount = 32;
    bmi->bmiHeader.biCompression = BI_RGB;
    bmi->bmiHeader.biSizeImage = 0;
    bmi->bmiHeader.biXPelsPerMeter = 1000;
    bmi->bmiHeader.biYPelsPerMeter = 1000;
    bmi->bmiHeader.biClrUsed = 0;
    bmi->bmiHeader.biClrImportant = 0;
    StretchDIBits(dc, x, y, w, h, 0, 0, img->w, img->h, img->bits, bmi,
                  DIB_RGB_COLORS, SRCCOPY);
    fmem_SysFree(bmi);
}

void med_430f10(MedWnd *w);

/* 0x430a80: set the options of the view from the preferences. */
void med_430a80(MedWnd *w)
{
    MENUITEMINFOA mii;
    char *s;
    int i, v;

    if (!w)
        return;
    g_8498300 = 0x3f3e7e;
    med_430f10(&g_8498380);
    for (i = 0; i < 20; i++) {
        v = w->opts->v[i];
        switch (i) {
        case 0:
            g_8498330 = v;
            CheckDlgButton(w->hwnd, 0x410, v);
            break;
        case 1:
            g_8498334 = v;
            CheckDlgButton(w->hwnd, 0x3f7, v);
            break;
        case 2:
            if (v)
                g_8498300 |= 0x2000;
            else
                g_8498300 &= ~0x2000;
            CheckDlgButton(w->hwnd, 0x41a, v);
            break;
        case 3:
            if (v)
                g_8498300 |= 0x800000;
            else
                g_8498300 &= ~0x800000;
            CheckDlgButton(w->hwnd, 0x404, v);
            break;
        case 4:
            if (v > 0) {
                g_8498338 = v;
                med_42ab70();
            }
            break;
        case 5:
            if (v)
                g_8498300 |= 0x1000;
            else
                g_8498300 &= ~0x1000;
            CheckDlgButton(w->hwnd, 0x419, v);
            break;
        case 6:
            if (v)
                g_8498300 |= 0x200;
            else
                g_8498300 &= ~0x200;
            CheckDlgButton(w->hwnd, 0x418, v);
            break;
        case 7:
            if (v)
                g_8498300 |= 0x2;
            else
                g_8498300 &= ~0x2;
            CheckDlgButton(w->hwnd, 0x3f9, v);
            break;
        case 8:
            if (v)
                g_8498300 |= 0x8;
            else
                g_8498300 &= ~0x8;
            CheckDlgButton(w->hwnd, 0x3fa, v);
            break;
        case 9:
            if (v)
                g_8498300 |= 0x20;
            else
                g_8498300 &= ~0x20;
            CheckDlgButton(w->hwnd, 0x3fb, v);
            break;
        case 10:
            if (v)
                g_8498300 |= 0x40;
            else
                g_8498300 &= ~0x40;
            CheckDlgButton(w->hwnd, 0x3fc, v);
            break;
        case 11:
            if (v)
                g_8498300 |= 0x4;
            else
                g_8498300 &= ~0x4;
            CheckDlgButton(w->hwnd, 0x3fd, v);
            break;
        case 12:
            if (v)
                g_8498300 |= 0x10;
            else
                g_8498300 &= ~0x10;
            CheckDlgButton(w->hwnd, 0x3fe, v);
            break;
        case 13:
            if (v)
                g_8498300 |= 0x800;
            else
                g_8498300 &= ~0x800;
            CheckDlgButton(w->hwnd, 0x411, v);
            break;
        case 14:
            if (v)
                g_8498300 |= 0x200000;
            else
                g_8498300 &= ~0x200000;
            CheckDlgButton(w->hwnd, 0x412, v);
            break;
        case 15:
            if (v)
                g_8498300 |= 0x400;
            else
                g_8498300 &= ~0x400;
            CheckDlgButton(w->hwnd, 0x414, v);
            break;
        case 16:
            if (v)
                g_8498300 |= 0x20000;
            else
                g_8498300 &= ~0x20000;
            CheckDlgButton(w->hwnd, 0x3ff, v);
            break;
        case 17:
            if (v)
                g_8498300 |= 0x40000;
            else
                g_8498300 &= ~0x40000;
            CheckDlgButton(w->hwnd, 0x400, v);
            break;
        case 18:
            if (v)
                g_8498300 |= 0x10000;
            else
                g_8498300 &= ~0x10000;
            CheckDlgButton(w->hwnd, 0x401, v);
            break;
        case 19:
            g_8bf09fc = v;
            CheckDlgButton(w->hwnd, 0x402, v);
            break;
        }
    }
    mii.cbSize = sizeof(mii);
    mii.fMask = MIIM_ID | MIIM_TYPE;
    mii.fType = MFT_STRING;
    for (i = 0; i < 10; i++)
        RemoveMenu(GetSubMenu(g_8498380.hmenu, 0), 0x800e + i, 0);
    for (i = 0; i < 10; i++) {
        s = w->opts->recent[i];
        if (s && *s) {
            mii.dwTypeData = s;
            mii.cch = strlen(s);
            mii.wID = 0x800e + i;
            InsertMenuItemA(GetSubMenu(g_8498380.hmenu, 0), i + 7, TRUE, &mii);
        }
    }
}

/* 0x430f10: keep the options of the view in the preferences. */
void med_430f10(MedWnd *w)
{
    int i, v;

    if (w) {
    for (i = 0; i < 20; i++) {
        switch (i) {
        case 0: v = g_8498330; break;
        case 1: v = g_8498334; break;
        case 2: v = (g_8498300 >> 13) & 1; break;
        case 3: v = (g_8498300 >> 23) & 1; break;
        case 4: v = g_8498338; break;
        case 5: v = (g_8498300 >> 12) & 1; break;
        case 6: v = (g_8498300 >> 9) & 1; break;
        case 7: v = (g_8498300 >> 1) & 1; break;
        case 8: v = (g_8498300 >> 3) & 1; break;
        case 9: v = (g_8498300 >> 5) & 1; break;
        case 10: v = (g_8498300 >> 6) & 1; break;
        case 11: v = (g_8498300 >> 2) & 1; break;
        case 12: v = (g_8498300 >> 4) & 1; break;
        case 13: v = (g_8498300 >> 11) & 1; break;
        case 14: v = (g_8498300 >> 21) & 1; break;
        case 15: v = (g_8498300 >> 10) & 1; break;
        case 16: v = (g_8498300 >> 17) & 1; break;
        case 17: v = (g_8498300 >> 18) & 1; break;
        case 18: v = (g_8498300 >> 16) & 1; break;
        case 19: v = g_8bf09fc; break;
        }
        w->opts->v[i] = v;
    }
    }
}

/* 0x4310a0 */
int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show)
{
    MSG msg;
    char buf[256];
    int ret;

    buf[0] = 0;
    med_42c9d0(&g_8498380, inst, prev, cmd, show, buf);
    buf[0] = 0;
    while (1) {
        if (PeekMessageA(&msg, 0, 0, 0, PM_NOREMOVE)) {
            if (!GetMessageA(&msg, 0, 0, 0))
                break;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    if (!&g_8498380)
        ret = 1;
    else
        ret = g_8bf09f8 ? 2 : 0;
    med_42d110(&g_8498380);
    if (ret == 2) {
        Sleep(1000);
        if (file_Exists("df4nl.exe"))
            _spawnl(_P_NOWAIT, "df4nl.exe", "df4nl.exe", "", "/mission", "__med.bms", 0);
        else if (file_Exists("necronl.exe"))
            _spawnl(_P_NOWAIT, "necronl.exe", "necronl.exe", "", "/mission", "__med.bms", 0);
        else if (file_Exists("df4.exe"))
            _spawnl(_P_NOWAIT, "df4.exe", "df4.exe", "", "/mission", "__med.bms", 0);
        else if (file_Exists("necro.exe"))
            _spawnl(_P_NOWAIT, "necro.exe", "necro.exe", "", "/mission", "__med.bms", 0);
    }
    return ret;
}

/* 0x431250: remove the part of the path up to the last character c[0]. */
char *med_431250(char *path, char *c)
{
    int i;

    for (i = strlen(path); i >= 0; i--)
        if (path[i] == *c)
            break;
    if (i >= 0)
        strcpy(path, &path[i + 1]);
    return path;
}
