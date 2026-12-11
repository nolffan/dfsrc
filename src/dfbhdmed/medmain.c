/*
 * medmain.c: the main window of the mission editor (range e07).
 *
 * The functions 0x42a290..0x42fbc0 of dfbhdmed.exe: the creation of the
 * main window, the check marks of the menus, the texts of the menus, the
 * buttons of the map, the start of the editor and the preferences.
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>

/* An item of a page (an object of the mission). The size is 0x17c. */
typedef struct MEDITEM {
    int f0;                     /* +0x00 */
    char unknown4[0x8 - 0x4];
    int type;                   /* +0x08 */
    int x;                      /* +0x0c */
    int y;                      /* +0x10 */
    int z;                      /* +0x14 */
    char unknown18[0xd8 - 0x18];
    int model;                  /* +0xd8 the index in the model table */
    char unknowndc[0x17c - 0xdc];
} MEDITEM;

/* A page (a mission). The editor has two (PAGE_1, PAGE_2). The size is
   0x1951ec8. */
typedef struct MEDPAGE {
    char unknown0[0x15c137c];
    int nitems;                 /* +0x15c137c */
    MEDITEM items[8096];        /* +0x15c1380 */
    int nsel;                   /* +0x18b0500 the number of selected items */
    int sel[1];                 /* +0x18b0504 the indices of the selected items */
    char unknown18b0508[0x1951ec8 - 0x18b0508];
} MEDPAGE;

/* A model of the model table (g_8c082c0). The size is 0x358. */
typedef struct MEDMODEL {
    char unknown0[0x28];
    int f28;                    /* +0x28 */
    char name[0x9c - 0x2c];     /* +0x2c */
    int f9c;                    /* +0x9c the loaded model */
    char unknowna0[0x358 - 0xa0];
} MEDMODEL;

extern MEDPAGE g_5fe7e0;    /* 0x5fe7e0 the page of the clipboard */
extern MEDPAGE g_1f506c0;   /* 0x1f506c0 a page for the copies */
extern MEDPAGE g_38a25a0[2];    /* 0x38a25a0 the two pages */
extern int g_849833c;       /* 0x849833c the current page */

/* The globals of this file. */
MENUITEMINFO g_568068;      /* 0x568068 for the texts of the mouse menu */
MENUITEMINFO g_568298;      /* 0x568298 for the texts of the item menu */
MENUITEMINFO g_5682c8;      /* 0x5682c8 for the texts of the main menu */

/* The globals of other ranges (the main file of the editor). */
extern HMENU g_84983f0;     /* 0x84983f0 the main menu */
extern HMENU g_84983f4;     /* 0x84983f4 the mouse menu */
extern int g_8498320;       /* 0x8498320 */
extern int g_8498328;       /* 0x8498328 */
extern int g_8c05450;       /* 0x8c05450 */
extern int g_8498330;       /* 0x8498330 */
extern int g_849831c;       /* 0x849831c the view mode (0, 1, 2, 4) */
extern int g_849832c;       /* 0x849832c */
extern int g_8498338;       /* 0x8498338 the size of the grid (1/256 m) */
extern HWND g_8498424;      /* 0x8498424 the window of the grid size */
extern char g_8498380[];    /* 0x8498380 the class name of the main window */
extern HINSTANCE g_8498398; /* 0x8498398 the instance */
extern HWND g_84983a0;      /* 0x84983a0 the main window */
extern int g_8c04ef8[2];    /* 0x8c04ef8 */
extern int g_8bf0a04;       /* 0x8bf0a04 */
extern int g_8c09838;       /* 0x8c09838 */
extern int g_8c09820;       /* 0x8c09820 */
extern int g_8c09c40;       /* 0x8c09c40 */
extern int g_8c09c44;       /* 0x8c09c44 */
extern int g_8c09c48;       /* 0x8c09c48 */
extern int g_8c09c4c;       /* 0x8c09c4c */
extern int g_8c09c50;       /* 0x8c09c50 */
extern int g_8498300;       /* 0x8498300 flags */
extern int g_8498340;       /* 0x8498340 */
extern int g_8bf09f0[2];    /* 0x8bf09f0 the page was changed */
extern int g_8c09894;       /* 0x8c09894 */
extern HWND g_84983e0;      /* 0x84983e0 */
extern HWND g_84983d8;      /* 0x84983d8 the window of the map */
extern int g_8c0984c;       /* 0x8c0984c */
extern int g_8c09850;       /* 0x8c09850 */
extern int g_8c09854;       /* 0x8c09854 */
extern int g_8c09858;       /* 0x8c09858 */
extern int g_8c0985c;       /* 0x8c0985c */
extern int g_8c09860;       /* 0x8c09860 */
extern MEDMODEL *g_8c082c0; /* 0x8c082c0 the model table */

/* The functions of other ranges. */
char *med_444c60(const char *section, const char *key);    // 0x444c60 the text of a key
BOOL CALLBACK med_414830(HWND, UINT, WPARAM, LPARAM);      // 0x414830 a dialog procedure
BOOL CALLBACK med_409280(HWND, UINT, WPARAM, LPARAM);      // 0x409280 a dialog procedure
BOOL CALLBACK med_40e110(HWND, UINT, WPARAM, LPARAM);      // 0x40e110 the NUMERICMC dialog procedure
int med_414820(void);                                      // 0x414820
void med_43d690(MEDPAGE *pg);                              // 0x43d690
void med_417100(MEDPAGE *pg);                              // 0x417100
void med_436680(MEDPAGE *pg);                              // 0x436680 clears a page
void med_43e0f0(MEDPAGE *dst, MEDPAGE *src, int a, int b, int c, int d, int e); // 0x43e0f0 copies the selection
int med_424f90(MEDPAGE *pg, int x, int y);                // 0x424f90 the height of the ground
void med_43f090(MEDPAGE *dst, int *item, int dx, int dy, int dz, int e); // 0x43f090 adds a copy of an item
void med_43d3d0(MEDPAGE *pg);                              // 0x43d3d0 deletes the selected items
BOOL CALLBACK med_401f70(HWND, UINT, WPARAM, LPARAM);      // 0x401f70 the STATUSDIALOG procedure
int med_4439b0(const char *name, int *info);               // 0x4439b0 loads a model
void med_42df30(char *a, int b, int c, int d, int e, int f); // 0x42df30 (e07)
void med_42b0c0(void);                                     // 0x42b0c0 (e07)

// 0x42a9c0
void med_CheckMenus(void)
{
    UINT f;

    f = g_8498320 ? MF_CHECKED : MF_UNCHECKED;
    CheckMenuItem(g_84983f0, 0xa3, f);
    CheckMenuItem(g_84983f4, 0xa3, f);
    f = g_8498328 ? MF_CHECKED : MF_UNCHECKED;
    CheckMenuItem(g_84983f0, 0x9c53, f);
    CheckMenuItem(g_84983f4, 0x9c53, f);
    f = g_8c05450 ? MF_CHECKED : MF_UNCHECKED;
    CheckMenuItem(g_84983f0, 0xf2, f);
    CheckMenuItem(g_84983f4, 0xf2, f);
    CheckMenuItem(g_84983f0, 0x91, g_8498330 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(g_84983f0, 0x65, g_849831c == 0 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(g_84983f0, 0x66, g_849831c == 1 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(g_84983f0, 0x67, g_849831c == 2 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(g_84983f0, 0x69, g_849831c == 4 ? MF_CHECKED : MF_UNCHECKED);
    f = g_849832c == 0 ? MF_CHECKED : MF_UNCHECKED;
    CheckMenuItem(g_84983f0, 0xda, f);
    CheckMenuItem(g_84983f4, 0xda, f);
    f = g_849832c == 1 ? MF_CHECKED : MF_UNCHECKED;
    CheckMenuItem(g_84983f0, 0xdb, f);
    CheckMenuItem(g_84983f4, 0xdb, f);
    f = g_849832c == 2 ? MF_CHECKED : MF_UNCHECKED;
    CheckMenuItem(g_84983f0, 0x9c4a, f);
    CheckMenuItem(g_84983f4, 0x9c4a, f);
}

// 0x42ab70
void med_ShowGridSize(void)
{
    char buf[80];

    if (g_8498338 >= 256)
        sprintf(buf, med_444c60("Med Window Text", "DF_GRID_SIZE_M"), g_8498338 >> 8);
    else
        sprintf(buf, med_444c60("Med Window Text", "DF_GRID_SIZE_CM"), g_8498338 * 0.390625);
    SetWindowTextA(g_8498424, buf);
}

// 0x42abf0
// near: esi and edi are exchanged (the count and the index); names and the
// form of the count did not change it.
void med_42abf0(void)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    int i;

    if (pg->nsel == 0)
        return;
    if (g_8498380 && g_8c04ef8[g_849833c] && g_8bf0a04) {
        for (i = 0; i < pg->nsel; i++) {
            if (pg->items[pg->sel[i]].type == 0x65 && pg->items[pg->sel[i]].f0 >= 3) {
                DialogBoxParamA(g_8498398, MAKEINTRESOURCE(0x1792), g_84983a0, med_414830, 0);
                return;
            }
        }
    } else {
        DialogBoxParamA(g_8498398, MAKEINTRESOURCE(0x66), g_84983a0, med_409280, 0);
        CheckDlgButton(g_84983a0, 0x404, med_414820());
        med_43d690(&g_38a25a0[g_849833c]);
        med_42b0c0();
    }
    med_417100(&g_38a25a0[g_849833c]);
}

// 0x42ad10
void med_42ad10(void)
{
    if (g_38a25a0[g_849833c].nsel == 0)
        return;
    if (g_8c09838)
        return;
    if (g_8c09820)
        return;
    DialogBoxParamA(g_8498398, "NUMERICMC", g_84983a0, med_40e110, 0);
    if (g_8c09c50)
        return;
    if (g_8c09c40) {
        med_42df30(g_8498380, g_8c09c44, g_8c09c48, g_8c09c4c, g_8498300 & 0x800000, 0);
        return;
    }
    med_436680(&g_1f506c0);
    med_43e0f0(&g_1f506c0, &g_38a25a0[g_849833c], 0, 0, 0, 0, 0);
    med_43e0f0(&g_38a25a0[g_849833c], &g_1f506c0, g_8c09c44, g_8c09c48, g_8c09c4c, g_8498340, 0);
}

// 0x42ae20
void med_Cut(void)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    int x0, y0;
    int x, y, z;
    int i;

    med_436680(&g_5fe7e0);
    if (pg->nsel == 0)
        return;
    g_8bf09f0[g_849833c] = 1;
    x0 = pg->items[pg->sel[pg->nsel - 1]].x;
    y0 = pg->items[pg->sel[pg->nsel - 1]].y;
    for (i = 0; i < pg->nsel; i++) {
        x = pg->items[pg->sel[i]].x;
        y = pg->items[pg->sel[i]].y;
        if (g_8498300 & 0x800000) {
            g_8c09894 = 1;
            z = med_424f90(pg, x, y);
        } else {
            z = g_8c09894 = 0;
        }
        med_43f090(&g_5fe7e0, &pg->items[pg->sel[i]].f0, -x0, -y0, z, 0);
    }
    med_43d3d0(pg);
    InvalidateRect(g_84983e0, NULL, TRUE);
    InvalidateRect(g_84983d8, NULL, TRUE);
}

// 0x42af50
void med_Copy(void)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    int x0, y0;
    int x, y, z;
    int i;

    med_436680(&g_5fe7e0);
    if (pg->nsel == 0)
        return;
    x0 = pg->items[pg->sel[pg->nsel - 1]].x;
    y0 = pg->items[pg->sel[pg->nsel - 1]].y;
    for (i = 0; i < pg->nsel; i++) {
        x = pg->items[pg->sel[i]].x;
        y = pg->items[pg->sel[i]].y;
        if (g_8498300 & 0x800000) {
            g_8c09894 = 1;
            z = med_424f90(pg, x, y);
        } else {
            z = g_8c09894 = 0;
        }
        med_43f090(&g_5fe7e0, &pg->items[pg->sel[i]].f0, -x0, -y0, z, 0);
    }
}

// 0x42b040
// near: retail stores g_8bf09f0[page] before the six zero stores, ours after
// them (in each place of the statement in the source).
void med_Paste(void)
{
    if (g_5fe7e0.nsel == 0)
        return;
    if (g_8c09838 == 0x10)
        g_8c09838 = 0;
    else if (g_8c09838 != 0)
        return;
    if (g_8c09820 != 0)
        return;
    g_8bf09f0[g_849833c] = 1;
    g_8c0984c = 0;
    g_8c09850 = 0;
    g_8c09854 = 0;
    g_8c09858 = 0;
    g_8c0985c = 0;
    g_8c09860 = 0;
    g_8c09838 = 0xb;
    InvalidateRect(g_84983d8, NULL, FALSE);
}

// 0x42b0c0
void med_LoadModels(void)
{
    char buf[120];
    int info;
    HWND dlg = NULL;
    int p;
    int i;

    for (p = 0; p < 2; p++) {
        for (i = 0; i < g_38a25a0[p].nitems; i++) {
            MEDMODEL *m = &g_8c082c0[g_38a25a0[p].items[i].model];
            if (m->f9c == 0 && m->name[0] && m->f28 != 3) {
                if (!dlg) {
                    dlg = CreateDialogParamA(g_8498398, med_444c60("Dialog Message", "STATUSDIALOG"), g_84983a0, med_401f70, 0);
                    SetDlgItemTextA(dlg, 0xe74, med_444c60("Dialog Message", "LOADINGMODELS"));
                }
                sprintf(buf, med_444c60("Dialog Message", "LOADING..."), g_8c082c0[g_38a25a0[p].items[i].model].name);
                SetDlgItemTextA(dlg, 0xe74, buf);
                g_8c082c0[g_38a25a0[p].items[i].model].f9c = med_4439b0(g_8c082c0[g_38a25a0[p].items[i].model].name, &info);
            }
        }
    }
    if (dlg)
        DestroyWindow(dlg);
}

// 0x42b250
void med_SetMainMenuTexts(HMENU menu)
{
    HMENU file, edit, view, tools, page, info;

    g_5682c8.cbSize = sizeof(MENUITEMINFO);
    g_5682c8.fMask = MIIM_TYPE;
    g_5682c8.fType = MFT_STRING;
    g_5682c8.dwTypeData = med_444c60("Menu Text", "FILE");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 0, TRUE, &g_5682c8);
    file = GetSubMenu(menu, 0);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "FILE_CLEAR");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(file, 0x86, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "FILE_OPEN");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(file, 0x87, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "FILE_SAVEAS");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(file, 0x88, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "FILE_EXPORT");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(file, 0xcf, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "FILE_SAVEANDEXPORT");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(file, 0x9c5b, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "FILE_EXIT");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(file, 0x89, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 1, TRUE, &g_5682c8);
    edit = GetSubMenu(menu, 1);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_UNDO");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0x9c4e, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_REDO");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0x9c4f, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_CUT");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xa0, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_COPY");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0x6b, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_PASTE");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xa1, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_DELETE");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xa2, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_INSERTMODE");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xa3, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_BRIEFING");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0x9c47, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_GENERALINFO");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xb9, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_SELECTSSN");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0x9c56, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_GROUPS");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xe1, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_AREATRIGGERS");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0x9c44, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_WAYPOINTS");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xdf, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_EVENTS");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xe0, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_LAYERNAMES");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xe7, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_REPLACE");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0x9c59, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "VIEW");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 2, TRUE, &g_5682c8);
    view = GetSubMenu(menu, 2);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "VIEW_BYLAYER");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 0x9c4a, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "VIEW_BYTYPE");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 0xda, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "VIEW_BYSIDE");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 0xdb, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "VIEW_SELECTBLINK");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 0x9c4d, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_SELECTSSN");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 0x9c56, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "TOOLS");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 3, TRUE, &g_5682c8);
    tools = GetSubMenu(menu, 3);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "TOOLS_TILER");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 0xf2, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "TOOLS_BLINK");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 0x9c4b, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_SORTOBJ");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(tools, 0x9c57, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "PAGE");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 4, TRUE, &g_5682c8);
    page = GetSubMenu(menu, 4);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "PAGE_1");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(page, 0xa5, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "PAGE_2");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(page, 0xa6, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "INFO");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 5, TRUE, &g_5682c8);
    info = GetSubMenu(menu, 5);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "INFO_ABOUTDFMED");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(info, 0x9c46, FALSE, &g_5682c8);
}

// 0x42bb20
void med_SetMouseMenuTexts(HMENU menu)
{
    g_568068.cbSize = sizeof(MENUITEMINFO);
    g_568068.fMask = MIIM_TYPE;
    g_568068.fType = MFT_STRING;
    g_568068.dwTypeData = med_444c60("Menu Text", "EDIT_INSERTMODE");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0xa3, FALSE, &g_568068);
    g_568068.dwTypeData = med_444c60("Menu Text", "EDIT_DEPTHPIXELMODE");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0x9c53, FALSE, &g_568068);
    g_568068.dwTypeData = med_444c60("Menu Text", "TOOLS_TILER");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0xf2, FALSE, &g_568068);
    g_568068.dwTypeData = med_444c60("Menu Text", "EDIT_PASTE");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0xa1, FALSE, &g_568068);
    g_568068.dwTypeData = med_444c60("Menu Text", "MOUSE_UNHIDEALL");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0xba, FALSE, &g_568068);
    g_568068.dwTypeData = med_444c60("Menu Text", "VIEW_BYLAYER");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0x9c4a, FALSE, &g_568068);
    g_568068.dwTypeData = med_444c60("Menu Text", "VIEW_BYTYPE");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0xda, FALSE, &g_568068);
    g_568068.dwTypeData = med_444c60("Menu Text", "VIEW_BYSIDE");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0xdb, FALSE, &g_568068);
    g_568068.dwTypeData = med_444c60("Menu Text", "MOUSE_EXITPROGRAM");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0x89, FALSE, &g_568068);
}

// 0x42bd40
void med_SetItemMenuTexts(HMENU menu)
{
    g_568298.cbSize = sizeof(MENUITEMINFO);
    g_568298.fMask = MIIM_TYPE;
    g_568298.fType = MFT_STRING;
    g_568298.dwTypeData = med_444c60("Menu Text", "EDIT_ITEM_ATTRIBUTES");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xaa, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "EDIT_CUT");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xa0, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "EDIT_COPY");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0x6b, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "EDIT_PASTE");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xa1, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_MOVE");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xb8, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "GROUP_ROTATE");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0x9c48, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_SNAPTOGRIDLINE");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0x9c41, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_HIDESELECTED");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xbb, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_HIDEUNSELECTED");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xbc, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_UNHIDEALL");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xba, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_SELECTTYPE");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xe2, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_SELECTTHISGROUP");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xec, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_SELECTTHISBLINKGROUP");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xed, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_SELECTTHISWAYLIST");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xee, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_DESELECTTHISGROUP");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xef, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "EDIT_DELETE");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xa2, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "EDIT_DELETE");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xa2, FALSE, &g_568298);
}
