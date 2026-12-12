/* medview.c -- the main window of the editor: the state of the editor,
 * the buttons of the map view and the window procedure.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x425ae0..0x42a290).
 */

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <process.h>
#include "../dfbhd/nlib.h"

/* An item of a page (an object of the mission). The size is 0x17c. */
typedef struct MEDITEM {
    int f0;                     /* +0x00 */
    int f4;                     /* +0x04 */
    int type;                   /* +0x08 (0x65: a tile) */
    char unknownc[0x44 - 0xc];
    int f44;                    /* +0x44 the group */
    int f48;                    /* +0x48 */
    char unknown4c[0x108 - 0x4c];
    int tile;                   /* +0x108 the tile */
    char unknown10c[0x17c - 0x10c];
} MEDITEM;

/* A page (a mission). The editor has two. The size is 0x1951ec8. */
typedef struct MEDPAGE {
    char unknown0[0xa0];
    char filename[0xc00514 - 0xa0];      /* +0xa0 */
    char map1[0x100000];                 /* +0xc00514 */
    char map2[0x1500814 - 0xd00514];     /* +0xd00514 */
    HWND hwnd;                           /* +0x1500814 */
    char unknown1500818[0x15c0854 - 0x1500818];
    int mapchanged;                      /* +0x15c0854 the character map was changed */
    char unknown15c0858[0x15c137c - 0x15c0858];
    int nitems;                          /* +0x15c137c */
    MEDITEM items[8096];                 /* +0x15c1380 */
    int nsel;                            /* +0x18b0500 the number of selected items */
    int sel[(0x1951ec8 - 0x18b0504) / 4]; /* +0x18b0504 the selected items */
} MEDPAGE;

/* A tile set (maptile.c). */
typedef struct MEDTILESET {
    int f0;                     /* +0x00 */
    int count;                  /* +0x04 */
} MEDTILESET;

/* A tile (maptile.c). */
typedef struct MEDTILE {
    int x, y;                   /* +0x00 */
    unsigned char image;        /* +0x08 */
    unsigned char flags;        /* +0x09 */
    unsigned short layer;       /* +0x0a */
} MEDTILE;

/* The image of a button. The size is 0x2c. */
typedef struct MEDIMAGE {
    char unknown0[0x2c];
} MEDIMAGE;

/* The state of a key (0x8beb8cc). The size is 0xc. */
typedef struct MEDKEY {
    int count;                  /* +0x00 */
    int down;                   /* +0x04 */
    unsigned char flags;        /* +0x08 8: CONTROL, 4: SHIFT */
    char pad9[3];
} MEDKEY;

/* The list of the last files (0x8c05460). */
typedef struct MEDRECENT {
    char unknown0[0x58];
    char names[10][0x100];      /* +0x58 */
} MEDRECENT;

/* A string list of the undo of a page (0x14 bytes). */
typedef struct MEDUNDO {
    int unknown[5];
} MEDUNDO;

/* The state of the editor (0x8498380). The globals of other files of
   the range 0x8498380..0x8c0546c are fields of it. */
typedef struct MED {
    char unknown0[0x18 - 0x0];
    HINSTANCE hinst;                         /* +0x18 0x8498398 */
    char unknown1c[0x20 - 0x1c];
    HWND hwnd;                               /* +0x20 0x84983a0 */
    char unknown24[0x54 - 0x24];
    int active;                              /* +0x54 0x84983d4 */
    HWND hmap;                               /* +0x58 0x84983d8 */
    char unknown5c[0x60 - 0x5c];
    HWND view3d;                             /* +0x60 0x84983e0 */
    HWND hpos;                               /* +0x64 0x84983e4 */
    char unknown68[0x70 - 0x68];
    HMENU menu;                              /* +0x70 0x84983f0 */
    char unknown74[0x7c - 0x74];
    int unit;                                /* +0x7c 0x84983fc */
    int unith;                               /* +0x80 0x8498400 */
    HWND buttons[33];                        /* +0x84 0x8498404 */
    char unknown108[0x75354c - 0x108];
    MEDKEY keys[256];                        /* +0x75354c 0x8beb8cc */
    char unknown75414c[0x7581a0 - 0x75414c];
    HWND list;                               /* +0x7581a0 0x8bf0520 */
    int view3dstate;                         /* +0x7581a4 0x8bf0524 */
    char unknown7581a8[0x7585ac - 0x7581a8];
    int view3don;                            /* +0x7585ac 0x8bf092c */
    char unknown7585b0[0x7585b4 - 0x7585b0];
    HWND hview3d;                            /* +0x7585b4 0x8bf0934 */
    char unknown7585b8[0x758670 - 0x7585b8];
    int changed[2];                          /* +0x758670 0x8bf09f0 */
    char unknown758678[0x75867c - 0x758678];
    int f75867c;                             /* +0x75867c 0x8bf09fc */
    char unknown758680[0x758684 - 0x758680];
    int f758684;                             /* +0x758684 0x8bf0a04 */
    char unknown758688[0x76cb50 - 0x758688];
    MEDUNDO undo[2];                         /* +0x76cb50 0x8c04ed0 */
    MEDTILESET *tiles[2];                    /* +0x76cb78 0x8c04ef8 */
    HWND bccw;                               /* +0x76cb80 0x8c04f00 */
    HWND bcw;                                /* +0x76cb84 0x8c04f04 */
    HWND bfh;                                /* +0x76cb88 0x8c04f08 */
    HWND bfv;                                /* +0x76cb8c 0x8c04f0c */
    HWND brst;                               /* +0x76cb90 0x8c04f10 */
    HWND bfloater;                           /* +0x76cb94 0x8c04f14 */
    char unknown76cb98[0x76cba4 - 0x76cb98];
    HWND listbox[2];                         /* +0x76cba4 0x8c04f24 */
    char tileinfo[2][64];                    /* +0x76cbac 0x8c04f2c */
    char unknown76cc2c[0x76ccac - 0x76cc2c];
    MEDIMAGE images[7][2];                   /* +0x76ccac 0x8c0502c */
    char unknown76cf14[0x76d0d0 - 0x76cf14];
    int toolbar;                             /* +0x76d0d0 0x8c05450 */
    char tb[0xc];                            /* +0x76d0d4 0x8c05454 */
    MEDRECENT *recent;                       /* +0x76d0e0 0x8c05460 */
    void *f76d0e4[2];                        /* +0x76d0e4 0x8c05464 */
} MED;

/* The functions of other files. */
char *textbin_Find(char *label, char *name);                   /* 0x444c60: a text of the text resource */
void med_ShowGridSize(void);                                       /* 0x42ab70 (e07) */
int list_Count(void *list);                                  /* 0x444620: a string list (e10) */
int list_First(void *list);                                  /* 0x444630 (e10) */
int list_Last(void *list);                                  /* 0x444650 (e10) */
int list_GetCur(void *list);                                  /* 0x444840 (e10) */
void DrawMap(MEDPAGE *pg);                                /* 0x417100 */
int IsItemVisible(MEDPAGE *pg, int i);                          /* 0x419820 the item is visible */
void OpenMission(HWND hwnd, MEDPAGE *pg);                     /* 0x41bee0 OpenMission */
int SaveMissionAs(HWND hwnd, MEDPAGE *pg);                      /* 0x41c0d0 SaveMissionAs */
int ExportMission(HWND hwnd, MEDPAGE *pg);                      /* 0x41c340 ExportMission */
int med_41fe10(void);                                        /* 0x41fe10 */
void med_41fe20(void);                                       /* 0x41fe20 */
int ShowToolbar(void *tb);                                    /* 0x421f50 ShowToolbar */
int HideToolbar(void *tb);                                    /* 0x421fa0 HideToolbar */
void ClearTileRotation(MEDTILE *t);                                 /* 0x424fd0 */
void FlipTileX(MEDTILE *t);                                 /* 0x424fe0 */
void FlipTileY(MEDTILE *t);                                 /* 0x424ff0 */
void TurnTileLeft(MEDTILE *t);                                 /* 0x425000 */
void TurnTileRight(MEDTILE *t);                                 /* 0x425070 */
void ClearMapTiles(MEDTILESET *set);                            /* 0x425470 */
MEDTILE *GetMapTile(MEDTILESET *set, int tile);              /* 0x425730 */
void DrawTileImage(HDC hdc, MEDTILESET *set, int tile, int x, int y); /* 0x4257a0 */
void med_CheckMenus(void);                                       /* 0x42a9c0 the check marks of the menus */
void med_42abf0(int a);                                      /* 0x42abf0 */
void med_42ad10(void);                                       /* 0x42ad10 */
void med_Cut(void);                                       /* 0x42ae20 */
void med_Copy(void);                                       /* 0x42af50 */
void med_Paste(void);                                       /* 0x42b040 */
void med_LoadModels(void);                                       /* 0x42b0c0 */
void med_SelectThisGroup(void *med);                                  /* 0x42d320 */
void med_SnapToGrid(void *med);                                  /* 0x42d400 */
void med_SaveUndoRotate(void *med, int a, int b);                    /* 0x42d6f0 */
void med_SaveUndoMove(void *med, int dx, int dy, int dz, int a, int b); /* 0x42dd40 */
void med_Redo(void *med);                                  /* 0x42e200 */
void med_Undo(void *med);                                  /* 0x42e640 */
void med_StartMove(void *med);                                  /* 0x42eaf0 */
void med_SaveUndoDelete(void *med);                                  /* 0x42ec00 */
void med_AddTile(void *med, int i);                           /* 0x42fbc0 */
void med_LoadTil(void *med);                                  /* 0x430450 */
void med_430700(void *med);                                  /* 0x430700 */
void med_4308b0(void *med);                                  /* 0x4308b0 */
void med_4309d0(MEDIMAGE *img, HDC hdc, int x, int y, int w, int h); /* 0x4309d0 */
void med_430a80(void *med);                                  /* 0x430a80 */
void med_436680(MEDPAGE *pg);                                /* 0x436680 */
int med_436aa0(MEDPAGE *pg, char *name, int a);              /* 0x436aa0 */
void MedLoadMissionText(MEDPAGE *pg, char *name);                    /* 0x43b210 */
int MedSaveMissionText(MEDPAGE *pg, char *name);                     /* 0x43bb10 */
void MedClearSelection(MEDPAGE *pg);                                /* 0x43d240 */
void MedSelectItem(MEDPAGE *pg, int i);                         /* 0x43d280 */
void MedDeselectItem(MEDPAGE *pg, int i);                         /* 0x43d2e0 */
void MedToggleSelect(MEDPAGE *pg, int i);                         /* 0x43d350 */
void MedDeleteSelected(MEDPAGE *pg);                                /* 0x43d3d0 */
void MedShowAll(MEDPAGE *pg);                                /* 0x43d560 */
void MedHideSelected(MEDPAGE *pg);                                /* 0x43d5b0 */
void MedHideUnselected(MEDPAGE *pg);                                /* 0x43d610 */
void MedBuildWaypointLists(MEDPAGE *pg);                                /* 0x43d690 */
void MedCountGroups(MEDPAGE *pg);                                /* 0x43d810 */
void MedBuildAreas(MEDPAGE *pg);                                /* 0x43d870 */
void GroundSelected(MEDPAGE *pg);                                /* 0x43e3d0 */
void ReportBlinkGroups(MEDPAGE *pg);                                /* 0x43ec80 */
void RenumberItems(MEDPAGE *pg);                                /* 0x43f170 */
void OpenDialog65(MEDPAGE *pg);                                /* 0x4400a0 */
void SavePcx(char *a, char *b, void *c, int w, int h);    /* 0x443c50 */
void prefs_Destroy(void *list);                                 /* 0x444350 */
void prefs_AddRecent(MEDRECENT *recent, char *name);              /* 0x444570 */
void *textbin_LoadNames(char *name);                                /* 0x444d10 */
void SetExtension(char *name, char *ext);                      /* 0x444f70 sets the extension */
void InvalidateView(void *a);                                    /* 0x448c70 */
void View3DOpen(void *a);                                    /* 0x44f940 */
void View3DKill(void *a);                                    /* 0x44fa80 */
LRESULT CALLBACK View3DProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp); /* 0x451340 */

/* The dialog procedures of other files. */
BOOL CALLBACK GetCenterProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK MissionInfoDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK EditWaypointsDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK AreaTriggersDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK GroupsDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK EventsDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK IntegrityDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK WavListsDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK VisibleLayersDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK LayerNamesDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK WaypointNamesDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK AboutDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK BriefingDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK GroupRotateDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK SelectBlinkGroupDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK FindItemsDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK LoadoutDlgProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK WindDlgProc(HWND, UINT, WPARAM, LPARAM);

extern MED g_8498380;                                        /* 0x8498380: the state of the editor */
extern HWND g_84983a0;                                       /* 0x84983a0 the main window (= g_8498380.hwnd) */
/* The fields of the state of the editor, by the names of the other files. */
#define g_8498398 (g_8498380.hinst)
#define g_84983d4 (g_8498380.active)
#define g_84983d8 (g_8498380.hmap)
#define g_84983e0 (g_8498380.view3d)
#define g_84983e4 (g_8498380.hpos)
#define g_84983f0 (g_8498380.menu)
#define g_84983fc (g_8498380.unit)
#define g_8498400 (g_8498380.unith)
#define g_8beb8cc (g_8498380.keys)
#define g_8bf0520 (g_8498380.list)
#define g_8bf0524 (g_8498380.view3dstate)
#define g_8bf092c (g_8498380.view3don)
#define g_8bf0934 (g_8498380.hview3d)
#define g_8bf09f0 (g_8498380.changed)
#define g_8bf09fc (g_8498380.f75867c)
#define g_8bf0a04 (g_8498380.f758684)
#define g_8c04ed0 (g_8498380.undo)
#define g_8c04ef8 (g_8498380.tiles)
#define g_8c04f00 (g_8498380.bccw)
#define g_8c04f04 (g_8498380.bcw)
#define g_8c04f08 (g_8498380.bfh)
#define g_8c04f0c (g_8498380.bfv)
#define g_8c04f10 (g_8498380.brst)
#define g_8c04f14 (g_8498380.bfloater)
#define g_8c04f24 (g_8498380.listbox)
#define g_8c04f2c (g_8498380.tileinfo)
#define g_8c0502c (g_8498380.images)
#define g_8c05450 (g_8498380.toolbar)
#define g_8c05460 (g_8498380.recent)
#define g_8c05464 (g_8498380.f76d0e4)
#define g_8498404 (g_8498380.buttons[0])
#define g_8498408 (g_8498380.buttons[1])
#define g_849840c (g_8498380.buttons[2])
#define g_8498410 (g_8498380.buttons[3])
#define g_8498414 (g_8498380.buttons[4])
#define g_8498418 (g_8498380.buttons[5])
#define g_849841c (g_8498380.buttons[6])
#define g_8498420 (g_8498380.buttons[7])
#define g_8498424 (g_8498380.buttons[8])
#define g_8498428 (g_8498380.buttons[9])
#define g_849842c (g_8498380.buttons[10])
#define g_8498430 (g_8498380.buttons[11])
#define g_8498434 (g_8498380.buttons[12])
#define g_8498438 (g_8498380.buttons[13])
#define g_849843c (g_8498380.buttons[14])
#define g_8498440 (g_8498380.buttons[15])
#define g_8498444 (g_8498380.buttons[16])
#define g_8498448 (g_8498380.buttons[17])
#define g_849844c (g_8498380.buttons[18])
#define g_8498450 (g_8498380.buttons[19])
#define g_8498454 (g_8498380.buttons[20])
#define g_8498458 (g_8498380.buttons[21])
#define g_849845c (g_8498380.buttons[22])
#define g_8498460 (g_8498380.buttons[23])
#define g_8498464 (g_8498380.buttons[24])
#define g_8498468 (g_8498380.buttons[25])
#define g_849846c (g_8498380.buttons[26])
#define g_8498470 (g_8498380.buttons[27])
#define g_8498474 (g_8498380.buttons[28])
#define g_8498478 (g_8498380.buttons[29])
#define g_849847c (g_8498380.buttons[30])
#define g_8498480 (g_8498380.buttons[31])
#define g_8498484 (g_8498380.buttons[32])

extern LRESULT (*g_8498224)(HWND, UINT, WPARAM, LPARAM);     /* 0x8498224 */
extern unsigned int g_8498300;                               /* 0x8498300 the flags of the view */
extern float g_849830c;                                      /* 0x849830c the zoom */
extern int g_8498310;                                        /* 0x8498310 */
extern int g_8498314;                                        /* 0x8498314 */
extern int g_8498318;                                        /* 0x8498318 */
extern int g_849831c;                                        /* 0x849831c: the map view (0..3) */
extern int g_8498320;                                        /* 0x8498320 */
extern int g_8498324;                                        /* 0x8498324 */
extern int g_8498328;                                        /* 0x8498328 */
extern int g_849832c;                                        /* 0x849832c */
extern int g_8498330;                                        /* 0x8498330 */
extern int g_8498334;                                        /* 0x8498334 */
extern int g_8498338;                                        /* 0x8498338: the grid size */
extern int g_849833c;                                        /* 0x849833c: the page of the map */
extern int g_8498344;                                        /* 0x8498344 */
extern MEDPAGE g_38a25a0[2];                                 /* 0x38a25a0: the two pages */
extern char g_38a2640[2][sizeof(MEDPAGE)];                   /* 0x38a2640: the names of the files of the pages */
extern char g_4bd950[];                                      /* 0x4bd950: an empty string */
extern char g_568094[];                                      /* 0x568094: the title of the main window */
extern int g_5682f8;                                         /* 0x5682f8 */
extern char g_MedTerrain[];                                  /* 0x5fd880 (mission.c): its pcx is at +0x224 */
extern int g_8c09884;                                        /* 0x8c09884 */
extern int g_8c09888;                                        /* 0x8c09888 */

/* 0x425ae0: the state of the editor. */
MED *GetMed(void)
{
    return &g_8498380;
}

/* 0x425af0 */
int Med_425af0(void)
{
    return 0;
}

/* 0x425b00: makes the buttons of the map view (WM_CREATE).
 * near: the registers of the first calls (retail keeps hwnd in edi and
 * the hInstance in ebp for the first call, and keeps cy / 2, cy * 7 / 4
 * and cx * 13 in stack temps); the calls and values are the same. Tried:
 * the globals as fields of MED, the order of the locals. */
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
    g_8498410 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "VIEW_3D"), 0x50021000,
        cx * 89, cy / 2, cx * 13, cy * 7 / 4, hwnd, (HMENU)0x800a, g_8498398, 0);
    g_8498404 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "COLOR_MAP_BUTTON"), 0x50021009,
        cx, cy / 2, cx * 4, cy * 7 / 4, hwnd, (HMENU)0x3e9, g_8498398, 0);
    g_8498408 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "DEPTH_MAP_BUTTON"), 0x50001009,
        cx * 5, cy / 2, cx * 4, cy * 7 / 4, hwnd, (HMENU)0x3ea, g_8498398, 0);
    g_849840c = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "FIRST_ORDER_MAP_BUTTON"), 0x50001009,
        cx * 9, cy / 2, cx * 4, cy * 7 / 4, hwnd, (HMENU)0x3eb, g_8498398, 0);
    g_849831c = 0;
    CheckRadioButton(hwnd, 0x3e9, 0x3ec, 0x3e9);
    g_8498480 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "PAGE_1_BUTTON"), 0x50021009,
        cx * 18, cy / 2, cx * 4, cy * 7 / 4, hwnd, (HMENU)0x40a, g_8498398, 0);
    g_8498484 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "PAGE_2_BUTTON"), 0x50001009,
        cx * 22, cy / 2, cx * 4, cy * 7 / 4, hwnd, (HMENU)0x40b, g_8498398, 0);
    g_849833c = 0;
    CheckRadioButton(hwnd, 0x40a, 0x40b, 0x40a);
    g_8498414 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "LAYER_BUTTON"), 0x50020000,
        cx * 61, cy / 2, cx * 13, cy * 7 / 4, hwnd, (HMENU)0x413, g_8498398, 0);
    g_8498418 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "UNSELECT_ALL_BUTTON"), 0x50020000,
        cx * 75, cy / 2, cx * 13, cy * 7 / 4, hwnd, (HMENU)0x3f2, g_8498398, 0);
    y = cy / 2 + cy * 2;
    g_849841c = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "GRID"), 0x50020007,
        cx, y, cx * 25, cy * 4, hwnd, (HMENU)0x3f3, g_8498398, 0);
    g_8498420 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "VIEW"), 0x50000003,
        cx * 2, y + cy / 4 + cy, cx * 14, cy, hwnd, (HMENU)0x410, g_8498398, 0);
    g_8498430 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "SNAP_TO_GRID"), 0x50000003,
        cx * 2, y + cy / 2 + cy * 2, cx * 14, cy, hwnd, (HMENU)0x3f7, g_8498398, 0);
    g_8498428 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "GRID-"), 0x50000000,
        cx * 17, y + cy / 4 + cy, cx * 3, cy, hwnd, (HMENU)0x3f5, g_8498398, 0);
    g_849842c = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "GRID+"), 0x50000000,
        cx * 21, y + cy / 4 + cy, cx * 3, cy, hwnd, (HMENU)0x3f6, g_8498398, 0);
    g_8498424 = CreateWindowExA(0, "Static", textbin_Find("Med Window Text", "DEFAULT_GRID_SIZE"), 0x50000000,
        cx * 17, y + cy / 2 + cy * 2, cx * 8, cy, hwnd, (HMENU)0x3f4, g_8498398, 0);
    g_8498338 = 0x20000;
    med_ShowGridSize();
    g_8498334 = 0;
    CheckDlgButton(hwnd, 0x410, 1);
    y = cy / 2 + cy * 6;
    g_8498434 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "SHOW"), 0x50020007,
        cx, y, cx * 25, cy / 2 + cy * 17, hwnd, (HMENU)0x3f8, g_8498398, 0);
    g_849846c = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "TILE_SHOW"), 0x50000003,
        cx * 2, y + (cy - 1), cx * 19, cy - 1, hwnd, (HMENU)0x419, g_8498398, 0);
    g_8498438 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "FOLIAGE"), 0x50000003,
        cx * 2, y + (cy - 1) * 2, cx * 19, cy - 1, hwnd, (HMENU)0x418, g_8498398, 0);
    g_849843c = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "VEHICLES"), 0x50000003,
        cx * 2, y + (cy - 1) * 3, cx * 19, cy - 1, hwnd, (HMENU)0x3f9, g_8498398, 0);
    g_8498440 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "PEOPLE"), 0x50000003,
        cx * 2, y + (cy - 1) * 4, cx * 19, cy - 1, hwnd, (HMENU)0x3fa, g_8498398, 0);
    g_8498444 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "BUILDINGS"), 0x50000003,
        cx * 2, y + (cy - 1) * 5, cx * 19, cy - 1, hwnd, (HMENU)0x3fb, g_8498398, 0);
    g_8498448 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "OBJECTS"), 0x50000003,
        cx * 2, y + (cy - 1) * 6, cx * 19, cy - 1, hwnd, (HMENU)0x3fc, g_8498398, 0);
    g_849844c = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "DECORATIONS"), 0x50000003,
        cx * 2, y + (cy - 1) * 7, cx * 19, cy - 1, hwnd, (HMENU)0x3fd, g_8498398, 0);
    g_8498450 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "MARKERS"), 0x50000003,
        cx * 2, y + (cy - 1) * 8, cx * 19, cy - 1, hwnd, (HMENU)0x3fe, g_8498398, 0);
    g_8498468 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "WP_DIST"), 0x50000003,
        cx * 2, y + (cy - 1) * 9, cx * 19, cy - 1, hwnd, (HMENU)0x41a, g_8498398, 0);
    g_8498454 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "FOV_CONES"), 0x50000003,
        cx * 2, y + (cy - 1) * 10, cx * 19, cy - 1, hwnd, (HMENU)0x411, g_8498398, 0);
    g_8498458 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "AREA_TRIGGERS"), 0x50000003,
        cx * 2, y + (cy - 1) * 11, cx * 19, cy - 1, hwnd, (HMENU)0x412, g_8498398, 0);
    g_849845c = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "WATER"), 0x50000003,
        cx * 2, y + (cy - 1) * 12, cx * 19, cy - 1, hwnd, (HMENU)0x414, g_8498398, 0);
    g_8498460 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "TEAM_BLUE"), 0x50000003,
        cx * 2, y + (cy - 1) * 13, cx * 19, cy - 1, hwnd, (HMENU)0x3ff, g_8498398, 0);
    g_8498464 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "TEAM_RED"), 0x50000003,
        cx * 2, y + (cy - 1) * 14, cx * 19, cy - 1, hwnd, (HMENU)0x400, g_8498398, 0);
    g_8498468 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "TEAM_GREEN"), 0x50000003,
        cx * 2, y + (cy - 1) * 15, cx * 19, cy - 1, hwnd, (HMENU)0x401, g_8498398, 0);
    g_8498474 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "COLLISION_MODELS"), 0x50000003,
        cx * 2, y + (cy - 1) * 16, cx * 19, cy - 1, hwnd, (HMENU)0x402, g_8498398, 0);
    g_8498478 = CreateWindowExA(0, "button", textbin_Find("Med Window Text", "ABSOLUTE_MODE"), 0x50000003,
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
    if (!list_Count(&g_8c04ed0[g_849833c]))
        redo = undo = 1;
    if (list_GetCur(&g_8c04ed0[g_849833c]) == list_Last(&g_8c04ed0[g_849833c]))
        undo = 1;
    if (list_GetCur(&g_8c04ed0[g_849833c]) == list_First(&g_8c04ed0[g_849833c]))
        redo = 1;
    EnableMenuItem(g_84983f0, 0x9c4e, redo);
    EnableMenuItem(g_84983f0, 0x9c4f, undo);
}

/* The current page. */
#define PAGE (&g_38a25a0[g_849833c])

/* The name of the file of the current page (the field +0xa0 of the page). */
#define FNAME (g_38a2640[g_849833c])

/* Sets the title of the main window to the name of the file. */
#define MED_SETTITLE(name)                                                          \
    {                                                                               \
        char *t_ = (name);                                                          \
        if (t_) {                                                                   \
            if (*t_)                                                                \
                sprintf(g_568094, textbin_Find("Dialog Message", "DFMED_TITLE_PLUS_FNAME"), \
                    textbin_Find("Dialog Message", "CONSUMER"), "2.06b", t_);         \
            else                                                                    \
                sprintf(g_568094, textbin_Find("Dialog Message", "DFMED_TITLE"),       \
                    textbin_Find("Dialog Message", "CONSUMER"), "2.06b");             \
            SendMessageA(g_84983a0, WM_SETTEXT, 0, (LPARAM)g_568094);               \
        }                                                                           \
    }

/* Asks to save the current page if it was changed. Cancel returns 0.
 * Retail bug: it always saves the first page. */
#define MED_ASKSAVE()                                                               \
    if (g_8bf09f0[g_849833c]) {                                                     \
        sprintf(buf, textbin_Find("Dialog Message", "LIKETOSAVE-S"), PAGE->filename);  \
        r = MessageBoxA(g_84983a0, buf, textbin_Find("Dialog Message", "NOTICE"), 0x23); \
        if (r == IDCANCEL)                                                          \
            return 0;                                                               \
        if (r == IDYES) {                                                           \
            if (!SaveMissionAs(g_84983a0, &g_38a25a0[0]))                              \
                return 0;                                                           \
            g_8bf09f0[g_849833c] = 0;                                               \
        }                                                                           \
    }

#ifndef WM_MOUSEWHEEL
#define WM_MOUSEWHEEL 0x20a
#endif

#define MK_CONTROL_ 8
#define MK_SHIFT_ 4

/* 0x4266e0: the window procedure of the main window.
 * near: all messages, keys and command ids are in the retail order, and
 * the compare trees and jump tables agree, but for one node: retail
 * compares the command id with 0xd9, we compare it with 0xd8. About 600
 * normalized lines are different. The first difference is in WM_DRAWITEM
 * (retail loads rc.right in edx, we load it in eax). Most others are tail
 * merges: retail does not merge the "push; push; call SendMessageA/
 * InvalidateRect; return 0" tails that we merge (or the opposite), because
 * the scratch registers (eax, ecx, edx in turn) are out of phase by one.
 * Tried: the globals as fields of MED (this put the loads of g_8498380 in
 * the retail form), a local temp in MED_SETTITLE (this put the "add; je"
 * in the retail form), if/else in place of ?: for InvalidateRect in
 * WM_PAINT, MEDKEY.flags as a byte (orb), an explicit "case 0xde: break"
 * (no change), &g_8498380 in place of GetMed() (no change). */
LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    RECT rc;
    char buf[256];
    PAINTSTRUCT ps;
    LRESULT res;
    HDC hdc;
    HWND item;
    MEDIMAGE *img;
    MEDPAGE *pg;
    MEDTILE *tile;
    MED *med;
    int mods;
    int undo;
    int redo;
    int sel;
    int id;
    int r;
    int i;
    int n;
    int v;
    int ok;
    int ok2;

    res = g_8498224(hwnd, msg, wParam, lParam);
    if (res)
        return res;

    switch (msg) {
    case WM_CREATE:
        CreateMapButtons(hwnd);
        return 0;

    case WM_ACTIVATE:
        g_84983d4 = LOWORD(wParam) != 0;
        break;

    case WM_DRAWITEM:
        if (wParam >= 0x800c && wParam <= 0x800d) {
            sel = ((DRAWITEMSTRUCT *)lParam)->itemState & 1;
            id = ((DRAWITEMSTRUCT *)lParam)->itemData;
            hdc = GetDC(g_8c04f24[g_849833c]);
            SendMessageA(g_8c04f24[g_849833c], LB_GETITEMRECT, id, (LPARAM)&rc);
            img = &g_8c0502c[0][sel];
            if (img)
                med_4309d0(img, ((DRAWITEMSTRUCT *)lParam)->hDC, rc.left - 2, rc.top,
                    rc.right - rc.left + 2, rc.bottom - rc.top);
            sprintf(buf, "%s (%.2d) ", textbin_Find("Med Window Text", "CHAR_TILE"), id + 1);
            rc.top += 2;
            rc.left++;
            DrawTextA(hdc, buf, -1, &rc, 0x120);
            rc.top -= 2;
            rc.left--;
            DrawTileImage(hdc, g_8c04ef8[g_849833c], id, rc.left + g_84983fc * 27 / 2, rc.top + 2);
            ReleaseDC(g_8c04f24[g_849833c], hdc);
        } else {
            item = ((DRAWITEMSTRUCT *)lParam)->hwndItem;
            sel = ((DRAWITEMSTRUCT *)lParam)->itemState & 1;
            GetWindowRect(item, &rc);
            if (item == g_8c04f00)
                img = &g_8c0502c[1][sel];
            else if (item == g_8c04f04)
                img = &g_8c0502c[2][sel];
            else if (item == g_8c04f0c)
                img = &g_8c0502c[3][sel];
            else if (item == g_8c04f08)
                img = &g_8c0502c[4][sel];
            else if (item == g_8c04f10)
                img = &g_8c0502c[5][sel];
            else if (item == g_8c04f14) {
                i = 0;
                if (g_8c05450 == 1)
                    i = 1;
                img = &g_8c0502c[6][i];
            } else
                break;
            if (img)
                med_4309d0(img, ((DRAWITEMSTRUCT *)lParam)->hDC, 0, 0, rc.right - rc.left, rc.bottom - rc.top);
        }
        break;

    case WM_PAINT:
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        if (g_8bf092c)
            InvalidateRect(g_8bf0934, NULL, TRUE);
        else
            InvalidateRect(g_84983d8, NULL, TRUE);
        return g_8498224(hwnd, msg, wParam, lParam);

    case WM_CLOSE:
    case WM_QUERYENDSESSION:
        MED_ASKSAVE();
        if (PAGE->mapchanged == 1) {
            r = MessageBoxA(hwnd, textbin_Find("Dialog Message", "SAVE_CHARACTER_MAP?"),
                textbin_Find("Dialog Message", "EXIT"), 0x23);
            if (r == IDCANCEL)
                return 0;
            if (r == IDYES) {
                SavePcx(PAGE->map1, PAGE->map2, g_MedTerrain + 0x224, 0x400, 0x400);
                PAGE->mapchanged = 0;
                return 0;
            }
        }
        break;

    case WM_DESTROY:
        KillTimer(g_84983a0, 1);
        PostQuitMessage(0);
        return 0;

    case WM_NOTIFY:
        if (((NMHDR *)lParam)->hwndFrom == g_8bf0520 && ((NMHDR *)lParam)->code == (UINT)-0x227) {
            g_8bf0a04 = SendMessageA(g_8bf0520, 0x132f, 0, 0) == 2;
            med_4308b0(&g_8498380);
            SetForegroundWindow(g_84983e0);
            SetFocus(g_84983a0);
            InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateRect(g_84983d8, NULL, FALSE);
        }
        break;

    case WM_KEYUP:
        g_8beb8cc[(char)wParam].down = 0;
        if (g_8bf092c)
            return View3DProc(g_8bf0934, WM_KEYUP, wParam, lParam);
        break;

    case WM_KEYDOWN:
        mods = 0;
        if (GetAsyncKeyState(VK_CONTROL))
            mods = MK_CONTROL_;
        if (GetAsyncKeyState(VK_SHIFT))
            mods |= MK_SHIFT_;
        if (GetAsyncKeyState(VK_CONTROL))
            g_8beb8cc[(char)wParam].flags |= 8;
        if (GetAsyncKeyState(VK_SHIFT))
            g_8beb8cc[(char)wParam].flags |= 4;
        g_8beb8cc[(char)wParam].down = 1;
        g_8beb8cc[(char)wParam].count++;
        undo = 0;
        redo = 0;
        if (!list_Count(&g_8c04ed0[g_849833c]))
            redo = undo = 1;
        if (list_GetCur(&g_8c04ed0[g_849833c]) == list_Last(&g_8c04ed0[g_849833c]))
            undo = 1;
        if (list_GetCur(&g_8c04ed0[g_849833c]) == list_First(&g_8c04ed0[g_849833c]))
            redo = 1;
        EnableMenuItem(g_84983f0, 0x9c4e, redo);
        EnableMenuItem(g_84983f0, 0x9c4f, undo);
        if (g_8bf092c)
            return View3DProc(g_8bf0934, WM_KEYDOWN, wParam, lParam);
        switch (wParam) {
        case VK_TAB:
            if (PAGE->hwnd)
                SendMessageA(PAGE->hwnd, WM_KEYDOWN, VK_TAB, 0);
            return 0;
        case VK_INSERT:
            SendMessageA(g_84983a0, WM_COMMAND, 0xa3, 0);
            return 0;
        case VK_DELETE:
            SendMessageA(g_84983a0, WM_COMMAND, 0xa2, 0);
            return 0;
        case VK_LEFT:
            if ((mods & MK_SHIFT_) && (mods & MK_CONTROL_))
                med_SaveUndoRotate(&g_8498380, -90, g_8498300 & 0x800000);
            else if (mods & MK_SHIFT_)
                med_SaveUndoRotate(&g_8498380, -1, g_8498300 & 0x800000);
            else if (mods & MK_CONTROL_)
                med_SaveUndoMove(&g_8498380, -0x100, 0, 0, g_8498300 & 0x800000, 1);
            else
                med_SaveUndoMove(&g_8498380, -0x10000, 0, 0, g_8498300 & 0x800000, 1);
            return 0;
        case VK_RIGHT:
            if ((mods & MK_SHIFT_) && (mods & MK_CONTROL_))
                med_SaveUndoRotate(&g_8498380, 90, g_8498300 & 0x800000);
            else if (mods & MK_SHIFT_)
                med_SaveUndoRotate(&g_8498380, 1, g_8498300 & 0x800000);
            else if (mods & MK_CONTROL_)
                med_SaveUndoMove(&g_8498380, 0x100, 0, 0, g_8498300 & 0x800000, 1);
            else
                med_SaveUndoMove(&g_8498380, 0x10000, 0, 0, g_8498300 & 0x800000, 1);
            return 0;
        case VK_UP:
            if ((mods & MK_SHIFT_) && (mods & MK_CONTROL_))
                med_SaveUndoMove(&g_8498380, 0, 0, 0x100, g_8498300 & 0x800000, 1);
            else if (mods & MK_SHIFT_)
                med_SaveUndoMove(&g_8498380, 0, 0, 0x10000, g_8498300 & 0x800000, 1);
            else if (mods & MK_CONTROL_)
                med_SaveUndoMove(&g_8498380, 0, 0x100, 0, g_8498300 & 0x800000, 1);
            else
                med_SaveUndoMove(&g_8498380, 0, 0x10000, 0, g_8498300 & 0x800000, 1);
            return 0;
        case VK_DOWN:
            if ((mods & MK_SHIFT_) && (mods & MK_CONTROL_))
                med_SaveUndoMove(&g_8498380, 0, 0, -0x100, g_8498300 & 0x800000, 1);
            else if (mods & MK_SHIFT_)
                med_SaveUndoMove(&g_8498380, 0, 0, -0x10000, g_8498300 & 0x800000, 1);
            else if (mods & MK_CONTROL_)
                med_SaveUndoMove(&g_8498380, 0, -0x100, 0, g_8498300 & 0x800000, 1);
            else
                med_SaveUndoMove(&g_8498380, 0, -0x10000, 0, g_8498300 & 0x800000, 1);
            return 0;
        case VK_RETURN:
            if ((mods & MK_SHIFT_) && (mods & MK_CONTROL_))
                ;
            else if (mods & MK_SHIFT_)
                med_42abf0(1);
            else if (mods & MK_CONTROL_)
                ;
            else
                med_42abf0(0);
            InvalidateRect(g_84983d8, NULL, FALSE);
            SendMessageA(g_8bf0520, 0x132f, 0, 0);
            InvalidateRect(g_84983e0, NULL, TRUE);
            return 0;
        case VK_NUMPAD4:
            g_8498310 += g_8498338 / -10;
            InvalidateRect(g_84983e4, NULL, TRUE);
            DrawMap(PAGE);
            return 0;
        case VK_NUMPAD2:
            g_8498314 += g_8498338 / -10;
            InvalidateRect(g_84983e4, NULL, TRUE);
            DrawMap(PAGE);
            return 0;
        case VK_NUMPAD6:
            g_8498310 += g_8498338 / 10;
            InvalidateRect(g_84983e4, NULL, TRUE);
            DrawMap(PAGE);
            return 0;
        case VK_SPACE:
            DrawMap(PAGE);
            return 0;
        case VK_F1:
            SendMessageA(g_84983a0, WM_COMMAND, 0x65, 0);
            return 0;
        case VK_F2:
            SendMessageA(g_84983a0, WM_COMMAND, 0x66, 0);
            return 0;
        case VK_F3:
            SendMessageA(g_84983a0, WM_COMMAND, 0x67, 0);
            return 0;
        case VK_F5:
            SendMessageA(g_84983a0, WM_COMMAND, 0x8000, 0);
            return 0;
        case VK_F6:
            SendMessageA(g_84983a0, WM_COMMAND, 0x8001, 0);
            return 0;
        case VK_F7:
            SendMessageA(g_84983a0, WM_COMMAND, 0x8002, 0);
            return 0;
        case VK_F8:
            SendMessageA(g_84983a0, WM_COMMAND, 0x8003, 0);
            return 0;
        case VK_F9:
            SendMessageA(g_84983a0, WM_COMMAND, 0x8004, 0);
            return 0;
        case 'C':
        case 0x143:
            GetAsyncKeyState(VK_CONTROL);
            if (GetAsyncKeyState(VK_CONTROL))
                med_Copy();
            return 0;
        case 'D':
        case 0x144:
            SendMessageA(g_8498410, BM_SETSTYLE, 0x8000, 1);
            ShowWindow(g_84983d8, SW_HIDE);
            View3DOpen(&g_8bf0524);
            return 0;
        case 'E':
        case 0x145:
        case VK_F4:
            return 0;
        case 'H':
        case 0x148:
            if ((mods & MK_SHIFT_) && (mods & MK_CONTROL_))
                return 0;
            if (mods & MK_SHIFT_)
                return 0;
            if (mods & MK_CONTROL_)
                return 0;
            SendMessageA(g_84983a0, WM_COMMAND, 0x4af8, 0);
            return 0;
        case 'M':
        case 0x14d:
            g_8c09884 = 0;
            g_8c09888 = 0;
            med_StartMove(GetMed());
            return 0;
        case 'R':
        case 0x152:
            if ((mods & MK_SHIFT_) && (mods & MK_CONTROL_))
                ;
            else if (mods & MK_SHIFT_)
                ;
            else {
                g_8498318 = 0;
                g_8498314 = 0;
                g_8498310 = 0;
                if (!(mods & MK_CONTROL_))
                    g_849830c = 0.001f;
            }
            InvalidateRect(g_84983d8, NULL, FALSE);
            return 0;
        case 'U':
        case 0x155:
            SendMessageA(g_84983a0, WM_COMMAND, 0x90, 0);
            SetFocus(g_84983a0);
            return 0;
        case 'V':
        case 0x156:
            if ((mods & MK_SHIFT_) && (mods & MK_CONTROL_))
                return 0;
            if (mods & MK_SHIFT_)
                return 0;
            if (mods & MK_CONTROL_) {
                med_Paste();
                return 0;
            }
            SendMessageA(g_84983a0, WM_COMMAND, 0x4af9, 0);
            return 0;
        case 'X':
        case 0x158:
            GetAsyncKeyState(VK_CONTROL);
            if (GetAsyncKeyState(VK_CONTROL))
                med_Cut();
            return 0;
        case 'Y':
        case 0x159:
            if ((mods & MK_SHIFT_) && (mods & MK_CONTROL_))
                return 0;
            if (mods & MK_SHIFT_)
                return 0;
            if (mods & MK_CONTROL_)
                med_Redo(&g_8498380);
            return 0;
        case 'Z':
        case 0x15a:
            if ((mods & MK_SHIFT_) && (mods & MK_CONTROL_))
                return 0;
            if (mods & MK_SHIFT_)
                return 0;
            if (mods & MK_CONTROL_) {
                med_Undo(&g_8498380);
                return 0;
            }
            g_849830c = 0.001f;
            if (!SendMessageA(g_8bf0520, 0x132f, 0, 0))
                InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateView(&g_8bf0524);
            return 0;
        case VK_NUMPAD8:
            g_8498314 += g_8498338 / 10;
            InvalidateRect(g_84983e4, NULL, TRUE);
            DrawMap(PAGE);
            return 0;
        case VK_PRIOR:
        case VK_NUMPAD9:
        case VK_ADD:
            g_849830c *= 1.1f;
            if (g_849830c > 1000.0f) {
                g_849830c = 1000.0f;
                return 0;
            }
            DrawMap(PAGE);
            return 0;
        case VK_NEXT:
        case VK_NUMPAD3:
        case VK_SUBTRACT:
            g_849830c *= 0.9f;
            if (g_849830c < 0.0001) {
                g_849830c = 0.0001f;
                return 0;
            }
            DrawMap(PAGE);
            return 0;
        }
        break;

    case WM_COMMAND:
        mods = 0;
        if (GetAsyncKeyState(VK_CONTROL))
            mods = MK_CONTROL_;
        if (GetAsyncKeyState(VK_SHIFT))
            mods |= MK_SHIFT_;
        switch (LOWORD(wParam)) {
        case 0x65:
            g_849831c = 0;
            CheckRadioButton(hwnd, 0x3e9, 0x3ec, 0x3e9);
            med_CheckMenus();
            InvalidateRect(g_84983d8, NULL, TRUE);
            return 0;
        case 0x66:
            g_849831c = 1;
            CheckRadioButton(hwnd, 0x3e9, 0x3ec, 0x3ea);
            med_CheckMenus();
            InvalidateRect(g_84983d8, NULL, TRUE);
            return 0;
        case 0x67:
            g_849831c = 2;
            CheckRadioButton(hwnd, 0x3e9, 0x3ec, 0x3eb);
            med_CheckMenus();
            InvalidateRect(g_84983d8, NULL, TRUE);
            return 0;
        case 0x69:
            g_849831c = 4;
            CheckRadioButton(hwnd, 0x3e9, 0x3ec, 0x3ec);
            med_CheckMenus();
            InvalidateRect(g_84983d8, NULL, TRUE);
            InvalidateView(&g_8bf0524);
            return 0;
        case 0x6b:
            med_Copy();
            InvalidateRect(g_84983d8, NULL, FALSE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateView(&g_8bf0524);
            return 0;
        case 0x6f:
            g_8498334 ^= 1;
            med_CheckMenus();
            return 0;
        case 0x3f3:
        case 0x3f4:
            SetFocus(g_84983a0);
            return 0;
        case 0xb8:
            med_StartMove(GetMed());
            return 0;
        case 0x86:
            if (g_8bf09f0[g_849833c]) {
                sprintf(buf, textbin_Find("Dialog Message", "AREYOUSURE-S"),
                    textbin_Find("Dialog Message", "CLEAR_THIS_MISSION"));
                if (MessageBoxA(g_84983a0, buf, textbin_Find("Dialog Message", "MED"), 0x23) != IDYES)
                    return 0;
                MED_ASKSAVE();
            }
            g_8bf09f0[g_849833c] = 0;
            med_436680(PAGE);
            MED_SETTITLE(FNAME);
            prefs_Destroy(g_8c05464[g_849833c]);
            g_8498318 = 0;
            g_8498314 = 0;
            g_8498310 = 0;
            g_849830c = 0.001f;
            DrawMap(PAGE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateRect(g_84983d8, NULL, FALSE);
            InvalidateView(&g_8bf0524);
            return 0;
        case 0x87:
            MED_ASKSAVE();
            OpenMission(hwnd, PAGE);
            med_LoadModels();
            MED_SETTITLE(FNAME);
            prefs_Destroy(g_8c05464[g_849833c]);
            g_8c05464[g_849833c] = textbin_LoadNames(PAGE->filename);
            DrawMap(PAGE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateRect(g_84983d8, NULL, FALSE);
            InvalidateView(&g_8bf0524);
            return 0;
        case 0x88:
            SaveMissionAs(hwnd, PAGE);
            MED_SETTITLE(FNAME);
            return 0;
        case 0xcf:
            ExportMission(hwnd, PAGE);
            return 0;
        case 0x89:
            SendMessageA(g_84983a0, WM_CLOSE, 0, 0);
            return 0;
        case 0x91:
            g_8498330 ^= 1;
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0x92:
            if (g_8498338 < 0x100000)
                g_8498338 <<= 1;
            med_ShowGridSize();
            if (g_8498330)
                InvalidateRect(g_84983d8, NULL, TRUE);
            return 0;
        case 0x93:
            if (g_8498338 > 1)
                g_8498338 >>= 1;
            med_ShowGridSize();
            if (g_8498330)
                InvalidateRect(g_84983d8, NULL, TRUE);
            return 0;
        case 0x94:
            g_8498300 ^= 2;
            CheckDlgButton(hwnd, 0x3f9, (g_8498300 >> 1) & 1);
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0x95:
            g_8498300 ^= 8;
            CheckDlgButton(hwnd, 0x3fa, (g_8498300 >> 3) & 1);
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0x98:
            g_8498300 ^= 0x20;
            CheckDlgButton(hwnd, 0x3fb, (g_8498300 >> 5) & 1);
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0x96:
            g_8498300 ^= 0x40;
            CheckDlgButton(hwnd, 0x3fc, (g_8498300 >> 6) & 1);
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0x97:
            g_8498300 ^= 4;
            CheckDlgButton(hwnd, 0x3fd, (g_8498300 >> 2) & 1);
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0x99:
            g_8498300 ^= 0x10;
            CheckDlgButton(hwnd, 0x3fe, (g_8498300 >> 4) & 1);
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0x9a:
            g_8498300 ^= 0x20000;
            CheckDlgButton(hwnd, 0x3ff, (g_8498300 >> 17) & 1);
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0x9b:
            g_8498300 ^= 0x40000;
            CheckDlgButton(hwnd, 0x400, (g_8498300 >> 18) & 1);
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0xba:
            MedShowAll(PAGE);
            DrawMap(PAGE);
            return 0;
        case 0xbb:
            MedHideSelected(PAGE);
            MedClearSelection(PAGE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            DrawMap(PAGE);
            return 0;
        case 0xbc:
            MedHideUnselected(PAGE);
            DrawMap(PAGE);
            return 0;
        case 0x7b:
            DialogBoxParamA(g_8498398, "INTEGRITYCHECK", g_84983a0, IntegrityDlgProc, 0);
            DrawMap(PAGE);
            return 0;
        case 0xa5:
            if (g_849833c == 0)
                return 0;
            g_849833c = 0;
            CheckRadioButton(hwnd, 0x40a, 0x40b, 0x40a);
            med_CheckMenus();
            MED_SETTITLE(FNAME);
            ShowWindow(g_8c04f24[1], SW_HIDE);
            EnableWindow(g_8c04f24[1], FALSE);
            med_4308b0(&g_8498380);
            ShowWindow(g_8c04f24[0], SW_SHOW);
            EnableWindow(g_8c04f24[0], TRUE);
            InvalidateRect(g_84983d8, NULL, FALSE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateView(&g_8bf0524);
            return 0;
        case 0xa6:
            if (g_849833c == 1)
                return 0;
            g_849833c = 1;
            CheckRadioButton(hwnd, 0x40a, 0x40b, 0x40b);
            med_CheckMenus();
            MED_SETTITLE(FNAME);
            ShowWindow(g_8c04f24[0], SW_HIDE);
            EnableWindow(g_8c04f24[0], FALSE);
            med_4308b0(&g_8498380);
            ShowWindow(g_8c04f24[1], SW_SHOW);
            EnableWindow(g_8c04f24[1], TRUE);
            InvalidateRect(g_84983d8, NULL, FALSE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateView(&g_8bf0524);
            return 0;
        case 0xaa:
            if ((mods & MK_SHIFT_) && (mods & MK_CONTROL_))
                ;
            else if (mods & MK_SHIFT_)
                med_42abf0(1);
            else if (mods & MK_CONTROL_)
                ;
            else
                med_42abf0(0);
            InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateRect(g_84983d8, NULL, FALSE);
            InvalidateView(&g_8bf0524);
            return 0;
        case 0xb9:
            DialogBoxParamA(g_8498398, MAKEINTRESOURCE(0x67), g_84983a0, MissionInfoDlgProc, 0);
            InvalidateRect(g_84983d8, NULL, TRUE);
            return 0;
        case 0xa3:
            if (g_8498324 == 0) {
                g_8498320 ^= 1;
                med_CheckMenus();
                InvalidateRect(g_84983d8, NULL, TRUE);
            }
            return 0;
        case 0x73:
            DialogBoxParamA(g_8498398, "GETCENTER", g_84983a0, GetCenterProc, 0);
            InvalidateRect(g_84983e4, NULL, TRUE);
            InvalidateRect(g_84983d8, NULL, TRUE);
            return 0;
        case 0xa0:
            med_Cut();
            InvalidateRect(g_84983d8, NULL, FALSE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateView(&g_8bf0524);
            return 0;
        case 0xa1:
            med_Paste();
            InvalidateRect(g_84983d8, NULL, FALSE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateView(&g_8bf0524);
            return 0;
        case 0xa2:
            med_SaveUndoDelete(&g_8498380);
            return 0;
        case 0x7d:
            med_42ad10();
            DrawMap(PAGE);
            return 0;
        case 0x90:
            MedClearSelection(PAGE);
            DrawMap(PAGE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            return 0;
        case 0xd0:
            if (g_8498344 == 0) {
                if ((g_8498344 = med_41fe10()) != 0)
                    CheckRadioButton(hwnd, 0x40c, 0x40d, 0x40c);
            }
            return 0;
        case 0xd8:
            if (g_8498344) {
                med_41fe20();
                CheckRadioButton(hwnd, 0x40c, 0x40d, 0x40d);
                InvalidateRect(g_84983d8, NULL, TRUE);
            }
            return 0;
        case 0xd9:
            g_8498300 ^= 0x10000;
            CheckDlgButton(hwnd, 0x401, (g_8498300 >> 16) & 1);
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0xda:
            g_849832c = 0;
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0xdb:
            g_849832c = 1;
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0xf1:
            g_8498300 ^= 0x1000;
            v = (g_8498300 >> 12) & 1;
            if (!(g_8498300 & 0x1000)) {
                pg = PAGE;
                for (i = 0; i < pg->nsel; i++) {
                    if (pg->items[pg->sel[i]].type == 0x65 && pg->items[pg->sel[i]].f0 >= 3) {
                        MedToggleSelect(pg, pg->sel[i]);
                        i--;
                    }
                }
            }
            CheckDlgButton(hwnd, 0x419, v);
            med_CheckMenus();
            DrawMap(PAGE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            return 0;
        case 0xf0:
            g_8498300 ^= 0x200;
            CheckDlgButton(hwnd, 0x418, (g_8498300 >> 9) & 1);
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0xf3:
            g_8498300 ^= 0x2000;
            CheckDlgButton(hwnd, 0x41a, (g_8498300 >> 13) & 1);
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0xe4:
            g_8498300 ^= 0x800;
            CheckDlgButton(hwnd, 0x411, (g_8498300 >> 11) & 1);
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0xe5:
            g_8498300 ^= 0x200000;
            CheckDlgButton(hwnd, 0x412, (g_8498300 >> 21) & 1);
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0xdc:
            g_8498300 ^= 0x80000;
            CheckDlgButton(hwnd, 0x416, (g_8498300 >> 19) & 1);
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0xdd:
            g_8498300 ^= 0x100000;
            CheckDlgButton(hwnd, 0x417, (g_8498300 >> 20) & 1);
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0xeb:
            g_8498300 ^= 0x800000;
            CheckDlgButton(hwnd, 0x404, (g_8498300 >> 23) & 1);
            return 0;
        case 0xf2:
            if (g_8c05450) {
                med = GetMed();
                if (med) {
                    med->toolbar = 0;
                    HideToolbar(med->tb);
                }
            } else {
                med = GetMed();
                if (med) {
                    med->toolbar = 1;
                    ShowToolbar(med->tb);
                }
            }
            med_CheckMenus();
            InvalidateRect(g_84983e0, NULL, TRUE);
            SetFocus(g_84983a0);
            return 0;
        case 0xe1:
            MedCountGroups(PAGE);
            DialogBoxParamA(g_8498398, "EDITGROUPS", g_84983a0, GroupsDlgProc, 0);
            DrawMap(PAGE);
            return 0;
        case 0xe3:
            DialogBoxParamA(g_8498398, "WAVLISTS", g_84983a0, WavListsDlgProc, 0);
            DrawMap(PAGE);
            return 0;
        case 0xe7:
            DialogBoxParamA(g_8498398, "LAYERNAMES", g_84983a0, LayerNamesDlgProc, 0);
            DrawMap(PAGE);
            return 0;
        case 0xdf:
            MedBuildWaypointLists(PAGE);
            DialogBoxParamA(g_8498398, "EDITWAYPOINTS", g_84983a0, EditWaypointsDlgProc, 0);
            DrawMap(PAGE);
            return 0;
        case 0xe8:
            DialogBoxParamA(g_8498398, "WAYPOINTNAMES", g_84983a0, WaypointNamesDlgProc, 0);
            DrawMap(PAGE);
            return 0;
        case 0xe0:
            DialogBoxParamA(g_8498398, "EDITEVENTS", g_84983a0, EventsDlgProc, 0);
            return 0;
        case 0xe2:
            pg = PAGE;
            v = pg->items[pg->sel[pg->nsel - 1]].f0;
            for (i = 0; i < pg->nitems; i++) {
                if (IsItemVisible(pg, i) && pg->items[i].f0 == v)
                    MedSelectItem(pg, i);
            }
            InvalidateRect(g_84983d8, NULL, FALSE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateView(&g_8bf0524);
            return 0;
        case 0xee:
            pg = PAGE;
            v = pg->items[pg->sel[pg->nsel - 1]].f48;
            if (v) {
                for (i = 0; i < pg->nitems; i++) {
                    if (IsItemVisible(pg, i) && pg->items[i].f48 == v)
                        MedSelectItem(pg, i);
                }
            }
            InvalidateRect(g_84983d8, NULL, FALSE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateView(&g_8bf0524);
            return 0;
        case 0xec:
            pg = PAGE;
            v = pg->items[pg->sel[pg->nsel - 1]].f44;
            if (v) {
                for (i = 0; i < pg->nitems; i++) {
                    if (IsItemVisible(pg, i) && pg->items[i].f44 == v)
                        MedSelectItem(pg, i);
                }
            }
            InvalidateRect(g_84983d8, NULL, FALSE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateView(&g_8bf0524);
            return 0;
        case 0xed:
            med_SelectThisGroup(&g_8498380);
            InvalidateRect(g_84983d8, NULL, FALSE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateView(&g_8bf0524);
            return 0;
        case 0xef:
            pg = PAGE;
            v = pg->items[pg->sel[pg->nsel - 1]].f44;
            if (v) {
                for (i = 0; i < pg->nitems; i++) {
                    if (IsItemVisible(pg, i) && pg->items[i].f44 == v)
                        MedDeselectItem(pg, i);
                }
            }
            InvalidateRect(g_84983d8, NULL, FALSE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateView(&g_8bf0524);
            return 0;
        case 0xe6:
            DialogBoxParamA(g_8498398, "VISIBLELAYERS", g_84983a0, VisibleLayersDlgProc, 0);
            DrawMap(PAGE);
            return 0;
        case 0xe9:
        case 0xea:
            return 0;
        case 0x3e9:
            SendMessageA(g_84983a0, WM_COMMAND, 0x65, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3ea:
            SendMessageA(g_84983a0, WM_COMMAND, 0x66, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3eb:
            SendMessageA(g_84983a0, WM_COMMAND, 0x67, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3ec:
            SendMessageA(g_84983a0, WM_COMMAND, 0x69, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3ee:
            SendMessageA(g_84983a0, WM_COMMAND, 0xc4, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3ef:
            SendMessageA(g_84983a0, WM_COMMAND, 0xc5, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3f0:
            SendMessageA(g_84983a0, WM_COMMAND, 0xc6, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3f2:
            SendMessageA(g_84983a0, WM_COMMAND, 0x90, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x415:
            g_8498300 ^= 0x400;
            CheckDlgButton(hwnd, 0x414, (g_8498300 >> 10) & 1);
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0x40c:
            SendMessageA(g_84983a0, WM_COMMAND, 0xd0, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x40d:
            SendMessageA(g_84983a0, WM_COMMAND, 0xd8, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x410:
            SendMessageA(g_84983a0, WM_COMMAND, 0x91, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3f5:
            SendMessageA(g_84983a0, WM_COMMAND, 0x93, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3f6:
            SendMessageA(g_84983a0, WM_COMMAND, 0x92, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3f7:
            SendMessageA(g_84983a0, WM_COMMAND, 0x6f, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x419:
            SendMessageA(g_84983a0, WM_COMMAND, 0xf1, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x418:
            SendMessageA(g_84983a0, WM_COMMAND, 0xf0, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3f9:
            SendMessageA(g_84983a0, WM_COMMAND, 0x94, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3fa:
            SendMessageA(g_84983a0, WM_COMMAND, 0x95, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3fb:
            SendMessageA(g_84983a0, WM_COMMAND, 0x98, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3fe:
            SendMessageA(g_84983a0, WM_COMMAND, 0x99, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3fc:
            SendMessageA(g_84983a0, WM_COMMAND, 0x96, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3fd:
            SendMessageA(g_84983a0, WM_COMMAND, 0x97, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x411:
            SendMessageA(g_84983a0, WM_COMMAND, 0xe4, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x41a:
            SendMessageA(g_84983a0, WM_COMMAND, 0xf3, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x412:
            SendMessageA(g_84983a0, WM_COMMAND, 0xe5, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x414:
            SendMessageA(g_84983a0, WM_COMMAND, 0x415, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x3ff:
            SendMessageA(g_84983a0, WM_COMMAND, 0x9a, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x400:
            SendMessageA(g_84983a0, WM_COMMAND, 0x9b, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x401:
            SendMessageA(g_84983a0, WM_COMMAND, 0xd9, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x416:
            SendMessageA(g_84983a0, WM_COMMAND, 0xdc, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x417:
            SendMessageA(g_84983a0, WM_COMMAND, 0xdd, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x404:
            SendMessageA(g_84983a0, WM_COMMAND, 0xeb, 0);
            InvalidateRect(g_84983e0, NULL, TRUE);
            SetFocus(g_84983a0);
            return 0;
        case 0x402:
            g_8bf09fc = g_8bf09fc == 0;
            SetFocus(g_84983a0);
            InvalidateRect(g_84983d8, NULL, FALSE);
            InvalidateView(&g_8bf0524);
            return 0;
        case 0x403:
            SendMessageA(g_84983a0, WM_COMMAND, 0xea, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x40a:
            SendMessageA(g_84983a0, WM_COMMAND, 0xa5, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x40b:
            SendMessageA(g_84983a0, WM_COMMAND, 0xa6, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x413:
            SendMessageA(g_84983a0, WM_COMMAND, 0xe6, 0);
            SetFocus(g_84983a0);
            return 0;
        case 0x8000:
            pg = PAGE;
            if (pg->nsel == 0)
                return 0;
            for (i = 0; i < pg->nsel; i++) {
                if (pg->items[pg->sel[i]].type == 0x65 && pg->items[pg->sel[i]].f0 >= 3) {
                    tile = GetMapTile(g_8c04ef8[g_849833c], pg->items[pg->sel[i]].tile);
                    TurnTileLeft(tile);
                    pg->items[pg->sel[i]].f4 = tile->flags;
                }
            }
            InvalidateRect(g_84983d8, NULL, FALSE);
            SetFocus(g_84983a0);
            return 0;
        case 0x800e:
        case 0x800f:
        case 0x8010:
        case 0x8011:
        case 0x8012:
        case 0x8013:
        case 0x8014:
        case 0x8015:
        case 0x8016:
        case 0x8017:
            n = LOWORD(wParam) - 0x800e;
            MED_ASKSAVE();
            MedLoadMissionText(PAGE, g_8c05460->names[n]);
            med_LoadModels();
            strcpy(PAGE->filename, g_8c05460->names[n]);
            strcpy(g_8c04f2c[g_849833c], PAGE->filename);
            prefs_AddRecent(g_8c05460, PAGE->filename);
            med_430a80(&g_8498380);
            prefs_Destroy(g_8c05464[g_849833c]);
            g_8c05464[g_849833c] = textbin_LoadNames(PAGE->filename);
            MED_SETTITLE(FNAME);
            InvalidateRect(hwnd, NULL, TRUE);
            break;
        case 0x800c:
        case 0x800d:
            if (HIWORD(wParam) == 1) {
                i = SendMessageA(g_8c04f24[g_849833c], LB_GETCURSEL, 0, 0);
                SendMessageA(g_8c04f24[g_849833c], LB_SETCURSEL, (WPARAM)-1, 0);
                med_AddTile(&g_8498380, i);
                SetFocus(g_84983a0);
            }
            return 0;
        case 0x800a:
            if (g_8bf092c == 0) {
                SendMessageA(g_8498410, BM_SETSTYLE, 0x8000, 1);
                ShowWindow(g_84983d8, SW_HIDE);
                View3DOpen(&g_8bf0524);
                return 0;
            }
            SendMessageA(g_8498410, BM_SETSTYLE, 0x1000, 1);
            View3DKill(&g_8bf0524);
            return 0;
        case 0x8001:
            pg = PAGE;
            if (pg->nsel == 0)
                return 0;
            for (i = 0; i < pg->nsel; i++) {
                MEDITEM *it = &pg->items[pg->sel[i]];
                if (it->type == 0x65 && it->f0 >= 3) {
                    tile = GetMapTile(g_8c04ef8[g_849833c], it->tile);
                    TurnTileRight(tile);
                    pg->items[pg->sel[i]].f4 = tile->flags;
                }
            }
            InvalidateRect(g_84983d8, NULL, FALSE);
            SetFocus(g_84983a0);
            return 0;
        case 0x8002:
            pg = PAGE;
            if (pg->nsel == 0)
                return 0;
            for (i = 0; i < pg->nsel; i++) {
                MEDITEM *it = &pg->items[pg->sel[i]];
                if (it->type == 0x65 && it->f0 >= 3) {
                    tile = GetMapTile(g_8c04ef8[g_849833c], it->tile);
                    FlipTileX(tile);
                    pg->items[pg->sel[i]].f4 = tile->flags;
                }
            }
            InvalidateRect(g_84983d8, NULL, FALSE);
            SetFocus(g_84983a0);
            return 0;
        case 0x8003:
            pg = PAGE;
            if (pg->nsel == 0)
                return 0;
            for (i = 0; i < pg->nsel; i++) {
                MEDITEM *it = &pg->items[pg->sel[i]];
                if (it->type == 0x65 && it->f0 >= 3) {
                    tile = GetMapTile(g_8c04ef8[g_849833c], it->tile);
                    FlipTileY(tile);
                    pg->items[pg->sel[i]].f4 = tile->flags;
                }
            }
            InvalidateRect(g_84983d8, NULL, FALSE);
            SetFocus(g_84983a0);
            return 0;
        case 0x8004:
            pg = PAGE;
            if (pg->nsel == 0)
                return 0;
            for (i = 0; i < pg->nsel; i++) {
                MEDITEM *it = &pg->items[pg->sel[i]];
                if (it->type == 0x65 && it->f0 >= 3) {
                    tile = GetMapTile(g_8c04ef8[g_849833c], it->tile);
                    ClearTileRotation(tile);
                    pg->items[pg->sel[i]].f4 = tile->flags;
                }
            }
            InvalidateRect(g_84983d8, NULL, FALSE);
            SetFocus(g_84983a0);
            return 0;
        case 0x8005:
            SendMessageA(hwnd, WM_COMMAND, 0xf2, 0);
            return 0;
        case 0x8007:
            med_430700(&g_8498380);
            InvalidateRect(g_84983e0, NULL, TRUE);
            SetFocus(g_84983a0);
            return 0;
        case 0x8008:
            if (g_8c04ef8[g_849833c] && g_8c04ef8[g_849833c]->count && GetMed()) {
                if (MessageBoxA(g_84983a0, textbin_Find("Dialog Message", "SAVE_CHAR_INFO"),
                        "Tiler Warning", 0x24) == IDYES)
                    med_430700(&g_8498380);
            }
            med_LoadTil(&g_8498380);
            InvalidateRect(g_84983d8, NULL, FALSE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            SetFocus(g_84983a0);
            return 0;
        case 0x8009:
            pg = PAGE;
            if (g_8c04ef8[g_849833c]->count) {
                sprintf(buf, textbin_Find("Dialog Message", "AREYOUSURE-S"),
                    textbin_Find("Dialog Message", "CLEAR_THIS_TILESET"));
                if (MessageBoxA(g_84983a0, buf, textbin_Find("Dialog Message", "MED"), 0x23) != IDYES)
                    return 0;
            }
            MedClearSelection(pg);
            for (i = 0; i < pg->nitems; i++) {
                if (pg->items[i].type == 0x65 && pg->items[i].f0 >= 3)
                    MedSelectItem(pg, i);
            }
            MedDeleteSelected(pg);
            ClearMapTiles(g_8c04ef8[g_849833c]);
            InvalidateRect(g_84983d8, NULL, TRUE);
            InvalidateRect(g_84983e0, NULL, FALSE);
            SetFocus(g_84983a0);
            return 0;
        case 0x8006:
            return 0;
        case 0x9c41:
            med_SnapToGrid(&g_8498380);
            InvalidateRect(g_84983d8, NULL, FALSE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            InvalidateView(&g_8bf0524);
            return 0;
        case 0x9c54:
            if (PAGE->filename[0]) {
                strcpy(buf, PAGE->filename);
                SetExtension(buf, "WAC");
                _spawnl(_P_NOWAIT, "C:\\windows\\notepad.exe", "notepad.exe", buf, NULL);
            }
            break;
        case 0x9c52:
            if (PAGE->filename[0]) {
                strcpy(buf, PAGE->filename);
                SetExtension(buf, "SCR");
                _spawnl(_P_NOWAIT, "C:\\windows\\notepad.exe", "notepad.exe", buf, NULL);
            }
            break;
        case 0x9c50:
            if (PAGE->filename[0]) {
                strcpy(buf, PAGE->filename);
                SetExtension(buf, "SCR");
                _spawnl(_P_WAIT, "sndc.exe", "sndc.exe", buf, NULL);
                prefs_Destroy(g_8c05464[g_849833c]);
                g_8c05464[g_849833c] = textbin_LoadNames(buf);
                DrawMap(PAGE);
                InvalidateRect(g_84983e0, NULL, TRUE);
                InvalidateRect(g_84983d8, NULL, FALSE);
                InvalidateView(&g_8bf0524);
            }
            break;
        case 0x9c51:
            if (PAGE->filename[0]) {
                strcpy(buf, PAGE->filename);
                SetExtension(buf, "RC");
                _spawnl(_P_NOWAIT, "texttool.exe", "texttool.exe", buf, NULL);
            }
            break;
        case 0x9c53:
            g_8498328 ^= 1;
            med_CheckMenus();
            InvalidateRect(g_84983d8, NULL, TRUE);
            return 0;
        case 0x9c5c:
            g_5682f8 = 1;
        case 0x9c5b:
            if (PAGE->filename[0])
                ok = MedSaveMissionText(PAGE, PAGE->filename);
            else
                ok = SaveMissionAs(hwnd, PAGE);
            strcpy(buf, PAGE->filename);
            SetExtension(buf, "bms");
            ok2 = med_436aa0(PAGE, buf, 0);
            g_8bf09f0[g_849833c] = 0;
            prefs_AddRecent(g_8c05460, PAGE->filename);
            if (ok && ok2)
                MessageBoxA(hwnd, textbin_Find("Dialog Message", "SAVED_AND_EXPORTED"), g_4bd950, 0);
            return 0;
        case 0x9c4a:
            g_849832c = 2;
            med_CheckMenus();
            DrawMap(PAGE);
            return 0;
        case 0x9c58:
            GroundSelected(PAGE);
            break;
        case 0x9c4b:
            ReportBlinkGroups(PAGE);
            return 0;
        case 0x9c46:
            DialogBoxParamA(g_8498398, MAKEINTRESOURCE(0x1790), g_84983a0, AboutDlgProc, 0);
            return 0;
        case 0x9c47:
            DialogBoxParamA(g_8498398, "EDITBRIEFING", g_84983a0, BriefingDlgProc, 0);
            InvalidateRect(g_84983d8, NULL, TRUE);
            return 0;
        case 0x9c44:
            MedBuildAreas(PAGE);
            DialogBoxParamA(g_8498398, "EDITAREATRIGGERS", g_84983a0, AreaTriggersDlgProc, 0);
            DrawMap(PAGE);
            return 0;
        case 0x9c56:
            DialogBoxParamA(g_8498398, MAKEINTRESOURCE(0x1793), g_84983a0, FindItemsDlgProc, 0);
            DrawMap(PAGE);
            return 0;
        case 0x9c42:
            DialogBoxParamA(g_8498398, "WIND", g_84983a0, WindDlgProc, 0);
            return 0;
        case 0x9c5a:
            DialogBoxParamA(g_8498398, "WEAPON_LOADOUTS", g_84983a0, LoadoutDlgProc, 0);
            InvalidateRect(g_84983d8, NULL, TRUE);
            return 0;
        case 0x9c48:
            DialogBoxParamA(g_8498398, "GROUPROTATE", g_84983a0, GroupRotateDlgProc, 0);
            return 0;
        case 0x9c4d:
            DialogBoxParamA(g_8498398, "SELECTBLINKGROUP", g_84983a0, SelectBlinkGroupDlgProc, 0);
            DrawMap(PAGE);
            InvalidateRect(g_84983e0, NULL, TRUE);
            return 0;
        case 0x9c57:
            RenumberItems(PAGE);
            break;
        case 0x9c59:
            OpenDialog65(PAGE);
            break;
        case 0x9c4e:
            med_Undo(&g_8498380);
            return 0;
        case 0x9c4f:
            med_Redo(&g_8498380);
            return 0;
        case 0x9c45:
            return 0;
        }
        break;

    case WM_TIMER:
        switch (wParam) {
        case 1:
            if (g_38a25a0[0].nitems)
                MedSaveMissionText(&g_38a25a0[0], "C:\\MEDP1BCK.MIS");
            if (g_38a25a0[1].nitems)
                MedSaveMissionText(&g_38a25a0[1], "C:\\MEDP2BCK.MIS");
            return 0;
        }
        break;

    case WM_MOUSEWHEEL:
        n = (short)HIWORD(wParam) / 120;
        if (n == 0)
            return 0;
        med = GetMed();
        if (med == NULL || med->tiles[g_849833c] == NULL || g_8bf0a04 == 0)
            return 0;
        SendMessageA(g_8c04f24[g_849833c], LB_SETTOPINDEX,
            SendMessageA(g_8c04f24[g_849833c], LB_GETTOPINDEX, 0, 0) - n, 0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}
