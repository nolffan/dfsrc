/* terrdef.c -- the terrain definition of the editor (the .trn file of a
 * map): the names of the maps and the textures, the sky, the water, the
 * fog, the terrain types and the sectors of the polygon terrain.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x4453d0..0x446545). The name
 * of the file is ours.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "../dfbhd/nlib.h"

/* A parsed script line (tokfile.c). */
typedef struct TOKENS {
    int count;
    char *token[30];
} TOKENS;
typedef int (*PARSEFN)(TOKENS *tokens, int line);

void SetExtension(char *name, char *ext);                   /* 0x444f70 (tokfile.c) */
int ParseFile(char *file, PARSEFN fn, int magic);           /* 0x444ff0 (tokfile.c) */

/* The kinds of the ground of a terrain type. */
#define GROUND_DIRT 1
#define GROUND_GRASS 2
#define GROUND_SNOW 3
#define GROUND_CEMENT 4
#define GROUND_SAND 5
#define GROUND_PACKED_DIRT 6

/* A terrain type: a color and the kind of the ground. */
typedef struct TERRTYPE {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char ground;
} TERRTYPE;

/* A terrain definition (0xe48 bytes). */
typedef struct TERRDEF {
    TERRTYPE types[100];                /* +0x000 */
    char name[0x50];                    /* +0x190 */
    char creator[0x24];                 /* +0x1e0 */
    char colormap[16];                  /* +0x204 */
    char elevmap[16];                   /* +0x214 */
    char detailmap[16];                 /* +0x224 */
    char detailcolor[16];               /* +0x234 */
    char detailelev[16];                /* +0x244 */
    char detailshade[16];               /* +0x254 */
    char chardata[16];                  /* +0x264 */
    char skymap[16];                    /* +0x274 */
    char skypalette[16];                /* +0x284 */
    char watermap[16];                  /* +0x294 */
    char waterpalette[16];              /* +0x2a4 */
    char moonsun[16];                   /* +0x2b4 */
    char starfield[16];                 /* +0x2c4 */
    int camouflage;                     /* +0x2d4, 0 green, 1 brown, 2 white */
    int skyheight;                      /* +0x2d8 */
    int sunslope;                       /* +0x2dc */
    int waterheight;                    /* +0x2e0 */
    int wateropacity;                   /* +0x2e4, 16.16 */
    int filter[3];                      /* +0x2e8 */
    int saturation;                     /* +0x2f4 */
    int gamma;                          /* +0x2f8 */
    int horizon;                        /* +0x2fc, 16.16 */
    int turbidity[3];                   /* +0x300 */
    int unknown30c[2];
    int ntypes;                         /* +0x314 */
    int scalebits;                      /* +0x318 */
    int fogcolor;                       /* +0x31c */
    int foglevel;                       /* +0x320 */
    char unknown324[0x400];
    char polydata[0x100];               /* +0x724 */
    char tilestrip[0x100];              /* +0x824 */
    char tileinfo[0x100];               /* +0x924 */
    int scale;                          /* +0xa24 */
    int wrapx;                          /* +0xa28 */
    int wrapy;                          /* +0xa2c */
    int shiftx;                         /* +0xa30 */
    int shifty;                         /* +0xa34 */
    int sectors[16][16];                /* +0xa38 */
    int originx;                        /* +0xe38 */
    int originy;                        /* +0xe3c */
    int sectorcount;                    /* +0xe40, the sectors of a line */
    int nsectors;                       /* +0xe44, the lines of sectors */
} TERRDEF;

TERRDEF *g_TerrDef;                                         /* 0x5fd864 */

/* 0x4453d0: a line of the terrain definition (the ParseFile function of
 * LoadTerrDef). */
int TerrDefLine(TOKENS *t, int line)
{
    int i;
    TERRTYPE *type;

    if (!t)
        return 0;
    if (!_stricmp(t->token[0], "terrain_name")) {
        strcpy(g_TerrDef->name, t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "terrain_creator")) {
        strcpy(g_TerrDef->creator, t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "saturation")) {
        g_TerrDef->saturation = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "gamma")) {
        g_TerrDef->gamma = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "sun_slope")) {
        g_TerrDef->sunslope = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "sky_height")) {
        g_TerrDef->skyheight = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "water_height")) {
        g_TerrDef->waterheight = atoi(t->token[1]) << 15;
        return 0;
    }
    if (!_stricmp(t->token[0], "water_opacity")) {
        g_TerrDef->wateropacity = (int)(atof(t->token[1]) * 65536.0);
        return 0;
    }
    if (!_stricmp(t->token[0], "color_map")) {
        strcpy(g_TerrDef->colormap, t->token[1]);
        if (!strstr(g_TerrDef->colormap, "."))
            SetExtension(g_TerrDef->colormap, "tga");
        return 0;
    }
    if (!_stricmp(t->token[0], "elev_map")) {
        strcpy(g_TerrDef->elevmap, t->token[1]);
        if (!strstr(g_TerrDef->elevmap, "."))
            SetExtension(g_TerrDef->elevmap, "pcx");
        return 0;
    }
    if (!_stricmp(t->token[0], "detail_map")) {
        strcpy(g_TerrDef->detailmap, t->token[1]);
        if (!strstr(g_TerrDef->detailmap, "."))
            SetExtension(g_TerrDef->detailmap, "pcx");
        return 0;
    }
    if (!_stricmp(t->token[0], "detail_color")) {
        strcpy(g_TerrDef->detailcolor, t->token[1]);
        if (!strstr(g_TerrDef->detailcolor, "."))
            SetExtension(g_TerrDef->detailcolor, "tga");
        return 0;
    }
    if (!_stricmp(t->token[0], "char_data")) {
        strcpy(g_TerrDef->chardata, t->token[1]);
        if (!strstr(g_TerrDef->chardata, "."))
            SetExtension(g_TerrDef->chardata, "txt");
        return 0;
    }
    if (!_stricmp(t->token[0], "detail_elev")) {
        strcpy(g_TerrDef->detailelev, t->token[1]);
        if (!strstr(g_TerrDef->detailelev, "."))
            SetExtension(g_TerrDef->detailelev, "pcx");
        return 0;
    }
    if (!_stricmp(t->token[0], "detail_shade")) {
        strcpy(g_TerrDef->detailshade, t->token[1]);
        if (!strstr(g_TerrDef->detailshade, "."))
            SetExtension(g_TerrDef->detailshade, "pcx");
        return 0;
    }
    if (!_stricmp(t->token[0], "sky_map")) {
        strcpy(g_TerrDef->skymap, t->token[1]);
        if (!strstr(g_TerrDef->skymap, "."))
            SetExtension(g_TerrDef->skymap, "pcx");
        return 0;
    }
    if (!_stricmp(t->token[0], "sky_palette")) {
        strcpy(g_TerrDef->skypalette, t->token[1]);
        if (!strstr(g_TerrDef->skypalette, "."))
            SetExtension(g_TerrDef->skypalette, "pcx");
        return 0;
    }
    if (!_stricmp(t->token[0], "water_map")) {
        strcpy(g_TerrDef->watermap, t->token[1]);
        if (!strstr(g_TerrDef->watermap, "."))
            SetExtension(g_TerrDef->watermap, "pcx");
        return 0;
    }
    if (!_stricmp(t->token[0], "water_palette")) {
        strcpy(g_TerrDef->waterpalette, t->token[1]);
        if (!strstr(g_TerrDef->waterpalette, "."))
            SetExtension(g_TerrDef->waterpalette, "pcx");
        return 0;
    }
    if (!_stricmp(t->token[0], "moon_sun_object")) {
        strcpy(g_TerrDef->moonsun, t->token[1]);
        if (!strstr(g_TerrDef->moonsun, "."))
            SetExtension(g_TerrDef->moonsun, "3do");
        return 0;
    }
    if (!_stricmp(t->token[0], "star_field")) {
        strcpy(g_TerrDef->starfield, t->token[1]);
        if (!strstr(g_TerrDef->starfield, "."))
            SetExtension(g_TerrDef->starfield, "sky");
        return 0;
    }
    if (!_stricmp(t->token[0], "camouflage")) {
        if (!_stricmp(t->token[1], "green"))
            g_TerrDef->camouflage = 0;
        else if (!_stricmp(t->token[1], "brown"))
            g_TerrDef->camouflage = 1;
        else if (!_stricmp(t->token[1], "white"))
            g_TerrDef->camouflage = 2;
        return 0;
    }
    if (!_stricmp(t->token[0], "filter")) {
        g_TerrDef->filter[0] = atoi(t->token[1]);
        g_TerrDef->filter[1] = atoi(t->token[2]);
        g_TerrDef->filter[2] = atoi(t->token[3]);
        return 0;
    }
    if (!_stricmp(t->token[0], "fog_level")) {
        g_TerrDef->foglevel = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "fog_color")) {
        g_TerrDef->fogcolor = atoi(t->token[1]) << 16;
        g_TerrDef->fogcolor += atoi(t->token[2]) << 8;
        g_TerrDef->fogcolor += atoi(t->token[3]);
        return 0;
    }
    if (!_stricmp(t->token[0], "turbidity")) {
        g_TerrDef->turbidity[0] = (int)atof(t->token[1]);
        g_TerrDef->turbidity[1] = atoi(t->token[2]);
        g_TerrDef->turbidity[2] = atoi(t->token[3]);
        return 0;
    }
    if (!_stricmp(t->token[0], "horizon")) {
        g_TerrDef->horizon = (int)(atof(t->token[1]) * 65536.0);
        return 0;
    }
    if (!_stricmp(t->token[0], "type")) {
        if (t->count != 5)
            return 0;
        type = &g_TerrDef->types[g_TerrDef->ntypes];
        type->r = atoi(t->token[1]);
        type->g = atoi(t->token[2]);
        type->b = atoi(t->token[3]);
        if (!_stricmp(t->token[4], "dirt"))
            type->ground = GROUND_DIRT;
        else if (!_stricmp(t->token[4], "grass"))
            type->ground = GROUND_GRASS;
        else if (!_stricmp(t->token[4], "snow"))
            type->ground = GROUND_SNOW;
        else if (!_stricmp(t->token[4], "cement"))
            type->ground = GROUND_CEMENT;
        else if (!_stricmp(t->token[4], "sand"))
            type->ground = GROUND_SAND;
        else if (!_stricmp(t->token[4], "packed_dirt"))
            type->ground = GROUND_PACKED_DIRT;
        if (g_TerrDef->ntypes < 100)
            g_TerrDef->ntypes++;
        return 0;
    }
    if (!_stricmp(t->token[0], "scale_bits")) {
        g_TerrDef->scalebits = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "polytrn_colormap")) {
        strcpy(g_TerrDef->colormap, t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "polytrn_detailmap")) {
        strcpy(g_TerrDef->detailmap, t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "polytrn_depthmap")) {
        strcpy(g_TerrDef->elevmap, t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "polytrn_polydata")) {
        strcpy(g_TerrDef->polydata, t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "polytrn_tilestrip")) {
        strcpy(g_TerrDef->tilestrip, t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "polytrn_tileinfo")) {
        strcpy(g_TerrDef->tileinfo, t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "polytrn_wrapx")) {
        g_TerrDef->wrapx = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "polytrn_wrapy")) {
        g_TerrDef->wrapy = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "polytrn_scale")) {
        g_TerrDef->scale = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "polytrn_sectorcount")) {
        g_TerrDef->sectorcount = atoi(t->token[1]);
        if (g_TerrDef->sectorcount > 16)
            g_TerrDef->sectorcount = 16;
        return 0;
    }
    if (!_stricmp(t->token[0], "polytrn_sectors")) {
        if (g_TerrDef->nsectors >= 16)
            return 0;
        for (i = 0; i < g_TerrDef->sectorcount; i++)
            g_TerrDef->sectors[g_TerrDef->nsectors][i] = atoi(t->token[i + 1]);
        g_TerrDef->nsectors++;
        return 0;
    }
    if (!_stricmp(t->token[0], "polytrn_origin")) {
        g_TerrDef->originx = atoi(t->token[1]);
        g_TerrDef->originy = atoi(t->token[2]);
        return 0;
    }
    return 0;
}

/* 0x4462e0: fills the sectors after the last line and the last column of
 * the file: a copy of the first ones (wrap) or of the last one. */
int ShiftSectors(TERRDEF *d)
{
    int i, j;

    if (d->wrapx) {
        for (j = 0; j < d->nsectors; j++)
            for (i = d->sectorcount; i < 16; i++)
                d->sectors[j][i] = d->sectors[j][i - d->sectorcount];
    } else {
        for (j = 0; j < d->nsectors; j++)
            for (i = d->sectorcount; i < 16; i++)
                d->sectors[j][i] = d->sectors[j][i - 1];
    }
    if (d->wrapy) {
        for (j = d->nsectors; j < 16; j++)
            for (i = 0; i < 16; i++)
                d->sectors[j][i] = d->sectors[j - d->nsectors][i];
    } else {
        for (j = d->nsectors; j < 16; j++)
            for (i = 0; i < 16; i++)
                d->sectors[j][i] = d->sectors[j - 1][i];
    }
    if (d->wrapx)
        d->shiftx = 0;
    else
        d->shiftx = -16;
    if (d->wrapy)
        d->shifty = 0;
    else
        d->shifty = -16;
    return 0;
}

/* 0x446450: reads the terrain definition (the .trn file) of file into d.
 * Returns 1 when it cannot. */
int LoadTerrDef(char *file, TERRDEF *d)
{
    char name[0x50];

    if (d) {
        g_TerrDef = d;
        strcpy(name, file);
        SetExtension(name, "trn");
        memset(d, 0, sizeof(TERRDEF));
        d->skyheight = 0x4d4;
        d->sunslope = 0x3c;
        d->horizon = 0x10000;
        d->turbidity[0] = 0x17;
        d->turbidity[1] = 8;
        d->turbidity[2] = 4;
        d->fogcolor = 0xc0c0c0c0;
        d->scale = 0x80;
        if (file_ExistsEx(name) && !ParseFile(name, TerrDefLine, 0)) {
            if (d->sectorcount)
                ShiftSectors(d);
            return 0;
        }
    }
    return 1;
}
