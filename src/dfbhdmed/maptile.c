/* maptile.c -- the tile manager of the editor: the tile images (64 x 64
 * parts of an image file) and the tiles that the map has (a position, an
 * image, a rotation and a layer each).
 * Reconstructed for dfsrc from dfbhdmed.exe (0x424fd0..0x425ad9). The
 * functions 0x424f80..0x424fb0 (calls to the image functions of e05) are
 * in this file too; they are identical already (shared copies).
 */

#include <stdio.h>
#include <string.h>
#include "../dfbhd/nlib.h"

char *med_444c60(char *label, char *name);                   /* 0x444c60: a text of the text resource */
char *med_425ae0(void);                                      /* 0x425ae0: the state of the editor */

/* The main window in the state of the editor. */
#define MED_HWND(m) (*(HWND *)((m) + 0x20))

/* An image file in memory (0x2c bytes). */
typedef struct IMAGE {
    int unknown00[8];
    short width;                        /* +0x20 */
    short height;                       /* +0x22 */
    int unknown24;
    int *bits;                          /* +0x28 */
} IMAGE;

void med_41fe50(IMAGE *img);                                 /* 0x41fe50 (e05): frees an image */
int med_420390(IMAGE *img, char *name);                      /* 0x420390 (e05): loads an image, 0 if it is loaded */
void med_420bc0(IMAGE *img);                                 /* 0x420bc0 (e05): clears an image */
void med_41fe70(IMAGE *img, void *dst, int x, int y);        /* 0x41fe70 (e05): draws an image */
void med_4309d0(IMAGE *img, void *dst, int x, int y, int a4, int a5); /* 0x4309d0 (e07): draws an image turned */
void SetExtension(char *name, char *ext);                    /* 0x444f70 */

#define TILE_SIZE 64
#define MAX_TILES 0x1800

/* A tile image (0x10 bytes). */
typedef struct TILEIMAGE {
    int *bits;                          /* +0x00 */
    int width;                          /* +0x04 */
    int height;                         /* +0x08 */
    struct TILEIMAGE *next;             /* +0x0c */
} TILEIMAGE;

/* A tile of the map (12 bytes). */
typedef struct MAPTILE {
    int x;                              /* +0x00 */
    int y;                              /* +0x04 */
    unsigned char image;                /* +0x08 */
    unsigned char rotation;             /* +0x09: 0..7 */
    unsigned short layer;               /* +0x0a */
} MAPTILE;

/* The tile manager (0x1200c bytes). */
typedef struct TILEMGR {
    int numimages;                      /* +0x00 */
    int numtiles;                       /* +0x04 */
    TILEIMAGE *images;                  /* +0x08, the last first */
    MAPTILE tiles[MAX_TILES];           /* +0x0c */
} TILEMGR;

/* The header of the tiles in a mission file (16 bytes). */
typedef struct TILEHDR {
    int magic;                          /* "0lit" */
    int count;
    int size;
    int unknown0c;
} TILEHDR;

MAPTILE *GetMapTile(TILEMGR *mgr, int i);
int SaveTileFile(TILEMGR *mgr, char *name);

/* 0x424fd0 */
void ClearTileRotation(MAPTILE *tile)
{
    if (tile)
        tile->rotation = 0;
}

/* 0x424fe0 */
void FlipTileX(MAPTILE *tile)
{
    if (tile)
        tile->rotation ^= 1;
}

/* 0x424ff0 */
void FlipTileY(MAPTILE *tile)
{
    if (tile)
        tile->rotation ^= 2;
}

/* 0x425000: turns a tile by 90 degrees. */
void TurnTileLeft(MAPTILE *tile)
{
    if (!tile)
        return;
    switch (tile->rotation) {
    case 0:
        tile->rotation = 7;
        break;
    case 7:
        tile->rotation = 3;
        break;
    case 3:
        tile->rotation = 4;
        break;
    case 4:
        tile->rotation = 0;
        break;
    case 1:
        tile->rotation = 5;
        break;
    case 5:
        tile->rotation = 2;
        break;
    case 2:
        tile->rotation = 6;
        break;
    case 6:
        tile->rotation = 1;
        break;
    }
}

/* 0x425070: turns a tile by 90 degrees the other way. */
void TurnTileRight(MAPTILE *tile)
{
    if (!tile)
        return;
    switch (tile->rotation) {
    case 0:
        tile->rotation = 4;
        break;
    case 7:
        tile->rotation = 0;
        break;
    case 3:
        tile->rotation = 7;
        break;
    case 4:
        tile->rotation = 3;
        break;
    case 1:
        tile->rotation = 6;
        break;
    case 6:
        tile->rotation = 2;
        break;
    case 2:
        tile->rotation = 5;
        break;
    case 5:
        tile->rotation = 1;
        break;
    }
}

/* 0x4250e0: a new tile manager with the tile images of an image file. */
TILEMGR *LoadTileImages(char *name)
{
    IMAGE img;
    TILEMGR *mgr;
    TILEIMAGE *t;
    int x;
    int y;
    int i;
    int j;
    int n;

    med_420bc0(&img);
    if (med_420390(&img, name)) {
        MessageBoxA(MED_HWND(med_425ae0()), med_444c60("Dialog Message", "CANTFINDFILE"), name, 0);
        return 0;
    }
    mgr = (TILEMGR *)fmem_AllocNamed(sizeof(TILEMGR), 0x10, 0, "tile manager");
    if (mgr) {
        mgr->numimages = 0;
        mgr->numtiles = 0;
        mgr->images = 0;
        for (y = 0; y < img.height; y += TILE_SIZE) {
            for (x = 0; x < img.width; x += TILE_SIZE) {
                t = (TILEIMAGE *)fmem_AllocNamed(sizeof(TILEIMAGE), 0x10, 0, "tile image");
                t->width = TILE_SIZE;
                t->height = TILE_SIZE;
                t->bits = (int *)fmem_AllocNamed(TILE_SIZE * TILE_SIZE * 4, 0x20, 0, "tile image bits");
                t->next = 0;
                n = 0;
                for (j = 0; j < t->height; j++) {
                    for (i = 0; i < t->width; i++)
                        t->bits[n++] = img.bits[(j + y) * img.width + i + x];
                }
                if (mgr->images)
                    t->next = mgr->images;
                mgr->numimages++;
                mgr->images = t;
            }
        }
    }
    med_41fe50(&img);
    return mgr;
}

/* 0x425270: loads the tile images of an image file again. */
int ReloadTileImages(TILEMGR *mgr, char *name)
{
    IMAGE img;
    TILEIMAGE *t;
    int x;
    int y;
    int i;
    int j;
    int n;

    med_420bc0(&img);
    if (med_420390(&img, name)) {
        MessageBoxA(MED_HWND(med_425ae0()), med_444c60("Dialog Message", "CANTFINDFILE"), name, 0);
        return 0;
    }
    if (mgr) {
        while ((t = mgr->images) != 0) {
            mgr->images = t->next;
            if (t->bits)
                fmem_Free(t->bits);
            fmem_Free(t);
        }
        mgr->numimages = 0;
        mgr->images = 0;
        for (y = 0; y < img.height; y += TILE_SIZE) {
            for (x = 0; x < img.width; x += TILE_SIZE) {
                t = (TILEIMAGE *)fmem_AllocNamed(sizeof(TILEIMAGE), 0x10, 0, "tile image");
                t->width = TILE_SIZE;
                t->height = TILE_SIZE;
                t->bits = (int *)fmem_AllocNamed(TILE_SIZE * TILE_SIZE * 4, 0x20, 0, "tile image bits");
                t->next = 0;
                n = 0;
                for (j = 0; j < t->height; j++) {
                    for (i = 0; i < t->width; i++)
                        t->bits[n++] = img.bits[(j + y) * img.width + i + x];
                }
                if (mgr->images)
                    t->next = mgr->images;
                mgr->numimages++;
                mgr->images = t;
            }
        }
    }
    med_41fe50(&img);
    return 1;
}

/* 0x425420: frees a tile manager and its images. */
void FreeTileMgr(TILEMGR *mgr)
{
    TILEIMAGE *t;

    if (!mgr)
        return;
    while ((t = mgr->images) != 0) {
        mgr->images = t->next;
        if (t->bits)
            fmem_Free(t->bits);
        fmem_Free(t);
    }
    fmem_Free(mgr);
}

/* 0x425470 */
void ClearMapTiles(TILEMGR *mgr)
{
    if (mgr)
        mgr->numtiles = 0;
}

/* 0x425480: the tiles for a mission file, by layer, with the header;
 * returns the size. The rotations 4 and 7 are exchanged in the file. */
int SaveMapTiles(TILEMGR *mgr, TILEHDR **out)
{
    TILEHDR *hdr;
    MAPTILE *tile;
    MAPTILE *dst;
    int size;
    int layer;
    int i;

    size = mgr->numtiles * sizeof(MAPTILE) + sizeof(TILEHDR);
    if (mgr) {
        hdr = (TILEHDR *)fmem_AllocNamed(size, 0x10, 0, "maptile.c ln:289");
        *out = hdr;
        if (hdr) {
            for (i = 0; i < mgr->numtiles; i++) {
                tile = GetMapTile(mgr, i);
                if (tile->rotation == 4)
                    tile->rotation = 7;
                else if (tile->rotation == 7)
                    tile->rotation = 4;
            }
            (*out)->magic = 0x74696c30;
            (*out)->count = mgr->numtiles;
            (*out)->size = size;
            (*out)->unknown0c = 0;
            dst = (MAPTILE *)(*out + 1);
            for (layer = 0; layer < 32; layer++) {
                for (i = 0; i < mgr->numtiles; i++) {
                    tile = GetMapTile(mgr, i);
                    if (tile->layer == layer) {
                        *dst = *tile;
                        dst->x -= 0x80000;
                        dst->y += 0x80000;
                        dst++;
                    }
                }
            }
            for (i = 0; i < mgr->numtiles; i++) {
                tile = GetMapTile(mgr, i);
                if (tile->rotation == 4)
                    tile->rotation = 7;
                else if (tile->rotation == 7)
                    tile->rotation = 4;
            }
            return size;
        }
    }
    return 0;
}

/* 0x4255f0: adds a tile; returns -1 when the image is not valid. */
int AddMapTile(TILEMGR *mgr, int image, int x, int y, unsigned char rotation, unsigned short layer)
{
    if (mgr) {
        if (mgr->numtiles > MAX_TILES)
            MessageBoxA(0, "!You've reached the maximum number of tiles that may be placed down.  You cannot place any more tiles.", "WARNING!", 0);
        if (image >= 0) {
            mgr->tiles[mgr->numtiles].image = (unsigned char)image;
            mgr->tiles[mgr->numtiles].x = x;
            mgr->tiles[mgr->numtiles].y = y;
            mgr->tiles[mgr->numtiles].rotation = rotation;
            mgr->tiles[mgr->numtiles].layer = layer;
            return mgr->numtiles++;
        }
    }
    return -1;
}

/* 0x425680: removes the tile i. */
int DeleteMapTile(TILEMGR *mgr, int i)
{
    int j;

    if (mgr && i >= 0 && i < MAX_TILES) {
        for (j = i; j < mgr->numtiles; j++)
            mgr->tiles[j] = mgr->tiles[j + 1];
        mgr->numtiles--;
        return 1;
    }
    return 0;
}

/* 0x4256e0: moves the tile i. */
void SetMapTile(TILEMGR *mgr, int i, int x, int y, int rotation, int layer)
{
    if (mgr && i >= 0 && i < MAX_TILES) {
        mgr->tiles[i].x = x;
        mgr->tiles[i].y = y;
        mgr->tiles[i].rotation = (unsigned char)rotation;
        mgr->tiles[i].layer = (unsigned short)layer;
    }
}

/* 0x425730 */
MAPTILE *GetMapTile(TILEMGR *mgr, int i)
{
    if (mgr && i >= 0 && i < MAX_TILES)
        return &mgr->tiles[i];
    return 0;
}

/* 0x425760: the tile image number i. */
TILEIMAGE *GetTileImage(TILEMGR *mgr, int i)
{
    TILEIMAGE *t;
    int n;

    if (mgr && i >= 0) {
        n = mgr->numimages;
        for (t = mgr->images; t; t = t->next) {
            n--;
            if (n == i)
                return t;
        }
    }
    return 0;
}

/* 0x425790: always gives 0. The test of its two arguments stays, but
 * the body is empty (the code of the test is in the retail image). */
int med_425790(void *p, int i)
{
    if (p && i)
        return 0;
    return 0;
}

/* 0x4257a0: draws the tile image number i (med_41fe70 of e05). */
void DrawTileImage(void *dst, TILEMGR *mgr, int i, int x, int y)
{
    IMAGE img;
    TILEIMAGE *t;

    t = GetTileImage(mgr, i);
    if (t) {
        med_420bc0(&img);
        img.bits = t->bits;
        img.width = (short)t->width;
        img.height = (short)t->height;
        med_41fe70(&img, dst, x, y);
    }
}

/* 0x425820: draws the tile image number i with a rotation (med_4309d0
 * of e07). */
void DrawTileImageEx(void *dst, TILEMGR *mgr, int i, int x, int y, int rotation, int a6)
{
    IMAGE img;
    TILEIMAGE *t;

    t = GetTileImage(mgr, i);
    if (t) {
        med_420bc0(&img);
        img.bits = t->bits;
        img.width = (short)t->width;
        img.height = (short)t->height;
        med_4309d0(&img, dst, x, y, rotation, a6);
    }
}

/* 0x4258a0: writes the tiles to the file name.til.
 * near: retail has a third epilogue (pop esi, pop edi, xor eax) for the
 * empty path and the fopen failure; ours goes to the epilogue of
 * "return ok". When the source has "return 0" for these failures, ours
 * pushes esi at the start (retail pushes it after the first tests).
 * Tried: early returns, nested blocks, the tests in one condition,
 * "else return 0", and block-scope locals. */
int SaveTileFile(TILEMGR *mgr, char *name)
{
    TILEHDR *hdr;
    char path[0x100];
    FILE *f;
    int size;
    int ok;

    if (!mgr || !mgr->numtiles || !name || !*name)
        return 0;
    strcpy(path, name);
    SetExtension(path, "til");
    hdr = 0;
    ok = 0;
    if (path[0]) {
        f = fopen(path, "wb");
        if (f) {
            size = SaveMapTiles(mgr, &hdr);
            if (size && hdr) {
                fwrite(hdr, size, 1, f);
                ok = 1;
            }
            fclose(f);
        }
    }
    return ok;
}

/* 0x425990: reads the tiles of a .til file and adds them. */
int LoadTileFile(TILEMGR *mgr, char *name)
{
    FILE *f;
    TILEHDR hdr;
    MAPTILE tile;
    int i;

    if (!mgr || !*name)
        return 0;
    f = fopen(name, "rb");
    if (!f)
        return 0;
    fread(&hdr, sizeof(hdr), 1, f);
    for (i = 0; i < hdr.count; i++) {
        fread(&tile, sizeof(tile), 1, f);
        if (tile.rotation == 4)
            tile.rotation = 7;
        else if (tile.rotation == 7)
            tile.rotation = 4;
        AddMapTile(mgr, tile.image, tile.x + 0x80000, tile.y - 0x80000, tile.rotation, tile.layer);
    }
    fclose(f);
    return 1;
}
