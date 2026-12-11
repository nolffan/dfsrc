/*
 * mission.c: the item selection on the 2D map, the grid, the coordinate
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

#define MAXMEDITEMS 9838

/* One mission (0x1951ec8 bytes) */
typedef struct MEDMISSION {
    char unknown0[0x15c137c];
    int numItems;                       /* +0x15c137c */
    MEDITEM items[MAXMEDITEMS];         /* +0x15c1380 */
} MEDMISSION;

/* The application data (0x425ae0 gives it) */
typedef struct MEDAPP {
    char unknown0[0x18];
    HINSTANCE hInst;                    /* +0x18 */
    int unknown1c;                      /* +0x1c */
    HWND hWnd;                          /* +0x20 */
    char unknown24[0x7586b0 - 0x24];
    int unknown7586b0[9][255][9];       /* +0x7586b0 */
    char unknown76c76c[0x76cb78 - 0x76c76c];
    int unknown76cb78[9];               /* +0x76cb78 */
    char unknown76cb9c[0x76cf14 - 0x76cb9c];
    int unknown76cf14[2][11];           /* +0x76cf14 */
} MEDAPP;

/* An entry of the object definitions (0x358 bytes) */
typedef struct MEDOBJDEF {
    char unknown0[0x20];
    int unknown20;                      /* +0x20 */
    char unknown24[0x9c - 0x24];
    char *unknown9c;                    /* +0x9c */
    char unknowna0[0x358 - 0xa0];
} MEDOBJDEF;

/* An entry of the object groups (0x94 bytes) */
typedef struct MEDOBJGROUP {
    char unknown0[0x80];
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
void med_42b0c0(void);                              /* 0x42b0c0 */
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

/* ------------------------------------------------------------------ */
/* The globals of this file */

char g_4a70d0[100] = { 0 };     /* 0x4a70d0: the name of the object group */
int g_4a7134 = 0;               /* 0x4a7134: the item class */
int g_4a7138 = 0;               /* 0x4a7138: the object group */
int g_4a713c = 0;               /* 0x4a713c: the item type */
int g_4a7140 = 0;               /* 0x4a7140: a random facing (one item) */
int g_4a7144 = 0;               /* 0x4a7144 */
int g_4a7148 = 0;               /* 0x4a7148 */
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
                        med_425ae0()->unknown7586b0[g_849833c][g_4a713c][0], x, y, 0, 0);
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
                med_425ae0()->unknown7586b0[g_849833c][g_4a713c][0], x, y, 0, 0);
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
