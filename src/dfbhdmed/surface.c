/* surface.c -- a drawing surface of the mission editor: its bits, the
 * addresses of its rows (of two buffers) and its clip rectangle.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x444900..0x444a4a). */

#include <string.h>

#define SURF_MAXROWS 0x800

/* The description of the memory of a surface. */
typedef struct SURFINFO {
    int width;                                  /* +0x00 */
    int height;                                 /* +0x04 */
    int pitch;                                  /* +0x08, 0: width * 32 */
    char *bits;                                 /* +0x0c */
    char *bits2;                                /* +0x10, the second buffer */
} SURFINFO;

/* A surface (0x4024 bytes). */
typedef struct SURF {
    char *bits;                                 /* +0x0000 */
    char *rows[SURF_MAXROWS];                   /* +0x0004 */
    char *bits2;                                /* +0x2004 */
    char *rows2[SURF_MAXROWS];                  /* +0x2008 */
    int width;                                  /* +0x4008 */
    int height;                                 /* +0x400c */
    int pitch;                                  /* +0x4010 */
    int clip[4];                                /* +0x4014: left, top, right, bottom */
} SURF;

void med_48b0a0(int left, int top, int right, int bottom);  /* 0x48b0a0: an empty function */

/* 0x444900: fills the bits of the surface with the colour. */
void surf_Clear(SURF *s, int color)
{
    memset(s->bits, color, s->height * s->width * 4);
}

/* 0x444940: sets the memory of the surface (the addresses of the rows
 * again when it changes). */
void surf_Set(SURF *s, SURFINFO *info)
{
    int i;
    char *p;
    int n;

    if (info->width != s->width || info->height != s->height || info->pitch != s->pitch
        || info->bits != s->bits || info->bits2 != s->bits2) {
        if (!info->pitch)
            info->pitch = info->width << 5;
        p = info->bits;
        for (i = 0; i < info->height; i++) {
            s->rows[i] = p;
            p += info->pitch;
        }
        n = info->pitch >> 2;
        p = info->bits2;
        for (i = 0; i < info->height; i++) {
            s->rows2[i] = p;
            p += n * 4;
        }
    }
    s->width = info->width;
    s->height = info->height;
    s->pitch = info->pitch;
    s->bits = info->bits;
    s->bits2 = info->bits2;
}

/* 0x444a10: the clip rectangle of the surface becomes the whole screen
 * (1024 x 768). */
void surf_ResetClip(SURF *s)
{
    s->clip[0] = 0;
    s->clip[1] = 0;
    s->clip[2] = 0x3ff;
    s->clip[3] = 0x2ff;
    med_48b0a0(0, 0, 0x3ff, 0x2ff);
}
