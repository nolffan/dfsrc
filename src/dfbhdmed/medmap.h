/*
 * medmap.h: the structures of the editor that the files of range e08 use:
 * the main object of the editor (MedWnd, one global at 0x8498380) and the
 * maps (MedMap, the array at 0x38a25a0). Only the known fields have names;
 * the pad arrays keep the offsets of retail.
 */
#ifndef MEDMAP_H
#define MEDMAP_H

#include <windows.h>

/* The options that the editor keeps (the preferences). */
typedef struct MedOpts {
    int x0;                     /* 0x0 */
    int x4;                     /* 0x4 */
    int v[20];                  /* 0x8: the values of the options of the view */
    char recent[10][256];       /* 0x58: the recent files */
} MedOpts;

/* A named entry of a list of the mission (0x20 bytes): the wave lists,
   the dialogs. */
typedef struct MedDlg {
    int x0;
    char name[28];              /* 0x4 */
} MedDlg;

/* The main object of the editor (one global, g_8498380). */
typedef struct MedWnd {
    char pad0[0x20];
    HWND hwnd;                  /* 0x20 */
    char pad24[0x70 - 0x24];
    HMENU hmenu;                /* 0x70 */
    char pad74[0x753540 - 0x74];
    void *texts[1];             /* 0x753540: the texts of the conditions, by map */
    char pad753544[0x7581a0 - 0x753544];
    HWND x7581a0;               /* 0x7581a0: the tab control */
    char pad7581a4[0x758684 - 0x7581a4];
    int x758684;                /* 0x758684 */
    int x758688[7];             /* 0x758688: by g_849833c */
    char pad7586a4[0x76cb78 - 0x7586a4];
    int x76cb78[13];            /* 0x76cb78: by g_849833c */
    char x76cbac[7][64];        /* 0x76cbac: the tile file names, by g_849833c */
    char pad76cd6c[0x76d0e0 - 0x76cd6c];
    MedOpts *opts;              /* 0x76d0e0 */
    MedDlg *dlgs[1];            /* 0x76d0e4: the wave lists, by g_849833c */
} MedWnd;

/* An object of the map (0x17c bytes). */
typedef struct MedObj {
    int x0;                     /* 0x0: the model */
    int id;                     /* 0x4 */
    int kind;                   /* 0x8: 3 person, 4 vehicle, 0x65 tile */
    char padc[0x4c - 0xc];
    int area;                   /* 0x4c */
    char pad50[0xd8 - 0x50];
    int def;                    /* 0xd8: the index in g_8c082c0 */
    char paddc[0x17c - 0xdc];
} MedObj;

/* A waypoint list of the map (0x60c bytes). */
typedef struct MedWpList {
    char name[0x60c];
} MedWpList;

/* A group of the map (0x110 bytes). */
typedef struct MedGroup {
    char name[0x110];
} MedGroup;

/* An event of the map (0x55c bytes). */
typedef struct MedEvent {
    char name[0x55c];
} MedEvent;

/* An area of the map (0x138 bytes). */
typedef struct MedArea {
    char name[0x138];
} MedArea;

/* A map (0x1951ec8 bytes). */
typedef struct MedMap {
    char pad0[0x15c137c];
    int numObjs;                /* 0x15c137c */
    MedObj objs[1];             /* 0x15c1380 */
    char pad15c14fc[0x18b0500 - 0x15c14fc];
    int numSel;                 /* 0x18b0500 */
    int sel[1];                 /* 0x18b0504 */
    char pad18b0508[0x18b7d78 - 0x18b0508];
    MedWpList wplists[128];     /* 0x18b7d78: the waypoint lists */
    char pad18e8378[0x18e8874 - 0x18e8378];
    MedGroup groups[64];        /* 0x18e8874 */
    char pad18ecc74[0x18ecd88 - 0x18ecc74];
    MedEvent events[256];       /* 0x18ecd88 */
    char pad1942988[0x1946f0c - 0x1942988];
    MedArea areas[100];         /* 0x1946f0c */
    char pad194e8ec[0x194fa28 - 0x194e8ec];
    signed char winConds[8];    /* 0x194fa28: the win conditions (-1: none) */
    signed char loseConds[8];   /* 0x194fa30: the lose conditions (-1: none) */
    char pad194fa38[0x1951e98 - 0x194fa38];
    unsigned char winGoals;     /* 0x1951e98: the critical sub goals to win */
    unsigned char loseGoals;    /* 0x1951e99: the critical sub goals to lose */
    char pad1951e9a[0x1951ec8 - 0x1951e9a];
} MedMap;

/* A definition of an object (0x358 bytes). */
typedef struct MedDef {
    char name[0x358];
} MedDef;

extern int g_849833c;                   /* 0x849833c: the current map */
extern MedMap g_38a25a0[];              /* 0x38a25a0: the maps */
extern MedWnd g_8498380;                /* 0x8498380: the editor */
extern MedDef *g_8c082c0;               /* 0x8c082c0: the definitions of the objects */

char *med_444c60(char *section, char *key);     /* 0x444c60 (textbin.c): a text */
MedWnd *med_425ae0(void);                       /* 0x425ae0 (e07): the editor */

#endif
