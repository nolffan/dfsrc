/* medexport.c -- the export of the map marks (the objects that have a
 * mark flag) and of the tiles of a page.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x424810..0x424f73). The
 * functions 0x424f80..0x424fb0 can be in this file or in maptile.c.
 */

#include <stdlib.h>
#include <string.h>
#include "../dfbhd/nlib.h"

char *GetMed(void);                                      /* 0x425ae0: the state of the editor */
void MedBuildAreas(char *m);                                    /* 0x43d870 (e08) */
int SaveTileFile(void *mgr, char *name);                     /* 0x4258a0 (maptile.c) */
extern int g_849833c;                                        /* 0x849833c: the page of the map */

/* An object of the map (0x17c bytes). */
typedef struct MEDOBJ {
    int a;                              /* +0x00 */
    int b;                              /* +0x04 */
    int c;                              /* +0x08 */
    int d;                              /* +0x0c */
    int e;                              /* +0x10 */
    int flags;                          /* +0x14 */
    char name[0x164];                   /* +0x18 */
} MEDOBJ;

/* A placed object (0x138 bytes). */
typedef struct MEDREF {
    int used;                           /* +0x00 */
    int obj;                            /* +0x04 */
    int x;                              /* +0x08 */
    int unknown0c;
    int unknown10;
    int unknown14;
    int unknown18;
    int unknown1c;
    char unknown20[0x138 - 0x20];
} MEDREF;

/* A mark of the export (0x24 bytes). */
typedef struct MEDMARK {
    int f00;
    int f04;
    int f08;
    int f0c;
    int f10;
    int f14;
    int type;                           /* +0x18: 1..6 */
    int value;                          /* +0x1c */
    int value2;                         /* +0x20 */
} MEDMARK;

#define MED_OBJS(m)     ((MEDOBJ *)((m) + 0x15c1484))
#define MED_REFS(m)     ((MEDREF *)((m) + 0x1947014))
#define MED_NUMMARKS(m) (*(int *)((m) + 0x194fab8))
#define MED_MARKS(m)    ((MEDMARK *)((m) + 0x194fabc))

/* The names of the tile files of the pages. */
#define MED_TILEFILE(m, page) ((m) + 0x76cbac + (page) * 0x40)

/* 0x424810: makes the marks of the placed objects and writes them to
 * the open file. */
void ExportMarks(char *m)
{
    int flags;
    int a;
    int b;
    int c;
    int d;
    int e;
    int i;
    char name[12];

    MED_NUMMARKS(m) = 0;
    MedBuildAreas(m);
    for (i = 0; i < 100; i++) {
        if (!MED_REFS(m)[i].used)
            continue;
        flags = MED_OBJS(m)[MED_REFS(m)[i].obj].flags;
        if (!(flags & 0x7fffffff))
            continue;
        a = MED_OBJS(m)[MED_REFS(m)[i].obj].a;
        b = MED_OBJS(m)[MED_REFS(m)[i].obj].b;
        c = MED_OBJS(m)[MED_REFS(m)[i].obj].c;
        d = MED_OBJS(m)[MED_REFS(m)[i].obj].d;
        e = MED_OBJS(m)[MED_REFS(m)[i].obj].e;
        strcpy(name, MED_OBJS(m)[MED_REFS(m)[i].obj].name);
        if (flags & 2) {
            MED_MARKS(m)[MED_NUMMARKS(m)].f00 = MED_REFS(m)[i].x;
            MED_MARKS(m)[MED_NUMMARKS(m)].f04 = MED_REFS(m)[i].unknown14;
            MED_MARKS(m)[MED_NUMMARKS(m)].f08 = MED_REFS(m)[i].unknown1c;
            MED_MARKS(m)[MED_NUMMARKS(m)].f0c = MED_REFS(m)[i].unknown10;
            MED_MARKS(m)[MED_NUMMARKS(m)].f10 = MED_REFS(m)[i].unknown0c;
            MED_MARKS(m)[MED_NUMMARKS(m)].f14 = MED_REFS(m)[i].unknown18;
            if (abs(MED_MARKS(m)[MED_NUMMARKS(m)].f14 - MED_MARKS(m)[MED_NUMMARKS(m)].f08) < 0x8000) {
                MED_MARKS(m)[MED_NUMMARKS(m)].f08 = 0;
                MED_MARKS(m)[MED_NUMMARKS(m)].f14 = 0x40000000;
            }
            MED_MARKS(m)[MED_NUMMARKS(m)].type = 1;
            MED_MARKS(m)[MED_NUMMARKS(m)].value = a;
            MED_MARKS(m)[MED_NUMMARKS(m)].value2 = 0;
            MED_NUMMARKS(m)++;
        }
        if (MED_OBJS(m)[MED_REFS(m)[i].obj].flags & 4) {
            MED_MARKS(m)[MED_NUMMARKS(m)].f00 = MED_REFS(m)[i].x;
            MED_MARKS(m)[MED_NUMMARKS(m)].f04 = MED_REFS(m)[i].unknown14;
            MED_MARKS(m)[MED_NUMMARKS(m)].f08 = MED_REFS(m)[i].unknown1c;
            MED_MARKS(m)[MED_NUMMARKS(m)].f0c = MED_REFS(m)[i].unknown10;
            MED_MARKS(m)[MED_NUMMARKS(m)].f10 = MED_REFS(m)[i].unknown0c;
            MED_MARKS(m)[MED_NUMMARKS(m)].f14 = MED_REFS(m)[i].unknown18;
            if (abs(MED_MARKS(m)[MED_NUMMARKS(m)].f14 - MED_MARKS(m)[MED_NUMMARKS(m)].f08) < 0x8000) {
                MED_MARKS(m)[MED_NUMMARKS(m)].f08 = 0;
                MED_MARKS(m)[MED_NUMMARKS(m)].f14 = 0x40000000;
            }
            MED_MARKS(m)[MED_NUMMARKS(m)].type = 2;
            MED_MARKS(m)[MED_NUMMARKS(m)].value = b;
            MED_MARKS(m)[MED_NUMMARKS(m)].value2 = 0;
            MED_NUMMARKS(m)++;
        }
        if (MED_OBJS(m)[MED_REFS(m)[i].obj].flags & 0x20) {
            MED_MARKS(m)[MED_NUMMARKS(m)].f00 = MED_REFS(m)[i].x;
            MED_MARKS(m)[MED_NUMMARKS(m)].f04 = MED_REFS(m)[i].unknown14;
            MED_MARKS(m)[MED_NUMMARKS(m)].f08 = MED_REFS(m)[i].unknown1c;
            MED_MARKS(m)[MED_NUMMARKS(m)].f0c = MED_REFS(m)[i].unknown10;
            MED_MARKS(m)[MED_NUMMARKS(m)].f10 = MED_REFS(m)[i].unknown0c;
            MED_MARKS(m)[MED_NUMMARKS(m)].f14 = MED_REFS(m)[i].unknown18;
            if (abs(MED_MARKS(m)[MED_NUMMARKS(m)].f14 - MED_MARKS(m)[MED_NUMMARKS(m)].f08) < 0x8000) {
                MED_MARKS(m)[MED_NUMMARKS(m)].f08 = 0;
                MED_MARKS(m)[MED_NUMMARKS(m)].f14 = 0x40000000;
            }
            MED_MARKS(m)[MED_NUMMARKS(m)].type = 5;
            if (c > 255)
                c = 255;
            else if (c < 0)
                c = 0;
            MED_MARKS(m)[MED_NUMMARKS(m)].value = c;
            MED_MARKS(m)[MED_NUMMARKS(m)].value2 = 0;
            MED_NUMMARKS(m)++;
        }
        if (MED_OBJS(m)[MED_REFS(m)[i].obj].flags & 0x10) {
            MED_MARKS(m)[MED_NUMMARKS(m)].f00 = MED_REFS(m)[i].x;
            MED_MARKS(m)[MED_NUMMARKS(m)].f04 = MED_REFS(m)[i].unknown14;
            MED_MARKS(m)[MED_NUMMARKS(m)].f08 = MED_REFS(m)[i].unknown1c;
            MED_MARKS(m)[MED_NUMMARKS(m)].f0c = MED_REFS(m)[i].unknown10;
            MED_MARKS(m)[MED_NUMMARKS(m)].f10 = MED_REFS(m)[i].unknown0c;
            MED_MARKS(m)[MED_NUMMARKS(m)].f14 = MED_REFS(m)[i].unknown18;
            if (abs(MED_MARKS(m)[MED_NUMMARKS(m)].f14 - MED_MARKS(m)[MED_NUMMARKS(m)].f08) < 0x8000) {
                MED_MARKS(m)[MED_NUMMARKS(m)].f08 = 0;
                MED_MARKS(m)[MED_NUMMARKS(m)].f14 = 0x40000000;
            }
            MED_MARKS(m)[MED_NUMMARKS(m)].type = 4;
            if (d > 255)
                d = 255;
            else if (d < 0)
                d = 0;
            MED_MARKS(m)[MED_NUMMARKS(m)].value = d;
            MED_MARKS(m)[MED_NUMMARKS(m)].value2 = 0;
            MED_NUMMARKS(m)++;
        }
        if ((MED_OBJS(m)[MED_REFS(m)[i].obj].flags & 8) && name[0]) {
            MED_MARKS(m)[MED_NUMMARKS(m)].f00 = MED_REFS(m)[i].x;
            MED_MARKS(m)[MED_NUMMARKS(m)].f04 = MED_REFS(m)[i].unknown14;
            MED_MARKS(m)[MED_NUMMARKS(m)].f08 = MED_REFS(m)[i].unknown1c;
            MED_MARKS(m)[MED_NUMMARKS(m)].f0c = MED_REFS(m)[i].unknown10;
            MED_MARKS(m)[MED_NUMMARKS(m)].f10 = MED_REFS(m)[i].unknown0c;
            MED_MARKS(m)[MED_NUMMARKS(m)].f14 = MED_REFS(m)[i].unknown18;
            if (abs(MED_MARKS(m)[MED_NUMMARKS(m)].f14 - MED_MARKS(m)[MED_NUMMARKS(m)].f08) < 0x8000) {
                MED_MARKS(m)[MED_NUMMARKS(m)].f08 = 0;
                MED_MARKS(m)[MED_NUMMARKS(m)].f14 = 0x40000000;
            }
            MED_MARKS(m)[MED_NUMMARKS(m)].type = 3;
            MED_MARKS(m)[MED_NUMMARKS(m)].value = (((((name[3] << 8) + name[2]) << 8) + name[1]) << 8) + name[0];
            MED_MARKS(m)[MED_NUMMARKS(m)].value2 = (((((name[7] << 8) + name[6]) << 8) + name[5]) << 8) + name[4];
            MED_NUMMARKS(m)++;
        }
        if (MED_OBJS(m)[MED_REFS(m)[i].obj].flags & 0x40) {
            MED_MARKS(m)[MED_NUMMARKS(m)].f00 = MED_REFS(m)[i].x;
            MED_MARKS(m)[MED_NUMMARKS(m)].f04 = MED_REFS(m)[i].unknown14;
            MED_MARKS(m)[MED_NUMMARKS(m)].f08 = MED_REFS(m)[i].unknown1c;
            MED_MARKS(m)[MED_NUMMARKS(m)].f0c = MED_REFS(m)[i].unknown10;
            MED_MARKS(m)[MED_NUMMARKS(m)].f10 = MED_REFS(m)[i].unknown0c;
            MED_MARKS(m)[MED_NUMMARKS(m)].f14 = MED_REFS(m)[i].unknown18;
            if (abs(MED_MARKS(m)[MED_NUMMARKS(m)].f14 - MED_MARKS(m)[MED_NUMMARKS(m)].f08) < 0x8000) {
                MED_MARKS(m)[MED_NUMMARKS(m)].f08 = 0;
                MED_MARKS(m)[MED_NUMMARKS(m)].f14 = 0x40000000;
            }
            MED_MARKS(m)[MED_NUMMARKS(m)].type = 6;
            if (e > 255)
                e = 255;
            else if (e < 0)
                e = 0;
            MED_MARKS(m)[MED_NUMMARKS(m)].value = e;
            MED_MARKS(m)[MED_NUMMARKS(m)].value2 = 0;
            MED_NUMMARKS(m)++;
        }
    }
    file_Write(&MED_NUMMARKS(m), 4);
    for (i = 0; i < MED_NUMMARKS(m); i++)
        file_Write(&MED_MARKS(m)[i], sizeof(MEDMARK));
}

/* 0x424f50: writes the tiles to the tile file of the page. */
int SavePageTiles(void *mgr)
{
    return SaveTileFile(mgr, MED_TILEFILE(GetMed(), g_849833c));
}

/*
 * The wrappers of the map functions of mapview.c (e05). They follow
 * SavePageTiles and come before maptile.c (0x424fd0), so they are written
 * here. Other files call them: MapPicture, GroundHeight (the height of the
 * ground), MapCursor.
 */
void DrawMapPicture(void *map);                     // 0x420d00 (mapview.c, not written)
int GetTerrainHeight(void *map, int x, int y);  // 0x421130 (mapview.c)
int GetMapCursor(void *a, void *b);             // 0x421300 (mapview.c)

/* 0x424f80 */
void MapPicture(void *map)
{
    DrawMapPicture(map);
}

/* 0x424f90 */
int GroundHeight(void *map, int x, int y)
{
    return GetTerrainHeight(map, x, y);
}

/* 0x424fb0 */
int MapCursor(void *a, void *b)
{
    return GetMapCursor(a, b);
}
