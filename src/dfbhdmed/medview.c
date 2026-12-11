/* medview.c -- the main window of the editor: the state of the editor,
 * the buttons of the map view and the window procedure.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x425ae0..0x42a290).
 */

#include <windows.h>
#include "../dfbhd/nlib.h"

char *med_444c60(char *label, char *name);                   /* 0x444c60: a text of the text resource */
void med_42ab70(void);                                       /* 0x42ab70 (e07) */
int med_444620(void *list);                                  /* 0x444620: a string list (e10) */
int med_444630(void *list);                                  /* 0x444630 (e10) */
int med_444650(void *list);                                  /* 0x444650 (e10) */
int med_444840(void *list);                                  /* 0x444840 (e10) */

/* A string list of the undo of a page (0x14 bytes). */
typedef struct MEDUNDO {
    int unknown[5];
} MEDUNDO;

extern char g_8498380[];                                     /* 0x8498380: the state of the editor */
extern HINSTANCE g_8498398;                                  /* 0x8498398 */
extern HMENU g_84983f0;                                      /* 0x84983f0 */
extern int g_84983fc;                                        /* 0x84983fc: the width of a character */
extern int g_8498400;                                        /* 0x8498400: the height of a line */
extern int g_8498300;                                        /* 0x8498300 */
extern int g_849831c;                                        /* 0x849831c: the map view (0..3) */
extern int g_8498334;                                        /* 0x8498334 */
extern int g_8498338;                                        /* 0x8498338: the grid size */
extern int g_849833c;                                        /* 0x849833c: the page of the map */
extern MEDUNDO g_8c04ed0[];                                  /* 0x8c04ed0: the undo of each page */
extern HWND g_8498404;                       /* 0x8498404 */
extern HWND g_8498408;                       /* 0x8498408 */
extern HWND g_849840c;                       /* 0x849840c */
extern HWND g_8498410;                       /* 0x8498410 */
extern HWND g_8498414;                       /* 0x8498414 */
extern HWND g_8498418;                       /* 0x8498418 */
extern HWND g_849841c;                       /* 0x849841c */
extern HWND g_8498420;                       /* 0x8498420 */
extern HWND g_8498424;                       /* 0x8498424 */
extern HWND g_8498428;                       /* 0x8498428 */
extern HWND g_849842c;                       /* 0x849842c */
extern HWND g_8498430;                       /* 0x8498430 */
extern HWND g_8498434;                       /* 0x8498434 */
extern HWND g_8498438;                       /* 0x8498438 */
extern HWND g_849843c;                       /* 0x849843c */
extern HWND g_8498440;                       /* 0x8498440 */
extern HWND g_8498444;                       /* 0x8498444 */
extern HWND g_8498448;                       /* 0x8498448 */
extern HWND g_849844c;                       /* 0x849844c */
extern HWND g_8498450;                       /* 0x8498450 */
extern HWND g_8498454;                       /* 0x8498454 */
extern HWND g_8498458;                       /* 0x8498458 */
extern HWND g_849845c;                       /* 0x849845c */
extern HWND g_8498460;                       /* 0x8498460 */
extern HWND g_8498464;                       /* 0x8498464 */
extern HWND g_8498468;                       /* 0x8498468 */
extern HWND g_849846c;                       /* 0x849846c */
extern HWND g_8498474;                       /* 0x8498474 */
extern HWND g_8498478;                       /* 0x8498478 */
extern HWND g_8498480;                       /* 0x8498480 */
extern HWND g_8498484;                       /* 0x8498484 */

/* 0x425ae0: the state of the editor. */
char *GetMed(void)
{
    return g_8498380;
}

/* 0x425af0 */
int Med_425af0(void)
{
    return 0;
}

/* 0x425b00: makes the buttons of the map view (WM_CREATE).
 * near: the registers of the first calls (retail keeps hwnd in edi and
 * the hInstance in ebp for the first call); the calls and values are
 * the same. */
void CreateMapButtons(HWND hwnd)
{
    TEXTMETRICA tm;
    HDC hdc;
    int cx;
    int cy;
    int y;
    int undo;
    int redo;

    hdc = GetDC(hwnd);
    SelectObject(hdc, GetStockObject(SYSTEM_FIXED_FONT));
    GetTextMetricsA(hdc, &tm);
    cx = tm.tmAveCharWidth;
    cy = tm.tmHeight + tm.tmExternalLeading;
    g_84983fc = cx;
    g_8498400 = cy;
    ReleaseDC(hwnd, hdc);
    g_8498410 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "VIEW_3D"), 0x50021000,
        cx * 89, cy / 2, cx * 13, cy * 7 / 4, hwnd, (HMENU)0x800a, g_8498398, 0);
    g_8498404 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "COLOR_MAP_BUTTON"), 0x50021009,
        cx, cy / 2, cx * 4, cy * 7 / 4, hwnd, (HMENU)0x3e9, g_8498398, 0);
    g_8498408 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "DEPTH_MAP_BUTTON"), 0x50001009,
        cx * 5, cy / 2, cx * 4, cy * 7 / 4, hwnd, (HMENU)0x3ea, g_8498398, 0);
    g_849840c = CreateWindowExA(0, "button", med_444c60("Med Window Text", "FIRST_ORDER_MAP_BUTTON"), 0x50001009,
        cx * 9, cy / 2, cx * 4, cy * 7 / 4, hwnd, (HMENU)0x3eb, g_8498398, 0);
    g_849831c = 0;
    CheckRadioButton(hwnd, 0x3e9, 0x3ec, 0x3e9);
    g_8498480 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "PAGE_1_BUTTON"), 0x50021009,
        cx * 18, cy / 2, cx * 4, cy * 7 / 4, hwnd, (HMENU)0x40a, g_8498398, 0);
    g_8498484 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "PAGE_2_BUTTON"), 0x50001009,
        cx * 22, cy / 2, cx * 4, cy * 7 / 4, hwnd, (HMENU)0x40b, g_8498398, 0);
    g_849833c = 0;
    CheckRadioButton(hwnd, 0x40a, 0x40b, 0x40a);
    g_8498414 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "LAYER_BUTTON"), 0x50020000,
        cx * 61, cy / 2, cx * 13, cy * 7 / 4, hwnd, (HMENU)0x413, g_8498398, 0);
    g_8498418 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "UNSELECT_ALL_BUTTON"), 0x50020000,
        cx * 75, cy / 2, cx * 13, cy * 7 / 4, hwnd, (HMENU)0x3f2, g_8498398, 0);
    y = cy / 2 + cy * 2;
    g_849841c = CreateWindowExA(0, "button", med_444c60("Med Window Text", "GRID"), 0x50020007,
        cx, y, cx * 25, cy * 4, hwnd, (HMENU)0x3f3, g_8498398, 0);
    g_8498420 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "VIEW"), 0x50000003,
        cx * 2, y + cy / 4 + cy, cx * 14, cy, hwnd, (HMENU)0x410, g_8498398, 0);
    g_8498430 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "SNAP_TO_GRID"), 0x50000003,
        cx * 2, y + cy / 2 + cy * 2, cx * 14, cy, hwnd, (HMENU)0x3f7, g_8498398, 0);
    g_8498428 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "GRID-"), 0x50000000,
        cx * 17, y + cy / 4 + cy, cx * 3, cy, hwnd, (HMENU)0x3f5, g_8498398, 0);
    g_849842c = CreateWindowExA(0, "button", med_444c60("Med Window Text", "GRID+"), 0x50000000,
        cx * 21, y + cy / 4 + cy, cx * 3, cy, hwnd, (HMENU)0x3f6, g_8498398, 0);
    g_8498424 = CreateWindowExA(0, "Static", med_444c60("Med Window Text", "DEFAULT_GRID_SIZE"), 0x50000000,
        cx * 17, y + cy / 2 + cy * 2, cx * 8, cy, hwnd, (HMENU)0x3f4, g_8498398, 0);
    g_8498338 = 0x20000;
    med_42ab70();
    g_8498334 = 0;
    CheckDlgButton(hwnd, 0x410, 1);
    y = cy / 2 + cy * 6;
    g_8498434 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "SHOW"), 0x50020007,
        cx, y, cx * 25, cy / 2 + cy * 17, hwnd, (HMENU)0x3f8, g_8498398, 0);
    g_849846c = CreateWindowExA(0, "button", med_444c60("Med Window Text", "TILE_SHOW"), 0x50000003,
        cx * 2, y + (cy - 1), cx * 19, cy - 1, hwnd, (HMENU)0x419, g_8498398, 0);
    g_8498438 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "FOLIAGE"), 0x50000003,
        cx * 2, y + (cy - 1) * 2, cx * 19, cy - 1, hwnd, (HMENU)0x418, g_8498398, 0);
    g_849843c = CreateWindowExA(0, "button", med_444c60("Med Window Text", "VEHICLES"), 0x50000003,
        cx * 2, y + (cy - 1) * 3, cx * 19, cy - 1, hwnd, (HMENU)0x3f9, g_8498398, 0);
    g_8498440 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "PEOPLE"), 0x50000003,
        cx * 2, y + (cy - 1) * 4, cx * 19, cy - 1, hwnd, (HMENU)0x3fa, g_8498398, 0);
    g_8498444 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "BUILDINGS"), 0x50000003,
        cx * 2, y + (cy - 1) * 5, cx * 19, cy - 1, hwnd, (HMENU)0x3fb, g_8498398, 0);
    g_8498448 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "OBJECTS"), 0x50000003,
        cx * 2, y + (cy - 1) * 6, cx * 19, cy - 1, hwnd, (HMENU)0x3fc, g_8498398, 0);
    g_849844c = CreateWindowExA(0, "button", med_444c60("Med Window Text", "DECORATIONS"), 0x50000003,
        cx * 2, y + (cy - 1) * 7, cx * 19, cy - 1, hwnd, (HMENU)0x3fd, g_8498398, 0);
    g_8498450 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "MARKERS"), 0x50000003,
        cx * 2, y + (cy - 1) * 8, cx * 19, cy - 1, hwnd, (HMENU)0x3fe, g_8498398, 0);
    g_8498468 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "WP_DIST"), 0x50000003,
        cx * 2, y + (cy - 1) * 9, cx * 19, cy - 1, hwnd, (HMENU)0x41a, g_8498398, 0);
    g_8498454 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "FOV_CONES"), 0x50000003,
        cx * 2, y + (cy - 1) * 10, cx * 19, cy - 1, hwnd, (HMENU)0x411, g_8498398, 0);
    g_8498458 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "AREA_TRIGGERS"), 0x50000003,
        cx * 2, y + (cy - 1) * 11, cx * 19, cy - 1, hwnd, (HMENU)0x412, g_8498398, 0);
    g_849845c = CreateWindowExA(0, "button", med_444c60("Med Window Text", "WATER"), 0x50000003,
        cx * 2, y + (cy - 1) * 12, cx * 19, cy - 1, hwnd, (HMENU)0x414, g_8498398, 0);
    g_8498460 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "TEAM_BLUE"), 0x50000003,
        cx * 2, y + (cy - 1) * 13, cx * 19, cy - 1, hwnd, (HMENU)0x3ff, g_8498398, 0);
    g_8498464 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "TEAM_RED"), 0x50000003,
        cx * 2, y + (cy - 1) * 14, cx * 19, cy - 1, hwnd, (HMENU)0x400, g_8498398, 0);
    g_8498468 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "TEAM_GREEN"), 0x50000003,
        cx * 2, y + (cy - 1) * 15, cx * 19, cy - 1, hwnd, (HMENU)0x401, g_8498398, 0);
    g_8498474 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "COLLISION_MODELS"), 0x50000003,
        cx * 2, y + (cy - 1) * 16, cx * 19, cy - 1, hwnd, (HMENU)0x402, g_8498398, 0);
    g_8498478 = CreateWindowExA(0, "button", med_444c60("Med Window Text", "ABSOLUTE_MODE"), 0x50000003,
        cx * 2, y + (cy - 1) * 17, cx * 19, cy - 1, hwnd, (HMENU)0x404, g_8498398, 0);
    g_8498300 = 0x3f3e7e;
    CheckDlgButton(hwnd, 0x419, 1);
    CheckDlgButton(hwnd, 0x418, 1);
    CheckDlgButton(hwnd, 0x3f9, 1);
    CheckDlgButton(hwnd, 0x3fa, 1);
    CheckDlgButton(hwnd, 0x3fb, 1);
    CheckDlgButton(hwnd, 0x3fc, 1);
    CheckDlgButton(hwnd, 0x3fd, 1);
    CheckDlgButton(hwnd, 0x3fe, 1);
    CheckDlgButton(hwnd, 0x411, 1);
    CheckDlgButton(hwnd, 0x41a, 1);
    CheckDlgButton(hwnd, 0x412, 1);
    CheckDlgButton(hwnd, 0x414, 1);
    CheckDlgButton(hwnd, 0x3ff, 1);
    CheckDlgButton(hwnd, 0x400, 1);
    CheckDlgButton(hwnd, 0x401, 1);
    CheckDlgButton(hwnd, 0x404, 0);
    CheckDlgButton(hwnd, 0x403, 0);
    undo = 0;
    redo = 0;
    if (!med_444620(&g_8c04ed0[g_849833c]))
        redo = undo = 1;
    if (med_444840(&g_8c04ed0[g_849833c]) == med_444650(&g_8c04ed0[g_849833c]))
        undo = 1;
    if (med_444840(&g_8c04ed0[g_849833c]) == med_444630(&g_8c04ed0[g_849833c]))
        redo = 1;
    EnableMenuItem(g_84983f0, 0x9c4e, redo);
    EnableMenuItem(g_84983f0, 0x9c4f, undo);
}
