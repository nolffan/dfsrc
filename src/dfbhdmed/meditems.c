/*
 * meditems.c: the item selection on the 2D map, the grid, the coordinate
 * conversion, and the dialogs of the mission (centre, status, general
 * information, items).
 *
 * The functions are in the order of retail (0x401000..).
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* The structures */

/* One item of the mission (0x17c bytes) */
typedef struct MEDITEM {
    int unknown0;                       /* +0x0 */
    int unknown4;                       /* +0x4 */
    int type;                           /* +0x8 */
    int x;                              /* +0xc (fixed 24.8) */
    int y;                              /* +0x10 (fixed 24.8) */
    int z;                              /* +0x14 (fixed 24.8) */
    int facing;                         /* +0x18 (degrees) */
    char unknown1c[0xd8 - 0x1c];
    int def;                            /* +0xd8: the object definition */
    char unknowndc[0x108 - 0xdc];
    int unknown108;                     /* +0x108 */
    char unknown10c[0x17c - 0x10c];
} MEDITEM;

#define MAXMEDITEMS 8096

/* One mission (0x1951ec8 bytes) */
typedef struct MEDMISSION {
    char unknown0[0x15c137c];
    int numItems;                       /* +0x15c137c */
    MEDITEM items[MAXMEDITEMS];         /* +0x15c1380 */
    int numSel;                         /* +0x18b0500: the number of selected items */
    int sel[MAXMEDITEMS];               /* +0x18b0504: the selected items */
    char unknown18b8384[0x1951ec8 - 0x18b8384];
} MEDMISSION;

/* An AI type of a mission (0x24 bytes) */
typedef struct MEDAITYPE {
    char name[0x20];                    /* +0x0 */
    int unknown20;                      /* +0x20 */
} MEDAITYPE;

/* A bitmap of a button (0x2c bytes) */
typedef struct MEDBITMAP {
    int unknown0[11];
} MEDBITMAP;

/* The application data (0x425ae0 gives it) */
typedef struct MEDAPP {
    char unknown0[0x18];
    HINSTANCE hInst;                    /* +0x18 */
    int unknown1c;                      /* +0x1c */
    HWND hWnd;                          /* +0x20 */
    char unknown24[0x758670 - 0x24];
    int unknown758670[2];               /* +0x758670 */
    char unknown758678[0x758688 - 0x758678];
    int numAiTypes[2];                  /* +0x758688 */
    MEDAITYPE aiTypes[2][255];          /* +0x758690 */
    char unknown75ce48[0x76cb78 - 0x75ce48];
    int unknown76cb78[2];               /* +0x76cb78 */
    HWND unknown76cb80;                 /* +0x76cb80 */
    char unknown76cb84[0x76cf14 - 0x76cb84];
    MEDBITMAP buttons[4];               /* +0x76cf14 */
} MEDAPP;

/* An entry of the object definitions (0x358 bytes) */
typedef struct MEDOBJDEF {
    char unknown0[0x20];
    int unknown20;                      /* +0x20 */
    int flags;                          /* +0x24 */
    int itemClass;                      /* +0x28 */
    char unknown2c[0x9c - 0x2c];
    char *unknown9c;                    /* +0x9c */
    char unknowna0[0x358 - 0xa0];
} MEDOBJDEF;

/* An entry of the object groups (0x94 bytes) */
typedef struct MEDOBJGROUP {
    char name[0x80];                    /* +0x0 */
    int count;                          /* +0x80 */
    char unknown84[0x94 - 0x84];
} MEDOBJGROUP;

/* ------------------------------------------------------------------ */
/* The functions and globals of other ranges */

int med_419820(MEDMISSION *m, int item);            /* 0x419820: the item is shown */
void med_418ef0(MEDMISSION *m, int item, int on);   /* 0x418ef0: select an item */
void med_4198d0(void);                              /* 0x4198d0: draw the map again */
MEDAPP *med_425ae0(void);                           /* 0x425ae0 (e07): the application data */
int med_430880(MEDAPP *app);                        /* 0x430880 */
int med_4255f0(int a, int b, int x, int y, int c, int d); /* 0x4255f0 */
int med_42f2f0(MEDAPP *app, int type, int x, int y, int z); /* 0x42f2f0 */
void med_417100(MEDMISSION *m);                     /* 0x417100 */
int med_423a20(char *name);                         /* 0x423a20: find an object group */
int med_43ce10(MEDMISSION *m, int def, int x, int y, int z); /* 0x43ce10: add an item */
void med_42b0c0(void);
void med_424750(HWND hDlg);                         /* 0x424750 */
void med_4309d0(MEDBITMAP *b, HDC hdc, int x, int y, int w, int h); /* 0x4309d0: draw a bitmap */
void med_4257a0(HDC hdc, int a, int n, int x, int y); /* 0x4257a0 (e07) */
void med_42c120(char *p, HDC hdc, int x, int y);    /* 0x42c120 */
void med_420bc0(MEDBITMAP *b);                      /* 0x420bc0: clear a bitmap */
int med_420800(MEDBITMAP *b, char *name);           /* 0x420800: load a bitmap (0 = done) */                              /* 0x42b0c0 */
int *med_443b70(char *model, char *name);           /* 0x443b70: find a point of a model */
BOOL CALLBACK ItemDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
void med_43d280(MEDMISSION *m, int item);           /* 0x43d280 */
void med_43d2e0(MEDMISSION *m, int item);           /* 0x43d2e0 */
int med_43d350(MEDMISSION *m, int item);            /* 0x43d350: the item is selected */
void med_446570(float *a, float *b, float *out);    /* 0x446570: out = a + b */
char *med_444c60(char *section, char *key);         /* 0x444c60: a text of the text file */

extern float g_8c09c04[3];      /* 0x8c09c04: the map origin */
extern float g_8c09c10;         /* 0x8c09c10: the map scale */
extern int g_8c09c24;           /* 0x8c09c24: the map x offset (pixels) */
extern int g_8c09c28;           /* 0x8c09c28: the map y offset (pixels) */
extern float g_8c09c2c;         /* 0x8c09c2c: the map zoom */
extern int g_8498310;           /* 0x8498310: the centre x */
extern int g_8498314;           /* 0x8498314: the centre y */
extern int g_8498334;           /* 0x8498334: snap to the grid */
extern int g_8498338;           /* 0x8498338: the grid size */
extern char g_4bd950[];         /* 0x4bd950: the status text */
extern int g_849833c;           /* 0x849833c: the current mission */
extern MEDOBJGROUP *g_8c082b0;  /* 0x8c082b0: the object groups */
extern MEDOBJDEF *g_8c082c0;    /* 0x8c082c0: the object definitions */
extern int g_8c082c4;           /* 0x8c082c4: the number of object definitions */
extern int g_8c096e4;           /* 0x8c096e4: show all the objects (/SHOWALL) */

/* ------------------------------------------------------------------ */
/* The globals of this file */

char g_4a70d0[100] = { 0 };     /* 0x4a70d0: the name of the object group */
int g_4a7134 = 0;               /* 0x4a7134: the item class */
int g_4a7138 = 0;               /* 0x4a7138: the object group */
int g_4a713c = 0;               /* 0x4a713c: the item type */
int g_4a7140 = 0;               /* 0x4a7140: a random facing (one item) */
int g_4a7144 = 0;               /* 0x4a7144: the item has a height */
float g_4a7148 = 0;             /* 0x4a7148: the height of the item */
int g_4a714c = 0;               /* 0x4a714c: the dialog was cancelled */
int g_4a7150 = 1;               /* 0x4a7150: put items in an area */
int g_4a7154 = 0;               /* 0x4a7154: the number of items in the area */
int g_4a7158 = 1;               /* 0x4a7158: the area is an ellipse */
int g_4a715c = 1;               /* 0x4a715c: a random facing (area) */

/* ------------------------------------------------------------------ */

int FindItemAt(MEDMISSION *m, int x, int y);
void SnapToGrid(int *x, int *y);
int ScreenToWorld(int sx, int sy, int *x, int *y, int *z);

static __inline int InRect(int x, int y, int x0, int y0, int x1, int y1)
{
    if (x0 > x1) { x0 ^= x1; x1 ^= x0; x0 ^= x1; }
    if (y0 > y1) { y0 ^= y1; y1 ^= y0; y0 ^= y1; }
    if (x < x0 || x > x1 || y < y0 || y > y1)
        return 0;
    return 1;
}

static __inline void SelectItem(MEDMISSION *m, int i, int select)
{
    if (select) {
        med_43d280(m, i);
        med_418ef0(m, i, 1);
    } else {
        med_43d2e0(m, i);
        med_418ef0(m, i, 0);
    }
}

/* 0x401000 */
void SelectItemsInRect(MEDMISSION *m, int x0, int y0, int x1, int y1, int select)
{
    int i;
    MEDITEM *it;

    for (i = 0; i < m->numItems; i++) {
        it = &m->items[i];
        if (med_419820(m, i)) {
            int sx, sy;

            sx = (int)((int)(((it->x >> 8) - g_8c09c04[0]) * g_8c09c10) * g_8c09c2c + g_8c09c24);
            sy = (int)(g_8c09c28 - (int)(((it->y >> 8) - g_8c09c04[1]) * g_8c09c10) * g_8c09c2c);
            if (med_430880(med_425ae0())) {
                if (it->type == 0x65 && it->unknown0 >= 3 && InRect(sx, sy, x0, y0, x1, y1))
                    SelectItem(m, i, select);
            } else {
                if ((it->type != 0x65 || it->unknown0 < 3) && InRect(sx, sy, x0, y0, x1, y1))
                    SelectItem(m, i, select);
            }
        }
    }
    med_4198d0();
}

/* 0x401250 */
void ToggleItemAt(MEDMISSION *m, int x, int y)
{
    int i;

    i = FindItemAt(m, x, y);
    if (i >= 0) {
        if (med_43d350(m, i) == 1) {
            med_418ef0(m, i, 1);
            med_4198d0();
        } else {
            med_418ef0(m, i, 0);
            med_4198d0();
        }
    }
}

/* 0x4012b0 */
int FindItemAt(MEDMISSION *m, int x, int y)
{
    int i;
    MEDITEM *it;
    __int64 best;
    int found;

    best = 0x20000;
    found = -1;
    for (i = 0; i < m->numItems; i++) {
        it = &m->items[i];
        if (med_419820(m, i)) {
            __int64 dx, dy;
            __int64 d;

            dx = (int)(((it->x >> 8) - g_8c09c04[0]) * g_8c09c10 * g_8c09c2c + g_8c09c24) - x;
            dy = (int)(g_8c09c28 - ((it->y >> 8) - g_8c09c04[1]) * g_8c09c10 * g_8c09c2c) - y;
            d = dx * dx + dy * dy;
            if (med_430880(med_425ae0())) {
                if (it->type == 0x65 && it->unknown0 >= 3 && d < best) {
                    best = d;
                    found = i;
                }
            } else {
                if ((it->type != 0x65 || it->unknown0 < 3) && d < best) {
                    best = d;
                    found = i;
                }
            }
        }
    }
    return found;
}

static __inline int GridRound(int v)
{
    int r;

    if (v > 0)
        return (v + g_8498338 / 2) / g_8498338;
    r = g_8498338 / 2;
    return (v - r) / g_8498338;
}

/* 0x401430 */
/* near: the registers of the grid snap (retail: g in ecx, the half in
   esi, both products after both divisions); and the order of the two
   terms of the ellipse test (retail squares dx first). Tried: other forms
   of the snap, the names of a2 and b2, dx and dy at the top. */
void PlaceItems(MEDMISSION *m, int sx, int sy, int area, int sx2, int sy2)
{
    int x, y, z;
    int r;
    int x1, y1, x2, y2, z2;
    int cx, cy;
    int w, h, wl, wh, hl, hh;
    int i, n;
    float a2, b2;
    float dx, dy;
    char buf[100];
    int *v;

    r = -1;
    if (!ScreenToWorld(sx, sy, &x, &y, &z))
        return;
    if (area && sx == sx2 && sy == sy2)
        area = 0;
    g_4a7150 = area;
    if (g_8498334) {
        x >>= 8;
        y >>= 8;
        x = GridRound(x);
        y = GridRound(y);
        x *= g_8498338;
        y *= g_8498338;
        x <<= 8;
        y <<= 8;
    }
    DialogBoxParamA(med_425ae0()->hInst, MAKEINTRESOURCE(0x1791), med_425ae0()->hWnd, ItemDlgProc, 0);
    if (g_4a714c)
        return;
    if (g_4a7150) {
        ScreenToWorld(sx, sy, &x1, &y1, &z2);
        ScreenToWorld(sx2, sy2, &x2, &y2, &z2);
        if (x2 < x1) { n = x1; x1 = x2; x2 = n; }
        if (y2 < y1) { n = y1; y1 = y2; y2 = n; }
        cx = (x1 + x2) >> 1;
        w = x2 - x1;
        cy = (y1 + y2) >> 1;
        wh = w & 0xffff0000;
        if (wh < 0x10000)
            wh = 0x10000;
        wl = w & 0xffff;
        if (wl < 1)
            wl = 1;
        h = y2 - y1;
        hh = h & 0xffff0000;
        if (hh < 0x10000)
            hh = 0x10000;
        hl = h & 0xffff;
        if (hl < 1)
            hl = 1;
        for (i = 0; i < g_4a7154; i++) {
            x = x1 + (rand() << 1) % wl + (rand() << 16) % wh;
            y = y1 + (rand() << 1) % hl + (rand() << 16) % hh;
            if (g_4a7158) {
                float a, b;

                a = (w >> 1) * (1.0f / 65536.0f);
                b = (h >> 1) * (1.0f / 65536.0f);
                b2 = b * b;
                a2 = a * a;
                while (1) {
                    dx = (x - cx) * (1.0f / 65536.0f);
                    dy = (y - cy) * (1.0f / 65536.0f);
                    if (dx * dx / a2 + dy * dy / b2 <= 1.0f)
                        break;
                    x = x1 + (rand() << 1) % wl + (rand() << 16) % wh;
                    y = y1 + (rand() << 1) % hl + (rand() << 16) % hh;
                }
            }
            if (g_4a7134 == 0x65) {
                if (g_4a713c >= 3) {
                    x &= 0xffff0000;
                    y &= 0xffff0000;
                    r = med_4255f0(med_425ae0()->unknown76cb78[g_849833c],
                        med_425ae0()->aiTypes[g_849833c][g_4a713c].unknown20, x, y, 0, 0);
                    if (r < 0)
                        return;
                }
                n = med_42f2f0(med_425ae0(), g_4a713c, x, y, z);
                if (r >= 0)
                    m->items[n].unknown108 = r;
                med_417100(m);
                continue;
            }
            if (g_8c082b0[g_4a7138].count) {
                strcpy(buf, g_4a70d0);
                {
                    char *p = strrchr(buf, '_');
                    if (p)
                        p[1] = 0;
                }
                sprintf(buf, "%s%02i", buf, rand() % g_8c082b0[g_4a7138].count + 1);
                g_4a7138 = med_423a20(buf);
            }
            n = med_43ce10(m, g_8c082c0[g_4a7138].unknown20, x, y, z);
            if (n >= 0) {
                med_42b0c0();
                if (g_4a715c)
                    m->items[n].facing = rand() % 360;
                if (g_8c082c0[m->items[n].def].unknown9c) {
                    v = med_443b70(g_8c082c0[m->items[n].def].unknown9c, "Ground");
                    if (v) {
                        m->items[n].x -= v[0];
                        m->items[n].y -= v[1];
                        m->items[n].z -= v[2];
                    }
                }
            }
        }
        med_417100(m);
        return;
    }
    if (g_4a7134 == 0x65) {
        if (g_4a713c >= 3) {
            x &= 0xffff0000;
            y &= 0xffff0000;
            r = med_4255f0(med_425ae0()->unknown76cb78[g_849833c],
                med_425ae0()->aiTypes[g_849833c][g_4a713c].unknown20, x, y, 0, 0);
            if (r < 0)
                return;
        }
        n = med_42f2f0(med_425ae0(), g_4a713c, x, y, z);
        if (r >= 0)
            m->items[n].unknown108 = r;
        if (g_4a7140)
            m->items[n].facing = rand() % 360;
        med_417100(m);
        return;
    }
    if (g_8c082b0[g_4a7138].count) {
        strcpy(buf, g_4a70d0);
        {
            char *p = strrchr(buf, '_');
            if (p)
                p[1] = 0;
        }
        sprintf(buf, "%s%02i", buf, rand() % g_8c082b0[g_4a7138].count + 1);
        g_4a7138 = med_423a20(buf);
    }
    n = med_43ce10(m, g_8c082c0[g_4a7138].unknown20, x, y, z);
    if (n < 0)
        return;
    med_42b0c0();
    if (g_4a7140)
        m->items[n].facing = rand() % 360;
    if (g_8c082c0[m->items[n].def].unknown9c) {
        v = med_443b70(g_8c082c0[m->items[n].def].unknown9c, "Ground");
        if (v) {
            m->items[n].x -= v[0];
            m->items[n].y -= v[1];
            m->items[n].z -= v[2];
        }
    }
    med_417100(m);
}

/* 0x401c70 */
void SnapToGrid(int *x, int *y)
{
    if (g_8498334) {
        *x >>= 8;
        *y >>= 8;
        *x = GridRound(*x);
        *y = GridRound(*y);
        *x *= g_8498338;
        *y *= g_8498338;
        *x <<= 8;
        *y <<= 8;
    }
}

/* 0x401d00 */
int ScreenToWorld(int sx, int sy, int *x, int *y, int *z)
{
    float in[3];
    float out[3];

    sx -= g_8c09c24;
    in[0] = (float)(int)(sx / g_8c09c2c) / g_8c09c10;
    in[1] = (float)(int)((g_8c09c28 - sy) / g_8c09c2c) / g_8c09c10;
    in[2] = 0;
    med_446570(in, g_8c09c04, out);
    *x = (int)(out[0] * 256.0f);
    *y = (int)(out[1] * 256.0f);
    *z = (int)out[2];
    return 1;
}

#define IDC_CENTERX     0xb54
#define IDC_CENTERY     0xb55
#define IDC_XLABEL      0x4b3
#define IDC_YLABEL      0x4b2

/* 0x401dd0 */
BOOL CALLBACK GetCenterProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char buf[0x12];

    switch (msg) {
    case WM_INITDIALOG:
        SetWindowTextA(hDlg, med_444c60("Dialog Message", "GET_CENTER"));
        SetDlgItemTextA(hDlg, IDC_XLABEL, med_444c60("Dialog Message", "X_COORD"));
        SetDlgItemTextA(hDlg, IDC_YLABEL, med_444c60("Dialog Message", "Y_COORD"));
        SetDlgItemTextA(hDlg, IDCANCEL, med_444c60("Dialog Message", "CANCEL"));
        SetDlgItemTextA(hDlg, IDOK, med_444c60("Dialog Message", "OK"));
        sprintf(buf, "%i", g_8498310 >> 8);
        SetDlgItemTextA(hDlg, IDC_CENTERX, buf);
        sprintf(buf, "%i", g_8498314 >> 8);
        SetDlgItemTextA(hDlg, IDC_CENTERY, buf);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            GetDlgItemTextA(hDlg, IDC_CENTERX, buf, sizeof(buf));
            g_8498310 = atoi(buf) << 8;
            GetDlgItemTextA(hDlg, IDC_CENTERY, buf, sizeof(buf));
            g_8498314 = atoi(buf) << 8;
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

#define IDC_STATUSTEXT  0xe74

/* 0x401f70 */
BOOL CALLBACK StatusProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_INITDIALOG:
        SetWindowTextA(hDlg, med_444c60("Dialog Message", "STATUS"));
        SetDlgItemTextA(hDlg, IDC_STATUSTEXT, g_4bd950);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

#define IDC_ITEMLIST    0xb0e
#define IDC_FACING      0xb10
#define IDC_HEIGHT      0xb12
#define IDC_AREACOUNT   0x3e9
#define IDC_CIRCLE      0x413
#define IDC_RECT        0x414

/* The radio buttons of the item classes, 0xaf0..0xaf8 */
static __inline void GetItemClass(HWND hDlg)
{
    if (IsDlgButtonChecked(hDlg, 0xaf0) == 1)
        g_4a7134 = 9;
    else if (IsDlgButtonChecked(hDlg, 0xaf1) == 1)
        g_4a7134 = 2;
    else if (IsDlgButtonChecked(hDlg, 0xaf2) == 1)
        g_4a7134 = 3;
    else if (IsDlgButtonChecked(hDlg, 0xaf3) == 1)
        g_4a7134 = 5;
    else if (IsDlgButtonChecked(hDlg, 0xaf4) == 1)
        g_4a7134 = 1;
    else if (IsDlgButtonChecked(hDlg, 0xaf5) == 1)
        g_4a7134 = 6;
    else if (IsDlgButtonChecked(hDlg, 0xaf6) == 1)
        g_4a7134 = 10;
    else if (IsDlgButtonChecked(hDlg, 0xaf7) == 1)
        g_4a7134 = 4;
    else if (IsDlgButtonChecked(hDlg, 0xaf8) == 1)
        g_4a7134 = 0x65;
}

/* Fill the item list with the objects of one class */
static __inline void FillItemList(HWND hDlg, int cls)
{
    HWND hList;
    int i, n;

    hList = GetDlgItem(hDlg, IDC_ITEMLIST);
    SendMessageA(hList, LB_RESETCONTENT, 0, 0);
    for (i = 0; i < g_8c082c4; i++) {
        if (g_8c082c0[i].itemClass == cls && (g_8c096e4 || !(g_8c082c0[i].flags & 0x2000))) {
            n = SendMessageA(hList, LB_ADDSTRING, 0, (LPARAM)g_8c082b0[i].name);
            SendMessageA(hList, LB_SETITEMDATA, n, i);
        }
    }
}

/* 0x4050c0 */
/* near: WM_DRAWITEM: retail puts the full call in the IDC_RECT case and
   the IDC_CIRCLE case jumps into it (ours: the reverse; the order of the
   cases and an if/else chain did not change it). WM_PAINT: retail keeps
   hdc on the stack and GetDlgItem in ebp (ours: hdc in ebp; other names
   did not change it). */
BOOL CALLBACK ItemDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    int tab = 0x2d;
    HDC hdc;
    RECT rc;
    RECT wr;
    PAINTSTRUCT ps;
    char buf[0x50];
    char name[0x1f0];
    int sel;
    int i, n;
    int style;
    HWND hList;
    HWND hWnd;
    BOOL ok;

    switch (msg) {
    case WM_DRAWITEM:
        switch (wParam) {
        case IDC_RECT: {
            DRAWITEMSTRUCT *dis = (DRAWITEMSTRUCT *)lParam;
            MEDBITMAP *b;

            n = g_4a7158 == 0;
            GetWindowRect(dis->hwndItem, &wr);
            b = &med_425ae0()->buttons[n];
            if (b)
                med_4309d0(b, dis->hDC, 0, 0, wr.right - wr.left, wr.bottom - wr.top);
            break;
        }
        case IDC_CIRCLE: {
            DRAWITEMSTRUCT *dis = (DRAWITEMSTRUCT *)lParam;
            MEDBITMAP *b;

            n = g_4a7158;
            GetWindowRect(dis->hwndItem, &wr);
            b = &med_425ae0()->buttons[2 + n];
            if (b)
                med_4309d0(b, dis->hDC, 0, 0, wr.right - wr.left, wr.bottom - wr.top);
            break;
        }
        }
        return FALSE;
    case WM_PAINT:
        hdc = BeginPaint(hDlg, &ps);
        GetClientRect(hDlg, &rc);
        sel = SendMessageA(GetDlgItem(hDlg, IDC_ITEMLIST), LB_GETCURSEL, 0, 0);
        if (sel != -1) {
            GetItemClass(hDlg);
            if (med_425ae0()->unknown76cb78[g_849833c] && g_4a7134 == 0x65 && sel >= 3) {
                med_4257a0(hdc, med_425ae0()->unknown76cb78[g_849833c], sel - 3, rc.right - 0xd2, rc.top + 10);
                EndPaint(hDlg, &ps);
                return TRUE;
            }
            g_4a7138 = SendMessageA(GetDlgItem(hDlg, IDC_ITEMLIST), LB_GETITEMDATA, sel, 0);
            if (g_4a7138 != -1)
                med_42c120(g_8c082c0[g_4a7138].unknown2c, hdc, rc.right - 0xd2, rc.top + 10);
        }
        EndPaint(hDlg, &ps);
        return TRUE;
    case WM_INITDIALOG:
        SetDlgItemTextA(hDlg, IDCANCEL, med_444c60("Dialog Message", "CANCEL"));
        med_420bc0(&med_425ae0()->buttons[0]);
        med_420bc0(&med_425ae0()->buttons[1]);
        style = 0;
        if (!med_420800(&med_425ae0()->buttons[0], "rect_up.pcx")) {
            style = BS_OWNERDRAW;
            if (med_420800(&med_425ae0()->buttons[1], "rect_dn.pcx"))
                med_420800(&med_425ae0()->buttons[1], "rect_up.pcx");
        }
        hWnd = CreateWindowExA(0, "button", "RECT", style | 0x4c000000, 0x218, 0xbf, 0x18, 0x18,
            hDlg, (HMENU)IDC_RECT, med_425ae0()->hInst, 0);
        med_425ae0()->unknown76cb80 = hWnd;
        med_420bc0(&med_425ae0()->buttons[2]);
        med_420bc0(&med_425ae0()->buttons[3]);
        style = 0;
        if (!med_420800(&med_425ae0()->buttons[2], "circle_up.pcx")) {
            style = BS_OWNERDRAW;
            if (med_420800(&med_425ae0()->buttons[3], "circle_dn.pcx"))
                med_420800(&med_425ae0()->buttons[3], "circle_up.pcx");
        }
        hWnd = CreateWindowExA(0, "button", "CIRC", style | 0x4c000000, 0x230, 0xbf, 0x18, 0x18,
            hDlg, (HMENU)IDC_CIRCLE, med_425ae0()->hInst, 0);
        med_425ae0()->unknown76cb80 = hWnd;
        SetDlgItemTextA(hDlg, 0x4b4, med_444c60("Dialog Message", "TYPE"));
        SetDlgItemTextA(hDlg, 0xaf0, med_444c60("Dialog Message", "FOLIAGE"));
        SetDlgItemTextA(hDlg, 0xaf1, med_444c60("Dialog Message", "DECORATIONS"));
        SetDlgItemTextA(hDlg, 0xaf2, med_444c60("Dialog Message", "PEOPLE"));
        SetDlgItemTextA(hDlg, 0xaf3, med_444c60("Dialog Message", "BUILDINGS"));
        SetDlgItemTextA(hDlg, 0xaf4, med_444c60("Dialog Message", "VEHICLES"));
        SetDlgItemTextA(hDlg, 0xaf5, med_444c60("Dialog Message", "OBJECTS"));
        SetDlgItemTextA(hDlg, 0xaf6, med_444c60("Dialog Message", "POWERUP"));
        SetDlgItemTextA(hDlg, 0xaf7, med_444c60("Dialog Message", "MARKERS"));
        SetDlgItemTextA(hDlg, 0xaf8, med_444c60("Dialog Message", "MEDFLY"));
        SetDlgItemTextA(hDlg, IDC_FACING, med_444c60("Dialog Message", "RANDOM_FACING"));
        switch (g_4a7134) {
        case 2:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf1);
            SendMessageA(hDlg, WM_COMMAND, 0xaf1, 0);
            break;
        case 3:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf2);
            SendMessageA(hDlg, WM_COMMAND, 0xaf2, 0);
            break;
        case 5:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf3);
            SendMessageA(hDlg, WM_COMMAND, 0xaf3, 0);
            break;
        case 1:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf4);
            SendMessageA(hDlg, WM_COMMAND, 0xaf4, 0);
            break;
        case 6:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf5);
            SendMessageA(hDlg, WM_COMMAND, 0xaf5, 0);
            break;
        case 10:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf6);
            SendMessageA(hDlg, WM_COMMAND, 0xaf6, 0);
            break;
        case 4:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf7);
            SendMessageA(hDlg, WM_COMMAND, 0xaf7, 0);
            break;
        case 0x65:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf8);
            SendMessageA(hDlg, WM_COMMAND, 0xaf8, 0);
            break;
        default:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf0);
            SendMessageA(hDlg, WM_COMMAND, 0xaf0, 0);
            break;
        }
        SendDlgItemMessageA(hDlg, IDC_ITEMLIST, LB_SETTABSTOPS, 1, (LPARAM)&tab);
        sel = SendDlgItemMessageA(hDlg, IDC_ITEMLIST, LB_SETCURSEL, g_4a713c, 0);
        if (sel == -1)
            sel = SendDlgItemMessageA(hDlg, IDC_ITEMLIST, LB_SETCURSEL, 0, 0);
        g_4a7138 = SendMessageA(GetDlgItem(hDlg, IDC_ITEMLIST), LB_GETITEMDATA, sel, 0);
        SendMessageA(GetDlgItem(hDlg, IDC_ITEMLIST), LB_GETTEXT, sel, (LPARAM)name);
        strcpy(g_4a70d0, name);
        CheckDlgButton(hDlg, IDC_FACING, g_4a7140 ? 1 : 0);
        if (g_4a7150) {
            EnableWindow(GetDlgItem(hDlg, IDC_AREACOUNT), TRUE);
            EnableWindow(GetDlgItem(hDlg, IDC_CIRCLE), TRUE);
            EnableWindow(GetDlgItem(hDlg, IDC_RECT), TRUE);
            ShowWindow(GetDlgItem(hDlg, 0x40f), SW_SHOW);
            ShowWindow(GetDlgItem(hDlg, IDC_AREACOUNT), SW_SHOW);
            ShowWindow(GetDlgItem(hDlg, 0x410), SW_SHOW);
            ShowWindow(GetDlgItem(hDlg, IDC_CIRCLE), SW_SHOW);
            ShowWindow(GetDlgItem(hDlg, IDC_RECT), SW_SHOW);
            SetDlgItemInt(hDlg, IDC_AREACOUNT, g_4a7154, FALSE);
            CheckDlgButton(hDlg, IDC_CIRCLE, g_4a7158 ? 1 : 0);
            if (g_4a715c)
                CheckDlgButton(hDlg, IDC_FACING, 1);
            else
                CheckDlgButton(hDlg, IDC_FACING, 0);
            return TRUE;
        }
        EnableWindow(GetDlgItem(hDlg, IDC_AREACOUNT), FALSE);
        EnableWindow(GetDlgItem(hDlg, IDC_CIRCLE), FALSE);
        EnableWindow(GetDlgItem(hDlg, IDC_RECT), FALSE);
        ShowWindow(GetDlgItem(hDlg, 0x40f), SW_HIDE);
        ShowWindow(GetDlgItem(hDlg, IDC_AREACOUNT), SW_HIDE);
        ShowWindow(GetDlgItem(hDlg, 0x410), SW_HIDE);
        ShowWindow(GetDlgItem(hDlg, IDC_CIRCLE), SW_HIDE);
        ShowWindow(GetDlgItem(hDlg, IDC_RECT), SW_HIDE);
        return TRUE;
    case WM_COMMAND:
        GetClientRect(hDlg, &rc);
        rc.left = rc.right - 0xd2;
        rc.right -= 10;
        rc.bottom = rc.top + 0x104;
        rc.top += 10;
        switch (LOWORD(wParam)) {
        case IDC_CIRCLE:
            g_4a7158 = 1;
            return FALSE;
        case IDCANCEL:
            g_4a714c = 1;
            EndDialog(hDlg, 0);
            return TRUE;
        case IDOK:
            med_425ae0()->unknown758670[g_849833c] = 1;
            g_4a714c = 0;
            sel = SendMessageA(GetDlgItem(hDlg, IDC_ITEMLIST), LB_GETCURSEL, 0, 0);
            g_4a713c = sel;
            g_4a7138 = SendMessageA(GetDlgItem(hDlg, IDC_ITEMLIST), LB_GETITEMDATA, sel, 0);
            GetItemClass(hDlg);
            if (g_4a7144) {
                GetDlgItemTextA(hDlg, IDC_HEIGHT, buf, 0x14);
                g_4a7148 = (float)atof(buf);
            } else {
                g_4a7148 = 0;
            }
            SendMessageA(GetDlgItem(hDlg, IDC_ITEMLIST), LB_GETTEXT, sel, (LPARAM)name);
            strcpy(g_4a70d0, name);
            if (g_4a7150)
                g_4a7154 = GetDlgItemInt(hDlg, IDC_AREACOUNT, &ok, FALSE);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDC_RECT:
            g_4a7158 = 0;
            return FALSE;
        case 0xaf2:
            FillItemList(hDlg, 3);
            InvalidateRect(hDlg, &rc, TRUE);
            return TRUE;
        case 0xaf1:
            FillItemList(hDlg, 2);
            InvalidateRect(hDlg, &rc, TRUE);
            return TRUE;
        case 0xaf0:
            FillItemList(hDlg, 9);
            InvalidateRect(hDlg, &rc, TRUE);
            return TRUE;
        case 0xaf3:
            FillItemList(hDlg, 5);
            InvalidateRect(hDlg, &rc, TRUE);
            return TRUE;
        case 0xaf8:
            SendMessageA(GetDlgItem(hDlg, IDC_ITEMLIST), LB_RESETCONTENT, 0, 0);
            for (i = 0; i < med_425ae0()->numAiTypes[g_849833c]; i++)
                SendMessageA(GetDlgItem(hDlg, IDC_ITEMLIST), LB_ADDSTRING, 0,
                    (LPARAM)med_425ae0()->aiTypes[g_849833c][i].name);
            InvalidateRect(hDlg, &rc, TRUE);
            return TRUE;
        case 0xaf4:
            FillItemList(hDlg, 1);
            InvalidateRect(hDlg, &rc, TRUE);
            return TRUE;
        case 0xaf5:
            FillItemList(hDlg, 6);
            InvalidateRect(hDlg, &rc, TRUE);
            return TRUE;
        case IDC_ITEMLIST:
            InvalidateRect(hDlg, &rc, TRUE);
            return TRUE;
        case 0xaf6:
            FillItemList(hDlg, 10);
            InvalidateRect(hDlg, &rc, TRUE);
            return TRUE;
        case 0xaf7:
            FillItemList(hDlg, 4);
            InvalidateRect(hDlg, &rc, TRUE);
            return TRUE;
        case IDC_FACING:
            if (g_4a7150)
                g_4a715c = IsDlgButtonChecked(hDlg, IDC_FACING) == 1;
            else
                g_4a7140 = IsDlgButtonChecked(hDlg, IDC_FACING) == 1;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

/* 0x406490 */
void ShowItemControls(HWND hDlg, MEDMISSION *m, int sub)
{
    int i;
    int v;

    ShowWindow(GetDlgItem(hDlg, 0x4cc), 0x5);
    ShowWindow(GetDlgItem(hDlg, 0x3f9), 0x5);
    ShowWindow(GetDlgItem(hDlg, 0xfd2), 0x5);
    EnableWindow(GetDlgItem(hDlg, 0xfd2), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0x4cf), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0xfcd), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x4cf), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0xfcd), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x402), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x402), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x407), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x41b), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x400), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x404), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x419), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x407), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x41b), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x401), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x400), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x4eb), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x4ea), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x4e9), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x4e8), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x405), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x3ff), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x4eb), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x4ea), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x4e9), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x4e8), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x405), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x3ff), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x3fe), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x3ef), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x3fa), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x3fc), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x3f0), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x3fb), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x3fd), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x3ef), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x3fa), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x3fc), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x3f0), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x3fb), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x3fd), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0x403), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0x429), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0x4de), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfa0), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfa8), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfa3), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfac), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfa4), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfad), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfcd), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfc6), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfc7), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfc9), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfd2), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfbe), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfb3), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfcb), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfb4), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0x507), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0x508), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0x4e0), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfb6), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfc5), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfb9), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfb7), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfb8), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfa6), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfa7), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfbd), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfc0), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0x100d), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0x510), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfbf), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfae), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfaf), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfb0), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfb1), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfb2), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfc1), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfc4), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfd6), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfd7), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xff9), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfba), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0x44a), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfc2), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfc3), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfbb), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfbc), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfce), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfd0), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfd1), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfcf), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfd3), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfd4), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0xfd5), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0x4e4), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0x4e5), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0x4e6), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0x4e7), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0x425), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0x3ea), 0x1);
    EnableWindow(GetDlgItem(hDlg, 0x4cf), 0x0);
    EnableWindow(GetDlgItem(hDlg, 0xfcd), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0x4cf), 0x0);
    ShowWindow(GetDlgItem(hDlg, 0xfcd), 0x0);
    for (i = 0; i < m->numSel; i++) {
        switch (m->items[m->sel[i]].type) {
        case 2:
        case 9:
            EnableWindow(GetDlgItem(hDlg, 0x4cf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
            ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_HIDE);
            EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfcb), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfa6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfa7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbd), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x100d), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x510), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfae), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfaf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb1), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb2), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc1), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xff9), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfba), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e5), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
            break;
        case 5:
            EnableWindow(GetDlgItem(hDlg, 0x4cf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
            ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_HIDE);
            EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfa6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfa7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbd), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x100d), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x510), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfae), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfaf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb1), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb2), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc1), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xff9), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfba), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e5), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
            break;
        case 6:
            v = sub;
            if (v == -1)
                v = m->items[m->sel[i]].unknown0;
            switch (v) {
            default:
                EnableWindow(GetDlgItem(hDlg, 0x4cf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_HIDE);
                EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x429), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbd), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x100d), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x510), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfae), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfaf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xff9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfba), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x44a), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
                break;
            case 0xffb:
            case 0xffd:
                EnableWindow(GetDlgItem(hDlg, 0x4cf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_HIDE);
                EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x429), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbd), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x100d), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x510), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfae), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfaf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xff9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfba), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x44a), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
                break;
            }
            break;
        case 10:
            EnableWindow(GetDlgItem(hDlg, 0x4cf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
            ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_HIDE);
            EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x429), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfcb), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfa6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfa7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbd), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x100d), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x510), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfae), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfaf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb1), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb2), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc1), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xff9), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfba), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x44a), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e5), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
            break;
        case 3:
            EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4cf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
            ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_HIDE);
            EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e5), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
            break;
        case 1:
            EnableWindow(GetDlgItem(hDlg, 0x4cf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
            ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_HIDE);
            EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x100d), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x510), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e5), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
            break;
        case 4:
            v = sub;
            if (v == -1)
                v = m->items[m->sel[i]].unknown0;
            switch (v) {
            default:
                EnableWindow(GetDlgItem(hDlg, 0x4cf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_HIDE);
                EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x429), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfad), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbe), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbd), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x100d), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x510), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfae), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfaf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xff9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfba), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x44a), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
                break;
            case 0:
                EnableWindow(GetDlgItem(hDlg, 0x4cf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_HIDE);
                EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x429), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfad), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbd), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x100d), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x510), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfae), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfaf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xff9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfba), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x44a), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
                break;
            case 0x177d:
                EnableWindow(GetDlgItem(hDlg, 0x4cf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_HIDE);
                EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x429), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfad), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbe), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbd), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x100d), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x510), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfae), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfaf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xff9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfba), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x44a), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
                ShowWindow(GetDlgItem(hDlg, 0xfc1), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc4), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd6), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd7), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xff9), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfba), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x44a), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc2), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc3), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfbb), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfbc), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfce), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd0), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd1), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfcf), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd3), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd4), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd5), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x3eb), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x3fe), SW_SHOW);
                ShowWindow(GetDlgItem(hDlg, 0x4cc), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x3f6), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x3f9), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x3f8), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc6), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc7), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd2), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc9), SW_HIDE);
                EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x404), TRUE);
                EnableWindow(GetDlgItem(hDlg, 0x419), TRUE);
                EnableWindow(GetDlgItem(hDlg, 0x407), TRUE);
                EnableWindow(GetDlgItem(hDlg, 0x41b), TRUE);
                EnableWindow(GetDlgItem(hDlg, 0x401), TRUE);
                EnableWindow(GetDlgItem(hDlg, 0x400), TRUE);
                ShowWindow(GetDlgItem(hDlg, 0x404), SW_SHOW);
                ShowWindow(GetDlgItem(hDlg, 0x419), SW_SHOW);
                ShowWindow(GetDlgItem(hDlg, 0x407), SW_SHOW);
                ShowWindow(GetDlgItem(hDlg, 0x41b), SW_SHOW);
                ShowWindow(GetDlgItem(hDlg, 0x401), SW_SHOW);
                ShowWindow(GetDlgItem(hDlg, 0x400), SW_SHOW);
                med_424750(hDlg);
                break;
            case 0x1776:
                EnableWindow(GetDlgItem(hDlg, 0x4cf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_HIDE);
                EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x429), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfad), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x100d), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x510), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfae), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfaf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xff9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfba), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x44a), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfac), FALSE);
                ShowWindow(GetDlgItem(hDlg, 0xfc1), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc4), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd6), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd7), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xff9), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfba), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x44a), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc2), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc3), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfbb), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfbc), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfce), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd0), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd1), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfcf), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd3), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd4), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd5), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x3eb), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x3fe), SW_SHOW);
                EnableWindow(GetDlgItem(hDlg, 0x3ef), TRUE);
                EnableWindow(GetDlgItem(hDlg, 0x3fa), TRUE);
                EnableWindow(GetDlgItem(hDlg, 0x3fc), TRUE);
                EnableWindow(GetDlgItem(hDlg, 0x3f0), TRUE);
                EnableWindow(GetDlgItem(hDlg, 0x3fb), TRUE);
                EnableWindow(GetDlgItem(hDlg, 0x3fd), TRUE);
                ShowWindow(GetDlgItem(hDlg, 0x3ef), SW_SHOW);
                ShowWindow(GetDlgItem(hDlg, 0x3fa), SW_SHOW);
                ShowWindow(GetDlgItem(hDlg, 0x3fc), SW_SHOW);
                ShowWindow(GetDlgItem(hDlg, 0x3f0), SW_SHOW);
                ShowWindow(GetDlgItem(hDlg, 0x3fb), SW_SHOW);
                ShowWindow(GetDlgItem(hDlg, 0x3fd), SW_SHOW);
                ShowWindow(GetDlgItem(hDlg, 0x4cc), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x3f6), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x3f9), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x3f8), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc6), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc7), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd2), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc9), SW_HIDE);
                EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
                break;
            case 0x1775:
                EnableWindow(GetDlgItem(hDlg, 0x4cf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_HIDE);
                EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x429), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfad), FALSE);
                ShowWindow(GetDlgItem(hDlg, 0xfc6), SW_SHOW);
                EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
                ShowWindow(GetDlgItem(hDlg, 0x3f6), SW_SHOW);
                EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfae), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfaf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xff9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfba), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x44a), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
                break;
            case 0x1771:
            case 0x1773:
            case 0x1774:
            case 0x17ce:
            case 0x17d0:
            case 0x17d1:
            case 0x17d2:
            case 0x17d3:
                EnableWindow(GetDlgItem(hDlg, 0x4cf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_HIDE);
                EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x429), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbd), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x100d), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x510), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfae), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfaf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xff9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfba), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x44a), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
                break;
            case 0x1772:
            case 0x17cf:
                EnableWindow(GetDlgItem(hDlg, 0x4cf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_HIDE);
                EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x429), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbd), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x100d), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x510), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfae), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfaf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xff9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfba), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x44a), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
                break;
            case 0x17c8:
                EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x429), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbd), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x100d), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x510), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfae), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfaf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xff9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfba), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x44a), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
                ShowWindow(GetDlgItem(hDlg, 0xfc1), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc4), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd6), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd7), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xff9), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfba), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x44a), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc2), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc3), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfbb), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfbc), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfce), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd0), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd1), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfcf), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd3), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd4), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd5), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x3eb), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x4cc), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x3f6), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x3f9), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0x3f8), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc6), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc7), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfd2), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfc9), SW_HIDE);
                EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4cf), TRUE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), TRUE);
                ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_SHOW);
                ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_SHOW);
                EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
                break;
            case 0x178a:
            case 0x178b:
            case 0x178c:
            case 0x17cc:
            case 0x17cd:
                EnableWindow(GetDlgItem(hDlg, 0x4cf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_HIDE);
                EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x429), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfad), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x100d), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x510), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfae), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfaf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xff9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfba), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x44a), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
                break;
            case 0x178e:
            case 0x178f:
            case 0x1790:
            case 0x1791:
                EnableWindow(GetDlgItem(hDlg, 0x4cf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                ShowWindow(GetDlgItem(hDlg, 0x4cf), SW_HIDE);
                ShowWindow(GetDlgItem(hDlg, 0xfcd), SW_HIDE);
                EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x429), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbe), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfa7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbd), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x100d), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x510), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfae), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfaf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfb2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xff9), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfba), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x44a), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e4), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e5), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e6), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x4e7), FALSE);
                EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
                break;
            }
            break;
        case 101:
            EnableWindow(GetDlgItem(hDlg, 0x403), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x429), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4de), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfa0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfa8), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfa4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfad), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfcd), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbe), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb3), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfcb), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x507), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x508), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc5), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb9), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb8), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfa6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfa7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbd), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x100d), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x510), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfae), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfaf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb1), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfb2), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc1), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xff9), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfba), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x44a), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc2), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc3), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbb), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfbc), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfce), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd0), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd1), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfcf), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd3), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd5), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e4), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e5), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x4e7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x425), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x3ea), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfa3), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfac), FALSE);
            ShowWindow(GetDlgItem(hDlg, 0xfc1), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfc4), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfd6), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfd7), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xff9), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfba), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0x44a), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfc2), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfc3), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfbb), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfbc), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfce), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfd0), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfd1), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfcf), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfd3), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfd4), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfd5), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0x3eb), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0x4cc), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0x3f6), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0x3f9), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0x3f8), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfc6), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfc7), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfd2), SW_HIDE);
            ShowWindow(GetDlgItem(hDlg, 0xfc9), SW_HIDE);
            EnableWindow(GetDlgItem(hDlg, 0xfc6), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc7), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfd2), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0xfc9), FALSE);
            ShowWindow(GetDlgItem(hDlg, 0x3fe), SW_SHOW);
            EnableWindow(GetDlgItem(hDlg, 0x3ef), TRUE);
            EnableWindow(GetDlgItem(hDlg, 0x3fa), TRUE);
            ShowWindow(GetDlgItem(hDlg, 0x3ef), SW_SHOW);
            ShowWindow(GetDlgItem(hDlg, 0x3fa), SW_SHOW);
            EnableWindow(GetDlgItem(hDlg, 0x402), TRUE);
            ShowWindow(GetDlgItem(hDlg, 0x402), SW_SHOW);
            break;
        }
    }
}
