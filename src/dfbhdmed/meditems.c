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
    char name[0x50];                    /* +0x0 */
    char designer[0x50];                /* +0x50 */
    char path[0x100];                   /* +0xa0 */
    char terrain[0x10];                 /* +0x1a0: the terrain (.trn) */
    char cnvFile[0x10];                 /* +0x1b0: the dialog file */
    char ttFile[0x10];                  /* +0x1c0: the mission file */
    int terrainType;                    /* +0x1d0 */
    unsigned int attrib;                /* +0x1d4: the flags of the mission */
    unsigned int visibleIf;             /* +0x1d8: the visible campaign variables */
    int unknown1dc;                     /* +0x1dc */
    int arty;                           /* +0x1e0: the fire missions */
    int waterLevel;                     /* +0x1e4 */
    int fogLevel;                       /* +0x1e8 (fixed 16.16) */
    int fogColor;                       /* +0x1ec: 0xrrggbb */
    int weather;                        /* +0x1f0 */
    char unknown1f4[0x4b4 - 0x1f4];
    int teamPrimary;                    /* +0x4b4 */
    int teamSecondary;                  /* +0x4b8 */
    int wind[2];                        /* +0x4bc: the speed and the direction */
    char unknown4c4[0x15c137c - 0x4c4];
    int numItems;                       /* +0x15c137c */
    MEDITEM items[MAXMEDITEMS];         /* +0x15c1380 */
    int numSel;                         /* +0x18b0500: the number of selected items */
    int sel[MAXMEDITEMS];               /* +0x18b0504: the selected items */
    char unknown18b8384[0x194fa28 - 0x18b8384];
    signed char winConds[8];            /* +0x194fa28: the win conditions */
    signed char loseConds[8];           /* +0x194fa30: the lose conditions */
    char envName[0x10];                 /* +0x194fa38: the environment */
    char unknown194fa48[0x10];          /* +0x194fa48 */
    char tileFile[0x50];                /* +0x194fa58: the terrain tiles */
    int defVal[4];                      /* +0x194faa8 */
    char unknown194fab8[0x1951e98 - 0x194fab8];
    unsigned char hardWin;              /* +0x1951e98: the critical win conditions */
    unsigned char hardLose;             /* +0x1951e99: the critical lose conditions */
    short winScores[8];                 /* +0x1951e9a */
    short loseScores[8];                /* +0x1951eaa */
    char playerType;                    /* +0x1951eba */
    char unknown1951ebb;
    int maxSaves;                       /* +0x1951ebc */
    int bonusExpiration;                /* +0x1951ec0 */
    float mapZoom;                      /* +0x1951ec4 */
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
    char unknown24[0x753540 - 0x24];
    void *texts[2];                     /* +0x753540: the texts of each mission */
    void *medTexts;                     /* +0x753548: the texts of the editor */
    char unknown75354c[0x758670 - 0x75354c];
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

int IsItemVisible(MEDMISSION *m, int item);            /* 0x419820: the item is shown */
void DrawItem(MEDMISSION *m, int item, int on);   /* 0x418ef0: select an item */
void BlitMap(void);                              /* 0x4198d0: draw the map again */
MEDAPP *GetMed(void);                           /* 0x425ae0 (e07): the application data */
int med_430880(MEDAPP *app);                        /* 0x430880 */
int AddMapTile(int a, int b, int x, int y, int c, int d); /* 0x4255f0 */
int med_AddItem(MEDAPP *app, int type, int x, int y, int z); /* 0x42f2f0 */
void DrawMap(MEDMISSION *m);                     /* 0x417100 */
int FindObjDefName(char *name);                         /* 0x423a20: find an object group */
int MedAddItem(MEDMISSION *m, int def, int x, int y, int z); /* 0x43ce10: add an item */
void med_LoadModels(void);
void ShowRateControls(HWND hDlg);                         /* 0x424750 */
void med_4309d0(MEDBITMAP *b, HDC hdc, int x, int y, int w, int h); /* 0x4309d0: draw a bitmap */
void DrawTileImage(HDC hdc, int a, int n, int x, int y); /* 0x4257a0 (e07) */
void med_LoadButtonImage(char *p, HDC hdc, int x, int y);    /* 0x42c120 */
void InitImage(MEDBITMAP *b);                      /* 0x420bc0: clear a bitmap */
int LoadPicture(MEDBITMAP *b, char *name);           /* 0x420800: load a bitmap (0 = done) */                              /* 0x42b0c0 */
int *FindUserPoint(char *model, char *name);           /* 0x443b70: find a point of a model */
BOOL CALLBACK ItemDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
void MedSelectItem(MEDMISSION *m, int item);           /* 0x43d280 */
void MedDeselectItem(MEDMISSION *m, int item);           /* 0x43d2e0 */
int MedToggleSelect(MEDMISSION *m, int item);            /* 0x43d350: the item is selected */
void Vec3Add(float *a, float *b, float *out);    /* 0x446570: out = a + b */
char *textbin_Find(char *section, char *key);         /* 0x444c60: a text of the text file */

extern float g_ViewPos[3];      /* 0x8c09c04: the map origin */
extern float g_ViewZoom;         /* 0x8c09c10: the map scale */
extern int g_CenterX;           /* 0x8c09c24: the map x offset (pixels) */
extern int g_CenterY;           /* 0x8c09c28: the map y offset (pixels) */
extern float g_ViewScale;         /* 0x8c09c2c: the map zoom */
extern int g_8498310;           /* 0x8498310: the centre x */
extern int g_8498314;           /* 0x8498314: the centre y */
extern int g_8498334;           /* 0x8498334: snap to the grid */
extern int g_8498338;           /* 0x8498338: the grid size */
extern char g_4bd950[];         /* 0x4bd950: the status text */
extern int g_849833c;           /* 0x849833c: the current mission */
extern MEDOBJGROUP *g_8c082b0;  /* 0x8c082b0: the object groups */
extern MEDOBJDEF *g_8c082c0;    /* 0x8c082c0: the object definitions */
extern int g_8c082c4;           /* 0x8c082c4: the number of object definitions */
extern int g_cmdShowAll;           /* 0x8c096e4: show all the objects (/SHOWALL) */

/* A file of the list of 0x444060 */
typedef struct MEDFILE {
    int unknown0;
    struct MEDFILE *next;               /* +0x4 */
    int unknown8;
    char *name;                         /* +0xc */
} MEDFILE;

typedef struct MEDFILELIST {
    MEDFILE *first;                     /* +0x0 */
} MEDFILELIST;

/* An entry of the player classes */
typedef struct MEDCLASSNAME {
    int id;
    char *name;
} MEDCLASSNAME;

extern MEDMISSION g_38a25a0[];          /* 0x38a25a0: the missions */
void HideTeamControls(HWND hDlg);                         /* 0x424690: hide the team controls */
MEDFILELIST *FindFiles(char *pattern);             /* 0x444060: find the files */
char **text_Find(void *texts, char *section, char *key); /* 0x48f290: find a text */
void SelectComboData(HWND hCombo, int data);             /* 0x43eae0: select the entry with this data */
void ItemsToAbsolute(MEDMISSION *m);                     /* 0x43ed70 */
void MedLoadTerrain(MEDMISSION *m);                     /* 0x43b690: load the terrain */
void ItemsToRelative(MEDMISSION *m);                     /* 0x43ede0 */
void LoadEnvName(MEDMISSION *m);                     /* 0x43eeb0: load the environment name */
void med_LoadTrn(MEDAPP *app, char *terrain);        /* 0x42fd90: load the terrain */
void med_ReloadTiles(MEDAPP *app, char *tiles);          /* 0x4301b0: load the tiles */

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

/* The filters of the search of the items (dialogs.c, dialog SELECTSSN) */
int g_4a7160 = 9;               /* 0x4a7160: the class filter, 0 for all */
int g_4a7164 = 0;               /* 0x4a7164: only the items that 0x43f560 marks */
int g_4a7168 = 1;               /* 0x4a7168: 1 for the SSN first */
int g_4a716c = 0;               /* 0x4a716c: the first field filter, -1 for none */
int g_4a7170 = 0;               /* 0x4a7170: the value of the first field filter */
int g_4a7174 = 0;               /* 0x4a7174: the second field filter, -1 for none */
int g_4a7178 = 0;               /* 0x4a7178: the value of the second field filter */

/* 0x4a7180: the player classes */
MEDCLASSNAME g_4a7180[] = {
    { 1, "DELTAFORCE" },
    { 2, "RANGER" },
    { 3, "TENTHMTN" },
    { 4, "SAS" },
    { -1, NULL }
};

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
        MedSelectItem(m, i);
        DrawItem(m, i, 1);
    } else {
        MedDeselectItem(m, i);
        DrawItem(m, i, 0);
    }
}

/* 0x401000 */
void SelectItemsInRect(MEDMISSION *m, int x0, int y0, int x1, int y1, int select)
{
    int i;
    MEDITEM *it;

    for (i = 0; i < m->numItems; i++) {
        it = &m->items[i];
        if (IsItemVisible(m, i)) {
            int sx, sy;

            sx = (int)((int)(((it->x >> 8) - g_ViewPos[0]) * g_ViewZoom) * g_ViewScale + g_CenterX);
            sy = (int)(g_CenterY - (int)(((it->y >> 8) - g_ViewPos[1]) * g_ViewZoom) * g_ViewScale);
            if (med_430880(GetMed())) {
                if (it->type == 0x65 && it->unknown0 >= 3 && InRect(sx, sy, x0, y0, x1, y1))
                    SelectItem(m, i, select);
            } else {
                if ((it->type != 0x65 || it->unknown0 < 3) && InRect(sx, sy, x0, y0, x1, y1))
                    SelectItem(m, i, select);
            }
        }
    }
    BlitMap();
}

/* 0x401250 */
void ToggleItemAt(MEDMISSION *m, int x, int y)
{
    int i;

    i = FindItemAt(m, x, y);
    if (i >= 0) {
        if (MedToggleSelect(m, i) == 1) {
            DrawItem(m, i, 1);
            BlitMap();
        } else {
            DrawItem(m, i, 0);
            BlitMap();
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
        if (IsItemVisible(m, i)) {
            __int64 dx, dy;
            __int64 d;

            dx = (int)(((it->x >> 8) - g_ViewPos[0]) * g_ViewScale * g_ViewZoom + g_CenterX) - x;
            dy = (int)(g_CenterY - ((it->y >> 8) - g_ViewPos[1]) * g_ViewScale * g_ViewZoom) - y;
            d = dx * dx + dy * dy;
            if (med_430880(GetMed())) {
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
   esi, both products after both divisions; ours: g in esi, the half in
   ecx); and the order of the two terms of the ellipse test (retail
   squares dx first). Tried: other forms of GridRound (a local for the
   half or for g, ?:, += and -=), the snap without GridRound and with
   locals for the grid cells, the names and the declaration order and
   types of dx, dy, a2 and b2, the order of the terms. cx, cy before w
   gives retail's code for the centre. */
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
    DialogBoxParamA(GetMed()->hInst, MAKEINTRESOURCE(0x1791), GetMed()->hWnd, ItemDlgProc, 0);
    if (g_4a714c)
        return;
    if (g_4a7150) {
        ScreenToWorld(sx, sy, &x1, &y1, &z2);
        ScreenToWorld(sx2, sy2, &x2, &y2, &z2);
        if (x2 < x1) { n = x1; x1 = x2; x2 = n; }
        if (y2 < y1) { n = y1; y1 = y2; y2 = n; }
        cx = (x1 + x2) >> 1;
        cy = (y1 + y2) >> 1;
        w = x2 - x1;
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
                    r = AddMapTile(GetMed()->unknown76cb78[g_849833c],
                        GetMed()->aiTypes[g_849833c][g_4a713c].unknown20, x, y, 0, 0);
                    if (r < 0)
                        return;
                }
                n = med_AddItem(GetMed(), g_4a713c, x, y, z);
                if (r >= 0)
                    m->items[n].unknown108 = r;
                DrawMap(m);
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
                g_4a7138 = FindObjDefName(buf);
            }
            n = MedAddItem(m, g_8c082c0[g_4a7138].unknown20, x, y, z);
            if (n >= 0) {
                med_LoadModels();
                if (g_4a715c)
                    m->items[n].facing = rand() % 360;
                if (g_8c082c0[m->items[n].def].unknown9c) {
                    v = FindUserPoint(g_8c082c0[m->items[n].def].unknown9c, "Ground");
                    if (v) {
                        m->items[n].x -= v[0];
                        m->items[n].y -= v[1];
                        m->items[n].z -= v[2];
                    }
                }
            }
        }
        DrawMap(m);
        return;
    }
    if (g_4a7134 == 0x65) {
        if (g_4a713c >= 3) {
            x &= 0xffff0000;
            y &= 0xffff0000;
            r = AddMapTile(GetMed()->unknown76cb78[g_849833c],
                GetMed()->aiTypes[g_849833c][g_4a713c].unknown20, x, y, 0, 0);
            if (r < 0)
                return;
        }
        n = med_AddItem(GetMed(), g_4a713c, x, y, z);
        if (r >= 0)
            m->items[n].unknown108 = r;
        if (g_4a7140)
            m->items[n].facing = rand() % 360;
        DrawMap(m);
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
        g_4a7138 = FindObjDefName(buf);
    }
    n = MedAddItem(m, g_8c082c0[g_4a7138].unknown20, x, y, z);
    if (n < 0)
        return;
    med_LoadModels();
    if (g_4a7140)
        m->items[n].facing = rand() % 360;
    if (g_8c082c0[m->items[n].def].unknown9c) {
        v = FindUserPoint(g_8c082c0[m->items[n].def].unknown9c, "Ground");
        if (v) {
            m->items[n].x -= v[0];
            m->items[n].y -= v[1];
            m->items[n].z -= v[2];
        }
    }
    DrawMap(m);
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

    sx -= g_CenterX;
    in[0] = (float)(int)(sx / g_ViewScale) / g_ViewZoom;
    in[1] = (float)(int)((g_CenterY - sy) / g_ViewScale) / g_ViewZoom;
    in[2] = 0;
    Vec3Add(in, g_ViewPos, out);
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
        SetWindowTextA(hDlg, textbin_Find("Dialog Message", "GET_CENTER"));
        SetDlgItemTextA(hDlg, IDC_XLABEL, textbin_Find("Dialog Message", "X_COORD"));
        SetDlgItemTextA(hDlg, IDC_YLABEL, textbin_Find("Dialog Message", "Y_COORD"));
        SetDlgItemTextA(hDlg, IDCANCEL, textbin_Find("Dialog Message", "CANCEL"));
        SetDlgItemTextA(hDlg, IDOK, textbin_Find("Dialog Message", "OK"));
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
        SetWindowTextA(hDlg, textbin_Find("Dialog Message", "STATUS"));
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

#define MI_TEXT(k)      textbin_Find("Dialog Message", k)
#define MI_TBM_SETPOS       0x405
#define MI_TBM_SETRANGE     0x406
#define MI_TBM_SETTICFREQ   0x414
#define MI_TBM_GETPOS       0x400

/* Hide a control of the dialog */
#define MI_HIDE(id) \
    SetWindowLongA(GetDlgItem(hDlg, id), GWL_STYLE, \
        GetWindowLongA(GetDlgItem(hDlg, id), GWL_STYLE) & ~WS_VISIBLE)

/* Fill a combo box with the conditions of the texts of the mission */
#define MI_FILLCONDS(id, fmt, section, sel) \
    n = 0; \
    sprintf(buf, fmt, n); \
    p = text_Find(GetMed()->texts[g_849833c], section, buf); \
    while (p) { \
        SendDlgItemMessageA(hDlg, id, CB_ADDSTRING, 0, (LPARAM)*p); \
        n++; \
        sprintf(buf, fmt, n); \
        p = text_Find(GetMed()->texts[g_849833c], section, buf); \
    } \
    SendDlgItemMessageA(hDlg, id, CB_SETCURSEL, sel, 0)

/* Get a flag of the mission from a check box */
#define MI_GETFLAG(id, flag) \
    if (IsDlgButtonChecked(hDlg, id) == 1) \
        m->attrib |= flag; \
    else \
        m->attrib &= ~(flag)

/* Get the selection of a combo box into a string of the mission */
#define MI_GETNAME(id) \
    buf[0] = 0; \
    n = SendMessageA(GetDlgItem(hDlg, id), CB_GETCURSEL, 0, 0); \
    SendMessageA(GetDlgItem(hDlg, id), CB_GETLBTEXT, n, (LPARAM)buf)

#define MI_GETCOND(id) \
    (char)SendMessageA(GetDlgItem(hDlg, id), CB_GETCURSEL, 0, 0)

/* 0x402000: the general information of the mission (dialog 103) */
/* Retail uses one local (f here) for the entries of the file lists and
   for the handles of three controls: else the stack slots differ. */
BOOL CALLBACK MissionInfoDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    MEDMISSION *m = &g_38a25a0[g_849833c];
    MEDFILELIST *list;
    MEDFILE *f;
    int k;
    char **p;
    int i, n, j;
    HWND hStatus;
    char buf[0x100];

    switch (msg) {
    case WM_INITDIALOG:
        HideTeamControls(hDlg);
        SetDlgItemInt(hDlg, 0x402, m->defVal[0], TRUE);
        SetDlgItemInt(hDlg, 0x403, m->defVal[1], TRUE);
        SetDlgItemInt(hDlg, 0x400, m->defVal[2], FALSE);
        SetDlgItemInt(hDlg, 0x401, m->defVal[3], FALSE);
        MI_HIDE(0xef4);
        MI_HIDE(0x3ec);
        MI_HIDE(0xef6);
        MI_HIDE(0x492);
        MI_HIDE(0xee1);
        MI_HIDE(0x4a9);
        MI_HIDE(0xee2);
        MI_HIDE(0x4aa);
        MI_HIDE(0xedb);
        MI_HIDE(0x3e8);
        for (i = 0xf15; i - 0xf14 < 31; i++)
            MI_HIDE(i);
        SetWindowTextA(hDlg, MI_TEXT("GENERAL_INFORMATION"));
        SetDlgItemTextA(hDlg, 0x49e, MI_TEXT("MISSION_NAME"));
        SetDlgItemTextA(hDlg, 0x49f, MI_TEXT("MISSION_DESIGNER"));
        SetDlgItemTextA(hDlg, 0x4a0, MI_TEXT("MISSION_TERRAIN"));
        SetDlgItemTextA(hDlg, 0x4b2, MI_TEXT("MISSION_TTILE"));
        SetDlgItemTextA(hDlg, 0x3e8, MI_TEXT("ITEM_COLORS"));
        SetDlgItemTextA(hDlg, 0x3ec, MI_TEXT("DIALOG_FILE"));
        SetDlgItemTextA(hDlg, 0x3f3, MI_TEXT("MISSION_FILE"));
        SetDlgItemTextA(hDlg, 0x4a5, MI_TEXT("EQUIPMENT"));
        SetDlgItemTextA(hDlg, 0x4e2, MI_TEXT("CLASS"));
        SetDlgItemTextA(hDlg, 0x4a4, MI_TEXT("PRIMARY"));
        SetDlgItemTextA(hDlg, 0x4a6, MI_TEXT("SECONDARY"));
        SetDlgItemTextA(hDlg, 0x4ab, MI_TEXT("EXPLOSIVES"));
        SetDlgItemTextA(hDlg, 0x4a8, MI_TEXT("AUXILIARY"));
        SetDlgItemTextA(hDlg, 0x4a7, MI_TEXT("SIDEARM"));
        SetDlgItemTextA(hDlg, 0x4a9, MI_TEXT("TEAMMATE_PRIMARY"));
        SetDlgItemTextA(hDlg, 0x4aa, MI_TEXT("TEAMMATE_SECONDARY"));
        SetDlgItemTextA(hDlg, 0x4d0, MI_TEXT("WIND"));
        SetDlgItemTextA(hDlg, 0x4d1, MI_TEXT("SPEED_KPH"));
        SetDlgItemTextA(hDlg, 0x4d2, MI_TEXT("DIRECTION"));
        SetDlgItemTextA(hDlg, 0x3eb, MI_TEXT("MAP_TYPES"));
        SetDlgItemTextA(hDlg, 0xeed, MI_TEXT("COOPERATIVE"));
        SetDlgItemTextA(hDlg, 0xeee, MI_TEXT("DEATHMATCH"));
        SetDlgItemTextA(hDlg, 0xef2, MI_TEXT("TEAM_DEATHMATCH"));
        SetDlgItemTextA(hDlg, 0xeef, MI_TEXT("KING_OF_THE_HILL"));
        SetDlgItemTextA(hDlg, 0xef3, MI_TEXT("TEAM_KING_OF_THE_HILL"));
        SetDlgItemTextA(hDlg, 0xef1, MI_TEXT("CAPTURE_THE_FLAG"));
        SetDlgItemTextA(hDlg, 0xef7, MI_TEXT("ATTACK_AND_DEFEND"));
        SetDlgItemTextA(hDlg, 0xef8, MI_TEXT("SEARCH_AND_DESTROY"));
        SetDlgItemTextA(hDlg, 0xef9, MI_TEXT("FLAGBALL"));
        SetDlgItemTextA(hDlg, 0x4a3, MI_TEXT("TERRAIN_OVERRIDES"));
        SetDlgItemTextA(hDlg, 0x481, MI_TEXT("WATER_LEVEL"));
        SetDlgItemTextA(hDlg, 0x482, MI_TEXT("FOG_LEVEL"));
        SetDlgItemTextA(hDlg, 0x483, MI_TEXT("FOG_COLOR"));
        SetDlgItemTextA(hDlg, 0x50f, MI_TEXT("ROTATE180"));
        SetDlgItemTextA(hDlg, 0x4b1, MI_TEXT("SKY_SETTINGS"));
        SetDlgItemTextA(hDlg, 0x485, MI_TEXT("WEATHER"));
        SetDlgItemTextA(hDlg, 0x4b0, MI_TEXT("SUN"));
        SetDlgItemTextA(hDlg, 0xef5, MI_TEXT("NVG_AVAILABLE"));
        SetDlgItemTextA(hDlg, 0xefa, MI_TEXT("NVG_START_ON"));
        SetDlgItemTextA(hDlg, 0x424, MI_TEXT("AWACS_RADAR"));
        SetDlgItemTextA(hDlg, 0x4a1, MI_TEXT("WIN_CONDITION"));
        SetDlgItemTextA(hDlg, 0x4a2, MI_TEXT("LOSE_CONDITION"));
        SetDlgItemTextA(hDlg, 0x3ee, MI_TEXT("MISC"));
        SetDlgItemTextA(hDlg, 0x3f1, MI_TEXT("FIRE_MISSIONS_AVAILABLE"));
        SetDlgItemTextA(hDlg, 0x492, MI_TEXT("VISIBLE_CAMP_VARS"));
        SetDlgItemTextA(hDlg, IDCANCEL, MI_TEXT("CANCEL"));
        SetDlgItemTextA(hDlg, IDOK, MI_TEXT("OK"));
        SetDlgItemTextA(hDlg, 0x42a, MI_TEXT("SCORE"));
        SetDlgItemTextA(hDlg, 0x42b, MI_TEXT("SCORE"));
        SetDlgItemTextA(hDlg, 0x42c, MI_TEXT("CRITICAL"));
        SetDlgItemTextA(hDlg, 0x42d, MI_TEXT("CRITICAL"));
        SetDlgItemTextA(hDlg, 0x439, MI_TEXT("MAX_SAVES"));
        SetDlgItemTextA(hDlg, 0x43b, MI_TEXT("MAP_ZOOM"));
        SetDlgItemTextA(hDlg, 0x43c, MI_TEXT("MIN"));
        SetDlgItemTextA(hDlg, 0x43d, MI_TEXT("MAX"));
        SetDlgItemTextA(hDlg, 0x43e, MI_TEXT("BONUS_EXPIRATION"));
        SetDlgItemTextA(hDlg, 0xed8, m->name);
        SetDlgItemTextA(hDlg, 0xed9, m->designer);
        SetDlgItemTextA(hDlg, 0xef4, m->cnvFile);
        SetDlgItemTextA(hDlg, 0xef6, m->ttFile);

        list = FindFiles("*.trn");
        if (list) {
            for (f = list->first; f; f = f->next) {
                f->name[strlen(f->name) - 4] = 0;
                SendMessageA(GetDlgItem(hDlg, 0xeda), CB_ADDSTRING, 0, (LPARAM)f->name);
            }
            i = SendDlgItemMessageA(hDlg, 0xeda, CB_FINDSTRINGEXACT, -1, (LPARAM)m->terrain);
            SendDlgItemMessageA(hDlg, 0xeda, CB_SETCURSEL, i, 0);
        }
        list = FindFiles("*.env");
        if (list) {
            for (f = list->first; f; f = f->next) {
                f->name[strlen(f->name) - 4] = 0;
                _strupr(f->name);
                sprintf(buf, "STR_ENV_%s", f->name);
                p = text_Find(GetMed()->medTexts, "ENV", buf);
                if (p)
                    SendMessageA(GetDlgItem(hDlg, 0x486), CB_ADDSTRING, 0, (LPARAM)*p);
                else
                    SendMessageA(GetDlgItem(hDlg, 0x486), CB_ADDSTRING, 0, (LPARAM)f->name);
            }
            _strupr(m->envName);
            sprintf(buf, "STR_ENV_%s", m->envName);
            p = text_Find(GetMed()->medTexts, "ENV", buf);
            if (p) {
                i = SendDlgItemMessageA(hDlg, 0x486, CB_FINDSTRINGEXACT, -1, (LPARAM)*p);
                SendDlgItemMessageA(hDlg, 0x486, CB_SETCURSEL, i, 0);
            } else {
                i = SendDlgItemMessageA(hDlg, 0x486, CB_FINDSTRINGEXACT, -1, (LPARAM)m->envName);
                SendDlgItemMessageA(hDlg, 0x486, CB_SETCURSEL, i, 0);
            }
        }
        list = FindFiles("trntile*.tga");
        if (list) {
            for (f = list->first; f; f = f->next) {
                f->name[strlen(f->name) - 4] = 0;
                SendMessageA(GetDlgItem(hDlg, 0xedc), CB_ADDSTRING, 0, (LPARAM)f->name);
            }
            i = SendDlgItemMessageA(hDlg, 0xedc, CB_FINDSTRINGEXACT, -1, (LPARAM)m->tileFile);
            SendDlgItemMessageA(hDlg, 0xedc, CB_SETCURSEL, i, 0);
        }

        f = (MEDFILE *)GetDlgItem(hDlg, 0xee4);
        for (k = 0; g_4a7180[k].name; k++) {
            n = SendMessageA((HWND)f, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Characters", g_4a7180[k].name));
            SendMessageA((HWND)f, CB_SETITEMDATA, n, g_4a7180[k].id);
        }
        if (!m->playerType)
            m->playerType = 1;
        SelectComboData((HWND)f, m->playerType);

        MI_FILLCONDS(0x496, "STRWINCOND%0.3i", "WinConditions", m->winConds[0]);
        MI_FILLCONDS(0x497, "STRWINCOND%0.3i", "WinConditions", m->winConds[1]);
        MI_FILLCONDS(0x498, "STRWINCOND%0.3i", "WinConditions", m->winConds[2]);
        MI_FILLCONDS(0x499, "STRWINCOND%0.3i", "WinConditions", m->winConds[3]);
        MI_FILLCONDS(0x4a4, "STRWINCOND%0.3i", "WinConditions", m->winConds[4]);
        MI_FILLCONDS(0x4a6, "STRWINCOND%0.3i", "WinConditions", m->winConds[5]);
        MI_FILLCONDS(0x4a7, "STRWINCOND%0.3i", "WinConditions", m->winConds[6]);
        MI_FILLCONDS(0x4a8, "STRWINCOND%0.3i", "WinConditions", m->winConds[7]);
        CheckDlgButton(hDlg, 0x414, m->hardWin & 1);
        CheckDlgButton(hDlg, 0x415, (m->hardWin >> 1) & 1);
        CheckDlgButton(hDlg, 0x416, (m->hardWin >> 2) & 1);
        CheckDlgButton(hDlg, 0x417, (m->hardWin >> 3) & 1);
        CheckDlgButton(hDlg, 0x41b, (m->hardWin >> 4) & 1);
        CheckDlgButton(hDlg, 0x41d, (m->hardWin >> 5) & 1);
        CheckDlgButton(hDlg, 0x41e, (m->hardWin >> 6) & 1);
        CheckDlgButton(hDlg, 0x41f, m->hardWin >> 7);
        SetDlgItemInt(hDlg, 0x3ee, m->winScores[0], FALSE);
        SetDlgItemInt(hDlg, 0x3fb, m->winScores[1], FALSE);
        SetDlgItemInt(hDlg, 0x3f4, m->winScores[2], FALSE);
        SetDlgItemInt(hDlg, 0x3f5, m->winScores[3], FALSE);
        SetDlgItemInt(hDlg, 0x3f6, m->winScores[4], FALSE);
        SetDlgItemInt(hDlg, 0x3f7, m->winScores[5], FALSE);
        SetDlgItemInt(hDlg, 0x3f8, m->winScores[6], FALSE);
        SetDlgItemInt(hDlg, 0x3f9, m->winScores[7], FALSE);

        MI_FILLCONDS(0x49a, "STRLOSECOND%0.3i", "LoseConditions", m->loseConds[0]);
        MI_FILLCONDS(0x49b, "STRLOSECOND%0.3i", "LoseConditions", m->loseConds[1]);
        MI_FILLCONDS(0x49c, "STRLOSECOND%0.3i", "LoseConditions", m->loseConds[2]);
        MI_FILLCONDS(0x49d, "STRLOSECOND%0.3i", "LoseConditions", m->loseConds[3]);
        MI_FILLCONDS(0x4ab, "STRLOSECOND%0.3i", "LoseConditions", m->loseConds[4]);
        MI_FILLCONDS(0x4ac, "STRLOSECOND%0.3i", "LoseConditions", m->loseConds[5]);
        MI_FILLCONDS(0x4ad, "STRLOSECOND%0.3i", "LoseConditions", m->loseConds[6]);
        MI_FILLCONDS(0x4ae, "STRLOSECOND%0.3i", "LoseConditions", m->loseConds[7]);
        CheckDlgButton(hDlg, 0x41a, m->hardLose & 1);
        CheckDlgButton(hDlg, 0x419, (m->hardLose >> 1) & 1);
        CheckDlgButton(hDlg, 0x418, (m->hardLose >> 2) & 1);
        CheckDlgButton(hDlg, 0x41c, (m->hardLose >> 3) & 1);
        CheckDlgButton(hDlg, 0x422, (m->hardLose >> 4) & 1);
        CheckDlgButton(hDlg, 0x421, (m->hardLose >> 5) & 1);
        CheckDlgButton(hDlg, 0x420, (m->hardLose >> 6) & 1);
        CheckDlgButton(hDlg, 0x423, m->hardLose >> 7);
        SetDlgItemInt(hDlg, 0x3f3, m->loseScores[0], FALSE);
        SetDlgItemInt(hDlg, 0x3fc, m->loseScores[1], FALSE);
        SetDlgItemInt(hDlg, 0x3fd, m->loseScores[2], FALSE);
        SetDlgItemInt(hDlg, 0x3fe, m->loseScores[3], FALSE);
        SetDlgItemInt(hDlg, 0x3ff, m->loseScores[4], FALSE);
        SetDlgItemInt(hDlg, 0x408, m->loseScores[5], FALSE);
        SetDlgItemInt(hDlg, 0x409, m->loseScores[6], FALSE);
        SetDlgItemInt(hDlg, 0x40b, m->loseScores[7], FALSE);

        SendMessageA(GetDlgItem(hDlg, 0xedb), CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "GREEN"));
        SendMessageA(GetDlgItem(hDlg, 0xedb), CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "BROWN"));
        SendMessageA(GetDlgItem(hDlg, 0xedb), CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "WHITE"));
        SendMessageA(GetDlgItem(hDlg, 0xedb), CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "ALPHA"));
        switch (m->terrainType) {
        case 0:
            i = SendMessageA(GetDlgItem(hDlg, 0xedb), CB_FINDSTRINGEXACT, -1, (LPARAM)textbin_Find("Colors", "GREEN"));
            break;
        case 1:
            i = SendMessageA(GetDlgItem(hDlg, 0xedb), CB_FINDSTRINGEXACT, -1, (LPARAM)textbin_Find("Colors", "BROWN"));
            break;
        case 2:
            i = SendMessageA(GetDlgItem(hDlg, 0xedb), CB_FINDSTRINGEXACT, -1, (LPARAM)textbin_Find("Colors", "WHITE"));
            break;
        case 3:
            i = SendMessageA(GetDlgItem(hDlg, 0xedb), CB_FINDSTRINGEXACT, -1, (LPARAM)textbin_Find("Colors", "ALPHA"));
            break;
        }
        SendDlgItemMessageA(hDlg, 0xedb, CB_SETCURSEL, i, 0);
        sprintf(buf, "%i", m->arty);
        SetDlgItemTextA(hDlg, 0xee8, buf);
        for (i = 1; i < 31; i++)
            CheckDlgButton(hDlg, 0xf14 + i, (m->visibleIf & (1 << i)) != 0);
        CheckDlgButton(hDlg, 0xeed, (m->attrib >> 24) & 1);
        CheckDlgButton(hDlg, 0xeee, (m->attrib >> 25) & 1);
        CheckDlgButton(hDlg, 0xef2, (m->attrib >> 29) & 1);
        CheckDlgButton(hDlg, 0xeef, (m->attrib >> 26) & 1);
        CheckDlgButton(hDlg, 0xef3, (m->attrib >> 30) & 1);
        CheckDlgButton(hDlg, 0xef1, (m->attrib >> 28) & 1);
        CheckDlgButton(hDlg, 0xef7, (m->attrib >> 23) & 1);
        CheckDlgButton(hDlg, 0xef8, m->attrib >> 31);
        CheckDlgButton(hDlg, 0xef9, (m->attrib >> 27) & 1);
        i = (m->attrib >> 20) & 1;
        CheckDlgButton(hDlg, 0xef5, i);
        if (i == 1) {
            CheckDlgButton(hDlg, 0xefa, (m->attrib >> 22) & 1);
        } else {
            EnableWindow(GetDlgItem(hDlg, 0xefa), FALSE);
            m->attrib &= ~0x400000;
        }
        CheckDlgButton(hDlg, 0x488, (m->attrib >> 21) & 1);
        CheckDlgButton(hDlg, 0x481, m->attrib & 1);
        sprintf(buf, "%i", m->waterLevel);
        SetDlgItemTextA(hDlg, 0x3ea, buf);
        CheckDlgButton(hDlg, 0x482, (m->attrib >> 1) & 1);
        sprintf(buf, "%i", m->fogLevel >> 16);
        SetDlgItemTextA(hDlg, 0x3e9, buf);
        CheckDlgButton(hDlg, 0x50f, (m->attrib >> 5) & 1);
        CheckDlgButton(hDlg, 0x483, (m->attrib >> 2) & 1);
        sprintf(buf, "%i", (m->fogColor >> 16) & 0xff);
        SetDlgItemTextA(hDlg, 0x3ef, buf);
        sprintf(buf, "%i", (m->fogColor >> 8) & 0xff);
        SetDlgItemTextA(hDlg, 0x3f0, buf);
        sprintf(buf, "%i", m->fogColor & 0xff);
        SetDlgItemTextA(hDlg, 0x3f2, buf);
        CheckDlgButton(hDlg, 0x487, (m->attrib >> 4) & 1);
        i = (m->attrib >> 3) & 1;
        CheckDlgButton(hDlg, 0x485, i);
        SendMessageA(GetDlgItem(hDlg, 0x484), CB_ADDSTRING, 0, (LPARAM)textbin_Find("Weather", "NICE_DAY"));
        SendMessageA(GetDlgItem(hDlg, 0x484), CB_ADDSTRING, 0, (LPARAM)textbin_Find("Weather", "RAIN"));
        SendMessageA(GetDlgItem(hDlg, 0x484), CB_ADDSTRING, 0, (LPARAM)textbin_Find("Weather", "SNOW"));
        switch (m->weather) {
        case 0:
            i = SendMessageA(GetDlgItem(hDlg, 0x484), CB_FINDSTRINGEXACT, -1, (LPARAM)textbin_Find("Weather", "NICE_DAY"));
            break;
        case 1:
            i = SendMessageA(GetDlgItem(hDlg, 0x484), CB_FINDSTRINGEXACT, -1, (LPARAM)textbin_Find("Weather", "RAIN"));
            break;
        case 2:
            i = SendMessageA(GetDlgItem(hDlg, 0x484), CB_FINDSTRINGEXACT, -1, (LPARAM)textbin_Find("Weather", "SNOW"));
            break;
        }
        SendDlgItemMessageA(hDlg, 0x484, CB_SETCURSEL, i, 0);
        SetDlgItemInt(hDlg, 0x4cf, m->wind[0], FALSE);
        SetDlgItemInt(hDlg, 0x4ce, m->wind[1], FALSE);
        f = (MEDFILE *)GetDlgItem(hDlg, 0x438);
        SendMessageA((HWND)f, CB_RESETCONTENT, 0, 0);
        for (i = 0; i < 10; i++) {
            _itoa(i, buf, 10);
            SendMessageA((HWND)f, CB_ADDSTRING, 0, (LPARAM)buf);
        }
        SendMessageA((HWND)f, CB_SETCURSEL, m->maxSaves, 0);
        f = (MEDFILE *)GetDlgItem(hDlg, 0x43a);
        SendMessageA((HWND)f, MI_TBM_SETRANGE, TRUE, MAKELONG(0, 100));
        SendMessageA((HWND)f, MI_TBM_SETTICFREQ, 10, 0);
        SendMessageA((HWND)f, MI_TBM_SETPOS, TRUE, (int)(m->mapZoom * 100.0f));
        SetDlgItemInt(hDlg, 0x449, m->bonusExpiration, FALSE);
        SetDlgItemTextA(hDlg, 0x512, textbin_Find("Terrain", "TERRAIN_TYPE"));
        j = SendMessageA(GetDlgItem(hDlg, 0x511), CB_ADDSTRING, 0, (LPARAM)textbin_Find("Terrain", "DESERT"));
        SendMessageA(GetDlgItem(hDlg, 0x511), CB_SETITEMDATA, j, 0);
        if (m->terrainType == 0)
            SendMessageA(GetDlgItem(hDlg, 0x511), CB_SETCURSEL, j, 0);
        j = SendMessageA(GetDlgItem(hDlg, 0x511), CB_ADDSTRING, 0, (LPARAM)textbin_Find("Terrain", "JUNGLE"));
        SendMessageA(GetDlgItem(hDlg, 0x511), CB_SETITEMDATA, j, 1);
        if (m->terrainType == 1)
            SendMessageA(GetDlgItem(hDlg, 0x511), CB_SETCURSEL, j, 0);
        j = SendMessageA(GetDlgItem(hDlg, 0x511), CB_ADDSTRING, 0, (LPARAM)textbin_Find("Terrain", "SNOW"));
        SendMessageA(GetDlgItem(hDlg, 0x511), CB_SETITEMDATA, j, 2);
        if (m->terrainType == 2)
            SendMessageA(GetDlgItem(hDlg, 0x511), CB_SETCURSEL, j, 0);
        break;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            GetMed()->unknown758670[g_849833c] = 1;
            m->hardWin = 0;
            m->hardWin |= IsDlgButtonChecked(hDlg, 0x414) != 0;
            m->hardWin |= (IsDlgButtonChecked(hDlg, 0x415) != 0) << 1;
            m->hardWin |= (IsDlgButtonChecked(hDlg, 0x416) != 0) << 2;
            m->hardWin |= (IsDlgButtonChecked(hDlg, 0x417) != 0) << 3;
            m->hardWin |= (IsDlgButtonChecked(hDlg, 0x41b) != 0) << 4;
            m->hardWin |= (IsDlgButtonChecked(hDlg, 0x41d) != 0) << 5;
            m->hardWin |= (IsDlgButtonChecked(hDlg, 0x41e) != 0) << 6;
            m->hardWin |= (IsDlgButtonChecked(hDlg, 0x41f) != 0) << 7;
            m->winScores[0] = GetDlgItemInt(hDlg, 0x3ee, NULL, FALSE);
            m->winScores[1] = GetDlgItemInt(hDlg, 0x3fb, NULL, FALSE);
            m->winScores[2] = GetDlgItemInt(hDlg, 0x3f4, NULL, FALSE);
            m->winScores[3] = GetDlgItemInt(hDlg, 0x3f5, NULL, FALSE);
            m->winScores[4] = GetDlgItemInt(hDlg, 0x3f6, NULL, FALSE);
            m->winScores[5] = GetDlgItemInt(hDlg, 0x3f7, NULL, FALSE);
            m->winScores[6] = GetDlgItemInt(hDlg, 0x3f8, NULL, FALSE);
            m->winScores[7] = GetDlgItemInt(hDlg, 0x3f9, NULL, FALSE);
            m->hardLose = 0;
            m->hardLose |= IsDlgButtonChecked(hDlg, 0x41a) != 0;
            m->hardLose |= (IsDlgButtonChecked(hDlg, 0x419) != 0) << 1;
            m->hardLose |= (IsDlgButtonChecked(hDlg, 0x418) != 0) << 2;
            m->hardLose |= (IsDlgButtonChecked(hDlg, 0x41c) != 0) << 3;
            m->hardLose |= (IsDlgButtonChecked(hDlg, 0x422) != 0) << 4;
            m->hardLose |= (IsDlgButtonChecked(hDlg, 0x421) != 0) << 5;
            m->hardLose |= (IsDlgButtonChecked(hDlg, 0x420) != 0) << 6;
            m->hardLose |= (IsDlgButtonChecked(hDlg, 0x423) != 0) << 7;
            m->loseScores[0] = GetDlgItemInt(hDlg, 0x3f3, NULL, FALSE);
            m->loseScores[1] = GetDlgItemInt(hDlg, 0x3fc, NULL, FALSE);
            m->loseScores[2] = GetDlgItemInt(hDlg, 0x3fd, NULL, FALSE);
            m->loseScores[3] = GetDlgItemInt(hDlg, 0x3fe, NULL, FALSE);
            m->loseScores[4] = GetDlgItemInt(hDlg, 0x3ff, NULL, FALSE);
            m->loseScores[5] = GetDlgItemInt(hDlg, 0x408, NULL, FALSE);
            m->loseScores[6] = GetDlgItemInt(hDlg, 0x409, NULL, FALSE);
            m->loseScores[7] = GetDlgItemInt(hDlg, 0x40b, NULL, FALSE);
            hStatus = CreateDialogParamA(GetMed()->hInst, textbin_Find("Dialog Message", "STATUSDIALOG"),
                GetMed()->hWnd, StatusProc, 0);
            sprintf(buf, textbin_Find("Dialog Message", "LOADING..."), g_4bd950);
            SetDlgItemTextA(hStatus, 0xe74, buf);
            GetDlgItemTextA(hDlg, 0xed8, m->name, 0x4e);
            GetDlgItemTextA(hDlg, 0xed9, m->designer, 0x4e);
            GetDlgItemTextA(hDlg, 0xef4, m->cnvFile, 0xd);
            GetDlgItemTextA(hDlg, 0xef6, m->ttFile, 0xd);
            m->defVal[0] = GetDlgItemInt(hDlg, 0x402, NULL, TRUE);
            m->defVal[1] = GetDlgItemInt(hDlg, 0x403, NULL, TRUE);
            m->defVal[2] = GetDlgItemInt(hDlg, 0x400, NULL, FALSE);
            m->defVal[3] = GetDlgItemInt(hDlg, 0x401, NULL, FALSE);
            MI_GETNAME(0xeda);
            if (_stricmp(m->terrain, buf)) {
                strcpy(m->terrain, buf);
                ItemsToAbsolute(&g_38a25a0[g_849833c]);
                MedLoadTerrain(&g_38a25a0[g_849833c]);
                ItemsToRelative(&g_38a25a0[g_849833c]);
                med_LoadTrn(GetMed(), m->terrain);
            }
            MI_GETNAME(0x486);
            if (_stricmp(m->envName, buf)) {
                strcpy(m->envName, buf);
                LoadEnvName(&g_38a25a0[g_849833c]);
            }
            MI_GETNAME(0xedc);
            if (_stricmp(m->tileFile, buf)) {
                strcpy(m->tileFile, buf);
                MedLoadTerrain(&g_38a25a0[g_849833c]);
                med_ReloadTiles(GetMed(), m->tileFile);
            }
            n = SendMessageA(GetDlgItem(hDlg, 0xee4), CB_GETCURSEL, 0, 0);
            if (n != -1)
                m->playerType = (char)SendMessageA(GetDlgItem(hDlg, 0xee4), CB_GETITEMDATA, n, 0);
            else
                m->playerType = 1;
            m->terrainType = SendMessageA(GetDlgItem(hDlg, 0xedb), CB_GETCURSEL, 0, 0);
            m->winConds[0] = MI_GETCOND(0x496);
            m->winConds[1] = MI_GETCOND(0x497);
            m->winConds[2] = MI_GETCOND(0x498);
            m->winConds[3] = MI_GETCOND(0x499);
            m->winConds[4] = MI_GETCOND(0x4a4);
            m->winConds[5] = MI_GETCOND(0x4a6);
            m->winConds[6] = MI_GETCOND(0x4a7);
            m->winConds[7] = MI_GETCOND(0x4a8);
            m->loseConds[0] = MI_GETCOND(0x49a);
            m->loseConds[1] = MI_GETCOND(0x49b);
            m->loseConds[2] = MI_GETCOND(0x49c);
            m->loseConds[3] = MI_GETCOND(0x49d);
            m->loseConds[4] = MI_GETCOND(0x4ab);
            m->loseConds[5] = MI_GETCOND(0x4ac);
            m->loseConds[6] = MI_GETCOND(0x4ad);
            m->loseConds[7] = MI_GETCOND(0x4ae);
            GetDlgItemTextA(hDlg, 0xee8, buf, 0x20);
            m->arty = atoi(buf);
            m->visibleIf = 0;
            for (i = 1; i < 31; i++) {
                if (IsDlgButtonChecked(hDlg, 0xf14 + i) == 1)
                    m->visibleIf |= 1 << i;
            }
            MI_GETFLAG(0xeed, 0x1000000);
            MI_GETFLAG(0xeee, 0x2000000);
            MI_GETFLAG(0xef2, 0x20000000);
            MI_GETFLAG(0xeef, 0x4000000);
            MI_GETFLAG(0xef3, 0x40000000);
            MI_GETFLAG(0xef1, 0x10000000);
            MI_GETFLAG(0xef7, 0x800000);
            MI_GETFLAG(0xef8, 0x80000000);
            MI_GETFLAG(0xef9, 0x8000000);
            /* retail bug: the mask also clears 0x400000 (NVG on at the start) */
            if (IsDlgButtonChecked(hDlg, 0xef5) == 1)
                m->attrib |= 0x100000;
            else
                m->attrib &= 0xffafffff;
            MI_GETFLAG(0xefa, 0x400000);
            MI_GETFLAG(0x488, 0x200000);
            MI_GETFLAG(0x481, 0x1);
            GetDlgItemTextA(hDlg, 0x3ea, buf, 0x20);
            m->waterLevel = atoi(buf);
            MI_GETFLAG(0x482, 0x2);
            MI_GETFLAG(0x50f, 0x20);
            GetDlgItemTextA(hDlg, 0x3e9, buf, 0x20);
            n = atoi(buf);
            if (n < 0)
                n = 0;
            else if (n > 2000)
                n = 2000;
            m->fogLevel = n << 16;
            MI_GETFLAG(0x483, 0x4);
            GetDlgItemTextA(hDlg, 0x3ef, buf, 0x20);
            m->fogColor = (atoi(buf) & 0xff) << 16;
            GetDlgItemTextA(hDlg, 0x3f0, buf, 0x20);
            m->fogColor |= (atoi(buf) & 0xff) << 8;
            GetDlgItemTextA(hDlg, 0x3f2, buf, 0x20);
            m->fogColor |= atoi(buf) & 0xff;
            MI_GETFLAG(0x487, 0x10);
            MI_GETFLAG(0x485, 0x8);
            m->weather = SendMessageA(GetDlgItem(hDlg, 0x484), CB_GETCURSEL, 0, 0);
            n = SendDlgItemMessageA(hDlg, 0xee1, CB_GETCURSEL, 0, 0);
            m->teamPrimary = SendDlgItemMessageA(hDlg, 0xee1, CB_GETITEMDATA, n, 0);
            n = SendDlgItemMessageA(hDlg, 0xee2, CB_GETCURSEL, 0, 0);
            m->teamSecondary = SendDlgItemMessageA(hDlg, 0xee2, CB_GETITEMDATA, n, 0);
            m->wind[0] = GetDlgItemInt(hDlg, 0x4cf, NULL, FALSE);
            if (m->wind[0] >= 45)
                m->wind[0] = 45;
            m->wind[1] = GetDlgItemInt(hDlg, 0x4ce, NULL, FALSE);
            n = SendMessageA(GetDlgItem(hDlg, 0x438), CB_GETCURSEL, 0, 0);
            if (n != -1)
                m->maxSaves = n;
            m->bonusExpiration = GetDlgItemInt(hDlg, 0x449, NULL, FALSE);
            /* retail bug: the position of the slider goes into the handle of
               the status window, thus the status window stays open */
            m->mapZoom = (int)SendDlgItemMessageA(hDlg, 0x43a, MI_TBM_GETPOS, 0, 0) * 0.01f;
            i = SendMessageA(GetDlgItem(hDlg, 0x511), CB_GETCURSEL, 0, 0);
            m->terrainType = SendMessageA(GetDlgItem(hDlg, 0x511), CB_GETITEMDATA, i, 0);
            if (hStatus)
                DestroyWindow(hStatus);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, 1);
            return TRUE;
        case 0xef5:
            if (!IsDlgButtonChecked(hDlg, 0xef5)) {
                EnableWindow(GetDlgItem(hDlg, 0xefa), FALSE);
                CheckDlgButton(hDlg, 0xefa, BST_UNCHECKED);
            } else {
                EnableWindow(GetDlgItem(hDlg, 0xefa), TRUE);
            }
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
        if (g_8c082c0[i].itemClass == cls && (g_cmdShowAll || !(g_8c082c0[i].flags & 0x2000))) {
            n = SendMessageA(hList, LB_ADDSTRING, 0, (LPARAM)g_8c082b0[i].name);
            SendMessageA(hList, LB_SETITEMDATA, n, i);
        }
    }
}

/* 0x4050c0 */
/* near: WM_PAINT: retail keeps hdc on the stack and GetDlgItem in ebp
   (ours: hdc in ebp; the names, the place of the declaration and a block
   did not change it); thus the scratch registers of the later code differ.
   WM_COMMAND: retail has its own InvalidateRect in the cases 0xaf4 and
   IDC_ITEMLIST and a part of it in 0xaf8 (ours: they jump to the common
   code after the switch). Each case of WM_DRAWITEM has its own RECT: then
   VC6 merges the tails as retail. */
BOOL CALLBACK ItemDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    int tab = 0x2d;
    HDC hdc;
    RECT rc;
    PAINTSTRUCT ps;
    char buf[0x50];
    char name[0x200];
    int sel;
    int i, n;
    int style;
    HWND hList;
    HWND hWnd;

    switch (msg) {
    case WM_DRAWITEM:
        switch (wParam) {
        case IDC_CIRCLE: {
            DRAWITEMSTRUCT *dis = (DRAWITEMSTRUCT *)lParam;
            MEDBITMAP *b;
            RECT r;

            n = g_4a7158;
            GetWindowRect(dis->hwndItem, &r);
            b = &GetMed()->buttons[2 + n];
            if (b)
                med_4309d0(b, dis->hDC, 0, 0, r.right - r.left, r.bottom - r.top);
            return FALSE;
        }
        case IDC_RECT: {
            DRAWITEMSTRUCT *dis = (DRAWITEMSTRUCT *)lParam;
            MEDBITMAP *b;
            RECT r;

            n = g_4a7158 == 0;
            GetWindowRect(dis->hwndItem, &r);
            b = &GetMed()->buttons[n];
            if (b)
                med_4309d0(b, dis->hDC, 0, 0, r.right - r.left, r.bottom - r.top);
            return FALSE;
        }
        }
        return FALSE;
    case WM_PAINT:
        hdc = BeginPaint(hDlg, &ps);
        GetClientRect(hDlg, &rc);
        sel = SendMessageA(GetDlgItem(hDlg, IDC_ITEMLIST), LB_GETCURSEL, 0, 0);
        if (sel != -1) {
            GetItemClass(hDlg);
            if (GetMed()->unknown76cb78[g_849833c] && g_4a7134 == 0x65 && sel >= 3) {
                DrawTileImage(hdc, GetMed()->unknown76cb78[g_849833c], sel - 3, rc.right - 0xd2, rc.top + 10);
                EndPaint(hDlg, &ps);
                return TRUE;
            }
            g_4a7138 = SendMessageA(GetDlgItem(hDlg, IDC_ITEMLIST), LB_GETITEMDATA, sel, 0);
            if (g_4a7138 != -1)
                med_LoadButtonImage(g_8c082c0[g_4a7138].unknown2c, hdc, rc.right - 0xd2, rc.top + 10);
        }
        EndPaint(hDlg, &ps);
        return TRUE;
    case WM_INITDIALOG:
        SetDlgItemTextA(hDlg, IDCANCEL, textbin_Find("Dialog Message", "CANCEL"));
        InitImage(&GetMed()->buttons[0]);
        InitImage(&GetMed()->buttons[1]);
        style = 0;
        if (!LoadPicture(&GetMed()->buttons[0], "rect_up.pcx")) {
            style = BS_OWNERDRAW;
            if (LoadPicture(&GetMed()->buttons[1], "rect_dn.pcx"))
                LoadPicture(&GetMed()->buttons[1], "rect_up.pcx");
        }
        hWnd = CreateWindowExA(0, "button", "RECT", style | 0x4c000000, 0x218, 0xbf, 0x18, 0x18,
            hDlg, (HMENU)IDC_RECT, GetMed()->hInst, 0);
        GetMed()->unknown76cb80 = hWnd;
        InitImage(&GetMed()->buttons[2]);
        InitImage(&GetMed()->buttons[3]);
        style = 0;
        if (!LoadPicture(&GetMed()->buttons[2], "circle_up.pcx")) {
            style = BS_OWNERDRAW;
            if (LoadPicture(&GetMed()->buttons[3], "circle_dn.pcx"))
                LoadPicture(&GetMed()->buttons[3], "circle_up.pcx");
        }
        hWnd = CreateWindowExA(0, "button", "CIRC", style | 0x4c000000, 0x230, 0xbf, 0x18, 0x18,
            hDlg, (HMENU)IDC_CIRCLE, GetMed()->hInst, 0);
        GetMed()->unknown76cb80 = hWnd;
        SetDlgItemTextA(hDlg, 0x4b4, textbin_Find("Dialog Message", "TYPE"));
        SetDlgItemTextA(hDlg, 0xaf0, textbin_Find("Dialog Message", "FOLIAGE"));
        SetDlgItemTextA(hDlg, 0xaf1, textbin_Find("Dialog Message", "DECORATIONS"));
        SetDlgItemTextA(hDlg, 0xaf2, textbin_Find("Dialog Message", "PEOPLE"));
        SetDlgItemTextA(hDlg, 0xaf3, textbin_Find("Dialog Message", "BUILDINGS"));
        SetDlgItemTextA(hDlg, 0xaf4, textbin_Find("Dialog Message", "VEHICLES"));
        SetDlgItemTextA(hDlg, 0xaf5, textbin_Find("Dialog Message", "OBJECTS"));
        SetDlgItemTextA(hDlg, 0xaf6, textbin_Find("Dialog Message", "POWERUP"));
        SetDlgItemTextA(hDlg, 0xaf7, textbin_Find("Dialog Message", "MARKERS"));
        SetDlgItemTextA(hDlg, 0xaf8, textbin_Find("Dialog Message", "MEDFLY"));
        SetDlgItemTextA(hDlg, IDC_FACING, textbin_Find("Dialog Message", "RANDOM_FACING"));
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
        if (g_4a7140)
            CheckDlgButton(hDlg, IDC_FACING, 1);
        else
            CheckDlgButton(hDlg, IDC_FACING, 0);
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
            if (g_4a7158)
                CheckDlgButton(hDlg, IDC_CIRCLE, 1);
            else
                CheckDlgButton(hDlg, IDC_CIRCLE, 0);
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
            GetMed()->unknown758670[g_849833c] = 1;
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
            if (g_4a7150) {
                BOOL ok;

                g_4a7154 = GetDlgItemInt(hDlg, IDC_AREACOUNT, &ok, FALSE);
            }
            EndDialog(hDlg, 1);
            return TRUE;
        case IDC_RECT:
            g_4a7158 = 0;
            return FALSE;
        case 0xaf2:
            FillItemList(hDlg, 3);
            break;
        case 0xaf1:
            FillItemList(hDlg, 2);
            break;
        case 0xaf0:
            FillItemList(hDlg, 9);
            break;
        case 0xaf3:
            FillItemList(hDlg, 5);
            break;
        case 0xaf8:
            SendMessageA(GetDlgItem(hDlg, IDC_ITEMLIST), LB_RESETCONTENT, 0, 0);
            for (i = 0; i < GetMed()->numAiTypes[g_849833c]; i++)
                SendMessageA(GetDlgItem(hDlg, IDC_ITEMLIST), LB_ADDSTRING, 0,
                    (LPARAM)GetMed()->aiTypes[g_849833c][i].name);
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
        default:
            return FALSE;
        }
        InvalidateRect(hDlg, &rc, TRUE);
        return TRUE;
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
                ShowRateControls(hDlg);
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

/* ------------------------------------------------------------------ */
/* The tables of names after 0x4a7180 (here, after the functions: before
   them they change the registers that MissionInfoDlgProc gives to two
   imported functions). */

/* 0x4a71a8: the rifles (no code reads this table) */
MEDCLASSNAME g_4a71a8[] = {
    { 1, "PSG1" },
    { 2, "BL50" },
    { 4, "M40A1" },
    { 8, "M249" },
    { 9, "FNMAG" },
    { 10, "MASTER_KEY" },
    { 11, "G11" },
    { 12, "STEYR" },
    { 13, "AK47" },
    { 14, "OICW" },
    { 19, "UAR" },
    { 20, "MM1" },
    { 21, "PANCOR" },
    { -1, NULL }
};

/* 0x4a7218: the submachine guns (no code reads this table) */
MEDCLASSNAME g_4a7218[] = {
    { 15, "H&K_MP5_SD" },
    { 16, "UMP" },
    { 17, "CALICO" },
    { -1, NULL }
};

/* 0x4a7238: the pistols (no code reads this table) */
MEDCLASSNAME g_4a7238[] = {
    { 5, "SOCOM" },
    { 6, "SOCOMS" },
    { 7, "GLOCK" },
    { 18, "HK_P11" },
    { -1, NULL }
};

/* 0x4a7260: the explosives (no code reads this table) */
MEDCLASSNAME g_4a7260[] = {
    { 23, "ROCKET" },
    { 28, "SATCHEL" },
    { 29, "CLAYMORE" },
    { -1, NULL }
};

/* 0x4a7280: the items (no code reads this table) */
MEDCLASSNAME g_4a7280[] = {
    { 31, "DOUBLE_AMMO" },
    { 32, "KEVLAR_VEST" },
    { 33, "LARV" },
    { -1, NULL }
};

/* 0x4a72a0: the weapons (meddlg.c) */
MEDCLASSNAME g_4a72a0[] = {
    { 0, "NONE" },
    { 43, "KNIFE" },
    { 5, "SOCOM" },
    { 6, "SOCOMS" },
    { 7, "GLOCK_SEMI" },
    { 8, "GLOCK_AUTO" },
    { 35, "HK_P11" },
    { 26, "MP5_AUTO" },
    { 27, "MP5_BURST" },
    { 28, "MP5_SEMI" },
    { 29, "UMP_AUTO" },
    { 30, "UMP_BURST" },
    { 31, "UMP_SEMI" },
    { 32, "CALICO_AUTO" },
    { 33, "CALICO_BURST" },
    { 34, "CALICO_SEMI" },
    { 11, "M4_BURST" },
    { 12, "M4_SEMI" },
    { 13, "M4_SHOTGUN" },
    { 14, "G11_AUTO" },
    { 15, "G11_BURST" },
    { 16, "G11_SEMI" },
    { 17, "STEYR_BURST" },
    { 18, "STEYR_SEMI" },
    { 19, "STEYR_GRENADE" },
    { 20, "AK47_AUTO" },
    { 21, "AK47_BURST" },
    { 22, "AK47_SEMI" },
    { 23, "OICW_BURST" },
    { 24, "OICW_SEMI" },
    { 25, "OICW_GRENADE" },
    { 36, "UAR_AUTO" },
    { 37, "UAR_SEMI" },
    { 1, "PSG1" },
    { 2, "BL50" },
    { 4, "M40A1" },
    { 9, "M249" },
    { 10, "FNMAG" },
    { 38, "MM1" },
    { 39, "PANCOR_AUTO" },
    { 40, "PANCOR_SEMI" },
    { 42, "ROCKET" },
    { 44, "GRENADE_FRAG" },
    { 45, "GRENADE_DELAYED" },
    { -1, NULL }
};

/* 0x4a7408: the fields of the conditions (dialogs.c) */
MEDCLASSNAME g_4a7408[] = {
    { -1, "NONE" },
    { 1, "LAYER" },
    { 10, "MAXATTACKDIST" },
    { 11, "MAXDIST" },
    { 12, "MINDIST" },
    { 13, "GROUP" },
    { 14, "TEAM" },
    { 16, "WEAPON_ACCURACY1" },
    { 17, "WEAPON_ACCURACY2" },
    { 18, "PERCEPTION" },
    { 19, "LIST" },
    { 20, "NUMBER" },
    { 21, "ACTIVE_AREA" },
    { -1, NULL }
};

/* 0x4a7478: the colours of the 2D map (meddlg.c) */
MEDCLASSNAME g_4a7478[] = {
    { 0, "NONE" },
    { 1, "WHITE" },
    { 2, "BLACK" },
    { 3, "GREEN" },
    { 4, "BLUE" },
    { 5, "YELLOW" },
    { 6, "RED" },
    { 7, "VIOLET" },
    { 8, "ORANGE" },
    { 9, "GRAY" },
    { 10, "DARKBLUE" },
    { 11, "INVISIBLE" },
    { -1, NULL }
};
