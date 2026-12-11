/*
 * map2d.c: the 2D map of the mission editor. It draws lines, grids and
 * the items of the mission into the pixel buffer of the map, and copies
 * the buffer to the window.
 *
 * Range e04, 0x416df0..0x41bda0. The file starts in the dialog code of
 * the range before (the boundary is not proven: see the report of e04).
 */
#include <windows.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* The pixel buffer of the 2D map (at 0x75417c in the document). */
typedef struct MedBitmap {
    int unk0;
    int *rows[4096];        /* 0x4: one pointer for each line */
    int unk4004;
    int w;                  /* 0x4008 */
    int h;                  /* 0x400c */
} MedBitmap;

#define MED_BMP(doc) ((MedBitmap *)((char *)(doc) + 0x75417c))

/* Calls to other ranges */
char *med_425ae0(void); // 0x425ae0 (e06): returns the document (0x8498380)
void med_424f80(char *doc); // 0x424f80 (e05)
void *med_425730(void *list, int i); // 0x425730 (e05): the tile manager, item i of a list
void med_41e460(void); // 0x41e460 (e05)
char *med_444c60(char *section, char *key); // 0x444c60 (e11): a text of the text file
void med_424fb0(int *a, int *b); // 0x424fb0 (e05)
void med_446550(float *v, float x, float y, float z); // 0x446550 (e12): sets a vector
void med_4465a0(float *a, float *b, float *out); // 0x4465a0 (e12): out = a - b

/* Globals of other ranges */
extern int g_8498300; // 0x8498300: the display flags
extern float g_849830c; // 0x849830c: the zoom of the 2D map
extern int g_8498310; // 0x8498310: the position of the 2D view (x, y, z)
extern int g_8498314; // 0x8498314
extern int g_8498318; // 0x8498318
extern int g_849831c; // 0x849831c
extern int g_8498320; // 0x8498320: insert mode
extern int g_8498324; // 0x8498324: paint mode
extern int g_8498328; // 0x8498328: depth pixel mode
extern int g_8498330; // 0x8498330: show the grid
extern int g_8498338; // 0x8498338: the size of a grid square
extern int g_849833c; // 0x849833c: the current layer set
extern int g_8498344; // 0x8498344: do not draw
extern int g_4bd958; // 0x4bd958
extern int g_4bd95c; // 0x4bd95c

/* A set of layers (0x1951ec8 bytes) */
typedef struct MedLayerSet {
    int hidden;             /* 0x0: one bit for each layer */
    int current;            /* 0x4: the current layer */
    char pad[0x1951ec8 - 8];
} MedLayerSet;
extern MedLayerSet g_38a2a64[]; // 0x38a2a64

/* The view of the 2D map */
int g_ViewMode;         // 0x8c09c00
float g_ViewPos[3];     // 0x8c09c04
float g_ViewZoom;       // 0x8c09c10
int g_ClipX0;           // 0x8c09c14
int g_ClipY0;           // 0x8c09c18
int g_ClipX1;           // 0x8c09c1c
int g_ClipY1;           // 0x8c09c20
int g_CenterX;          // 0x8c09c24
int g_CenterY;          // 0x8c09c28
float g_ViewScale;      // 0x8c09c2c

/* Functions of this file that come later */
void DrawGrid(void);
void DrawLine3(float *a, float *b, int color);
void DrawSolidLine(int x0, int y0, int x1, int y1, int color);
void SetupView(void);
void DrawBounds(void);
void med_419ba0(char *doc);
void med_419e40(char *doc);
void med_419f70(char *doc);
int IsItemVisible(char *doc, int i);
void DrawItem(char *doc, int i, int sel);
void med_4196f0(char *doc, int a, int b, int c, int d, int e);
void BlitMap(void);
void DrawTile(void *list, int i);

#define SWAP(a, b) { a ^= b; b ^= a; a ^= b; }

/* 0x416df0 */
/* near: retail keeps code1 in a stack slot as well as in edx */
void DrawMapLine(int x0, int y0, int x1, int y1, int color, int color2)
{
    MedBitmap *bmp;
    int xmin, ymin, xmax, ymax;
    int code0, code1, diff;
    int dx, dy, col, n, step, f, i;

    bmp = MED_BMP(med_425ae0());
    xmin = ymin = 0;
    xmax = bmp->w - 1;
    ymax = bmp->h - 1;

    code1 = 0;
    code0 = 0;
    if (x0 < xmin) code0 = 8;
    if (x0 > xmax) code0 |= 4;
    if (y0 < ymin) code0 |= 2;
    if (y0 > ymax) code0 |= 1;
    if (x1 < xmin) code1 = 8;
    if (x1 > xmax) code1 |= 4;
    if (y1 < ymin) code1 |= 2;
    if (y1 > ymax) code1 |= 1;
    if (code0 & code1)
        return;
    if (code0 | code1) {
        diff = code1 ^ code0;
        if (diff & 8) {
            if (code0 & 8) {
                y0 -= (y1 - y0) * x0 / (x1 - x0);
                x0 = 0;
            } else {
                y1 -= (y0 - y1) * x1 / (x0 - x1);
                x1 = 0;
            }
        }
        if (diff & 4) {
            if (code0 & 4) {
                y0 += (xmax - x0) * (y1 - y0) / (x1 - x0);
                x0 = xmax;
            } else {
                y1 += (xmax - x1) * (y0 - y1) / (x0 - x1);
                x1 = xmax;
            }
        }
        code0 = 0;
        code1 = 0;
        if (y0 < ymin) code0 = 2;
        if (y0 > ymax) code0 |= 1;
        if (y1 < ymin) code1 = 2;
        if (y1 > ymax) code1 |= 1;
        if (code0 & code1)
            return;
        diff = code1 ^ code0;
        if (diff & 2) {
            if (code0 & 2) {
                x0 -= (x1 - x0) * y0 / (y1 - y0);
                y0 = 0;
            } else {
                x1 -= (x0 - x1) * y1 / (y0 - y1);
                y1 = 0;
            }
        }
        if (diff & 1) {
            if (code0 & 1) {
                x0 += (ymax - y0) * (x1 - x0) / (y1 - y0);
                y0 = ymax;
            } else {
                x1 += (ymax - y1) * (x0 - x1) / (y0 - y1);
                y1 = ymax;
            }
        }
    }

    dx = x1 - x0;
    dy = y1 - y0;
    col = color;
    if (dx == 0 && dy == 0) {
        bmp->rows[y0][x0] = color;
        return;
    }
    if (abs(dx) > abs(dy)) {
        n = 0;
        if (x0 > x1) {
            SWAP(x0, x1);
            y0 = y1;
        }
        step = (dy << 16) / dx;
        f = (y0 << 16) + 0x8000;
        for (i = x0; i <= x1; i++) {
            bmp->rows[f >> 16][i] = col;
            if (++n > 10) {
                n = 0;
                col = (col == color2) ? color : color2;
            }
            f += step;
        }
    } else {
        n = 0;
        if (y0 > y1) {
            SWAP(y0, y1);
            x0 = x1;
        }
        step = (dx << 16) / dy;
        f = (x0 << 16) + 0x8000;
        for (i = y0; i <= y1; i++) {
            bmp->rows[i][f >> 16] = col;
            if (++n > 10) {
                n = 0;
                col = (col == color2) ? color : color2;
            }
            f += step;
        }
    }
}

/* 0x417100 */
void DrawMap(char *doc)
{
    int *list;
    int layer, i;
    char *item;

    if (g_8498344)
        return;
    SetupView();
    med_424f80(doc);
    if (g_8498300 & 0x1000) {
        g_4bd958 = (int)g_ViewPos[0];
        g_4bd95c = (int)g_ViewPos[1];
        list = *(int **)(med_425ae0() + 0x76cb78 + g_849833c * 4);
        if (list) {
            for (layer = 0; layer < 32; layer++) {
                if (layer == g_38a2a64[g_849833c].current
                    || ((1 << layer) & ~g_38a2a64[g_849833c].hidden)) {
                    for (i = 0; i < list[1]; i++) {
                        if (*(unsigned short *)((char *)med_425730(list, i) + 0xa) == layer)
                            DrawTile(list, i);
                    }
                }
            }
        }
    }
    DrawGrid();
    DrawBounds();
    if (g_8498300 & 0x10)
        med_419ba0(doc);
    med_419e40(doc);
    med_419f70(doc);
    for (i = 0; i < *(int *)(doc + 0x15c137c); i++) {
        item = doc + 0x15c1380 + i * 0x17c;
        if (*(int *)(item + 8) != 0x65 || *(int *)item < 3) {
            if (IsItemVisible(doc, i))
                DrawItem(doc, i, 0);
        }
    }
    med_4196f0(doc, 1, 0, 0, 0, 1);
    med_41e460();
    BlitMap();
}

/* 0x417260 */
void DrawGrid(void)
{
    float size = (float)g_8498338;
    float a[3], b[3];
    int i;

    if (g_8498330) {
        a[0] = b[0] = (float)(((int)g_ViewPos[0] / g_8498338 - 32) * g_8498338);
        a[1] = (float)(((int)g_ViewPos[1] / g_8498338 - 32) * g_8498338);
        b[1] = a[1] + (float)(g_8498338 << 6);
        a[2] = b[2] = g_ViewPos[2];
        for (i = 0; i < 65; i++) {
            DrawLine3(a, b, 0);
            a[0] += size;
            b[0] += size;
        }
        a[0] = (float)(((int)g_ViewPos[0] / g_8498338 - 32) * g_8498338);
        b[0] = a[0] + (float)(g_8498338 << 6);
        a[1] = b[1] = (float)(((int)g_ViewPos[1] / g_8498338 - 32) * g_8498338);
        for (i = 0; i < 65; i++) {
            DrawLine3(a, b, 0);
            a[1] += size;
            b[1] += size;
        }
        med_446550(a, g_ViewPos[0] + (float)(g_8498338 << 5), g_ViewPos[1], g_ViewPos[2]);
        med_446550(b, g_ViewPos[0] - (float)(g_8498338 << 5), g_ViewPos[1], g_ViewPos[2]);
        med_446550(a, g_ViewPos[0], g_ViewPos[1] + (float)(g_8498338 << 5), g_ViewPos[2]);
        med_446550(b, g_ViewPos[0], g_ViewPos[1] - (float)(g_8498338 << 5), g_ViewPos[2]);
    }
}

/* 0x417490 */
void DrawLine3(float *a, float *b, int color)
{
    float vb[3], va[3];

    med_4465a0(a, g_ViewPos, va);
    med_4465a0(b, g_ViewPos, vb);
    DrawSolidLine((int)((g_CenterX + (int)(g_ViewZoom * va[0])) * g_ViewScale),
                  (int)((g_CenterY - (int)(g_ViewZoom * va[1])) * g_ViewScale),
                  (int)((g_CenterX + (int)(g_ViewZoom * vb[0])) * g_ViewScale),
                  (int)((g_CenterY - (int)(g_ViewZoom * vb[1])) * g_ViewScale),
                  color);
}

/* 0x417580 */
void DrawDashedLine3(float *a, float *b, int color, int color2)
{
    float vb[3], va[3];

    med_4465a0(a, g_ViewPos, va);
    med_4465a0(b, g_ViewPos, vb);
    DrawMapLine((int)((g_CenterX + (int)(g_ViewZoom * va[0])) * g_ViewScale),
                (int)((g_CenterY - (int)(g_ViewZoom * va[1])) * g_ViewScale),
                (int)((g_CenterX + (int)(g_ViewZoom * vb[0])) * g_ViewScale),
                (int)((g_CenterY - (int)(g_ViewZoom * vb[1])) * g_ViewScale),
                color, color2);
}

/* 0x417670 */
void SetupView(void)
{
    int w = MED_BMP(med_425ae0())->w;
    int h = MED_BMP(med_425ae0())->h;

    g_ClipX0 = 0;
    g_ClipY0 = 0;
    g_ClipX1 = MED_BMP(med_425ae0())->w - 1;
    g_ClipY1 = MED_BMP(med_425ae0())->h - 1;
    g_ViewPos[0] = (float)g_8498310;
    g_ViewPos[1] = (float)g_8498314;
    g_ViewPos[2] = (float)g_8498318;
    g_CenterX = w >> 1;
    g_CenterY = h >> 1;
    g_ViewZoom = g_849830c;
    g_ViewMode = g_849831c;
    g_ViewScale = 1.0f;
}

/* 0x417710 */
/* near: as DrawMapLine, the stack slot of code1 */
void DrawSolidLine(int x0, int y0, int x1, int y1, int color)
{
    int xmax, ymax;
    int code0, code1, diff;
    int dx, dy, step, f, i;

    xmax = MED_BMP(med_425ae0())->w - 1;
    ymax = MED_BMP(med_425ae0())->h - 1;

    code1 = 0;
    code0 = 0;
    if (x0 < 0) code0 = 8;
    if (x0 > xmax) code0 |= 4;
    if (y0 < 0) code0 |= 2;
    if (y0 > ymax) code0 |= 1;
    if (x1 < 0) code1 = 8;
    if (x1 > xmax) code1 |= 4;
    if (y1 < 0) code1 |= 2;
    if (y1 > ymax) code1 |= 1;
    if (code0 & code1)
        return;
    if (code0 | code1) {
        diff = code1 ^ code0;
        if (diff & 8) {
            if (code0 & 8) {
                y0 -= (y1 - y0) * x0 / (x1 - x0);
                x0 = 0;
            } else {
                y1 -= (y0 - y1) * x1 / (x0 - x1);
                x1 = 0;
            }
        }
        if (diff & 4) {
            if (code0 & 4) {
                y0 += (xmax - x0) * (y1 - y0) / (x1 - x0);
                x0 = xmax;
            } else {
                y1 += (xmax - x1) * (y0 - y1) / (x0 - x1);
                x1 = xmax;
            }
        }
        code1 = 0;
        code0 = 0;
        if (y0 < 0) code0 = 2;
        if (y0 > ymax) code0 |= 1;
        if (y1 < 0) code1 = 2;
        if (y1 > ymax) code1 |= 1;
        if (code0 & code1)
            return;
        diff = code1 ^ code0;
        if (diff & 2) {
            if (code0 & 2) {
                x0 -= (x1 - x0) * y0 / (y1 - y0);
                y0 = 0;
            } else {
                x1 -= (x0 - x1) * y1 / (y0 - y1);
                y1 = 0;
            }
        }
        if (diff & 1) {
            if (code0 & 1) {
                x0 += (ymax - y0) * (x1 - x0) / (y1 - y0);
                y0 = ymax;
            } else {
                x1 += (ymax - y1) * (x0 - x1) / (y0 - y1);
                y1 = ymax;
            }
        }
    }

    dx = x1 - x0;
    dy = y1 - y0;
    if (dx == 0 && dy == 0) {
        MED_BMP(med_425ae0())->rows[y0][x0] = color;
        return;
    }
    if (abs(dx) > abs(dy)) {
        if (x0 > x1) {
            SWAP(x0, x1);
            y0 = y1;
        }
        step = (dy << 16) / dx;
        f = (y0 << 16) + 0x8000;
        for (i = x0; i <= x1; i++) {
            MED_BMP(med_425ae0())->rows[f >> 16][i] = color;
            f += step;
        }
    } else {
        if (y0 > y1) {
            SWAP(y0, y1);
            x0 = x1;
        }
        step = (dx << 16) / dy;
        f = (x0 << 16) + 0x8000;
        for (i = y0; i <= y1; i++) {
            MED_BMP(med_425ae0())->rows[i][f >> 16] = color;
            f += step;
        }
    }
}

#define R1 262144.0f
#define R2 524288.0f

/* 0x4179e0 */
void DrawBounds(void)
{
    float b[3], a[3];

    b[2] = 0.0f;
    a[2] = 0.0f;
    a[0] = -R1; a[1] = -R1; b[0] = R1; b[1] = -R1;
    DrawLine3(a, b, 0xff00);
    a[0] = R1; a[1] = -R1; b[0] = R1; b[1] = R1;
    DrawLine3(a, b, 0xff00);
    a[0] = R1; a[1] = R1; b[0] = -R1; b[1] = R1;
    DrawLine3(a, b, 0xff00);
    a[0] = -R1; a[1] = R1; b[0] = -R1; b[1] = -R1;
    DrawLine3(a, b, 0xff00);
    a[0] = -R2; a[1] = -R2; b[0] = R2; b[1] = -R2;
    DrawLine3(a, b, 0xff0000);
    a[0] = R2; a[1] = -R2; b[0] = R2; b[1] = R2;
    DrawLine3(a, b, 0xff0000);
    a[0] = R2; a[1] = R2; b[0] = -R2; b[1] = R2;
    DrawLine3(a, b, 0xff0000);
    a[0] = -R2; a[1] = R2; b[0] = -R2; b[1] = -R2;
    DrawLine3(a, b, 0xff0000);
}

/* 0x417ba0 */
/* near: retail saves the registers before the test of color (shrink-wrap) */
void DrawXorRect(HDC hdc, int x0, int y0, int x1, int y1, int color)
{
    HPEN pen;
    HGDIOBJ old;

    if (color == 0)
        pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 200));
    else
        pen = CreatePen(PS_SOLID, 1, RGB(color, 0, 0));
    old = SelectObject(hdc, pen);
    SetROP2(hdc, R2_XORPEN);
    MoveToEx(hdc, x0, y0, NULL);
    LineTo(hdc, x1, y0);
    LineTo(hdc, x1, y1);
    LineTo(hdc, x0, y1);
    LineTo(hdc, x0, y0);
    DeleteObject(SelectObject(hdc, old));
    SetROP2(hdc, R2_COPYPEN);
}

/* 0x417c40 */
/* near: as DrawXorRect, and FP order in the loop */
void DrawXorEllipse(HDC hdc, int x0, int y0, int x1, int y1, int color)
{
    HPEN pen;
    HGDIOBJ old;
    float cx, cy, rx, ry, c;
    double r;
    int a;

    if (color == 0)
        pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 200));
    else
        pen = CreatePen(PS_SOLID, 1, RGB(color, 0, 0));
    old = SelectObject(hdc, pen);
    cx = (x0 + x1) * 0.5f;
    cy = (y0 + y1) * 0.5f;
    rx = (x1 - x0) * 0.5f * 0.7079f;
    ry = (y1 - y0) * 0.5f * 0.7079f;
    SetROP2(hdc, R2_XORPEN);
    MoveToEx(hdc, (int)(rx + cx), (int)(ry + cy), NULL);
    for (a = 0; a <= 360; a += 10) {
        r = a * (3.14159 / 180.0);
        c = (float)cos(r);
        LineTo(hdc, (int)(c * rx - sin(r) * rx + cx), (int)((sin(r) + c) * ry + cy));
    }
    DeleteObject(SelectObject(hdc, old));
    SetROP2(hdc, R2_COPYPEN);
}

typedef struct MedVec {
    float x, y, z;
} MedVec;

/* 0x417da0 */
void DrawIconCross(int x, int y, int angle, float size, int color)
{
    float c, s, v;
    MedVec pts[45], out[45];
    double r;
    int i;

    r = (90 - angle) * (3.14159 / 180.0);
    c = (float)cos(r);
    s = (float)sin(r);
    v = (float)(size * 256.0);
    pts[0].x = 0.0f;
    pts[0].y = 0.0f;
    pts[1].x = (float)(v * 1.3);
    pts[1].y = 0.0f;
    pts[2].x = -v;
    pts[2].y = -v;
    pts[3].x = v;
    pts[3].y = v;
    pts[4].x = -v;
    pts[4].y = v;
    pts[5].x = v;
    pts[5].y = -v;
    for (i = 0; i < 6; i++) {
        out[i].x = (float)(c * pts[i].x - pts[i].y * s + x);
        out[i].y = (float)(y + (s * pts[i].x + c * pts[i].y));
    }
    DrawLine3(&out[0].x, &out[1].x, color);
    DrawLine3(&out[2].x, &out[3].x, color);
    DrawLine3(&out[4].x, &out[5].x, color);
}

/* 0x417ee0 */
void DrawIconSquare(int x, int y, int angle, float size, int color)
{
    float c, s, v;
    MedVec pts[45], out[45];
    double r;
    int i;

    r = (90 - angle) * (3.14159 / 180.0);
    c = (float)cos(r);
    s = (float)sin(r);
    v = (float)(size * 256.0);
    pts[2].x = v;
    pts[2].y = v;
    pts[3].x = -v;
    pts[3].y = v;
    pts[4].x = -v;
    pts[4].y = -v;
    pts[5].x = v;
    pts[5].y = -v;
    for (i = 0; i < 6; i++) {
        out[i].x = (float)(c * pts[i].x - pts[i].y * s + x);
        out[i].y = (float)(y + (s * pts[i].x + c * pts[i].y));
    }
    DrawLine3(&out[2].x, &out[3].x, color);
    DrawLine3(&out[3].x, &out[4].x, color);
    DrawLine3(&out[4].x, &out[5].x, color);
    DrawLine3(&out[5].x, &out[2].x, color);
}

/* 0x418010 */
void DrawIconSquareDir(int x, int y, int angle, float size, int color)
{
    float c, s, v;
    MedVec pts[45], out[45];
    double r;
    int i;

    r = (90 - angle) * (3.14159 / 180.0);
    c = (float)cos(r);
    s = (float)sin(r);
    v = (float)(size * 256.0);
    pts[0].x = 0.0f;
    pts[0].y = 0.0f;
    pts[1].x = (float)(v * 1.3);
    pts[1].y = 0.0f;
    pts[2].x = v;
    pts[2].y = v;
    pts[3].x = -v;
    pts[3].y = v;
    pts[4].x = -v;
    pts[4].y = -v;
    pts[5].x = v;
    pts[5].y = -v;
    for (i = 0; i < 6; i++) {
        out[i].x = (float)(c * pts[i].x - pts[i].y * s + x);
        out[i].y = (float)(y + (s * pts[i].x + c * pts[i].y));
    }
    DrawLine3(&out[0].x, &out[1].x, color);
    DrawLine3(&out[2].x, &out[3].x, color);
    DrawLine3(&out[3].x, &out[4].x, color);
    DrawLine3(&out[4].x, &out[5].x, color);
    DrawLine3(&out[5].x, &out[2].x, color);
}

/* 0x418170 */
void DrawIconArrow(int x, int y, int angle, float size, int color)
{
    float c, s, v;
    MedVec pts[45], out[45];
    double r;
    int i;

    r = (90 - angle) * (3.14159 / 180.0);
    c = (float)cos(r);
    s = (float)sin(r);
    v = (float)(size * 256.0);
    pts[0].x = 0.0f;
    pts[0].y = 0.0f;
    pts[1].x = (float)(v * 1.3);
    pts[1].y = 0.0f;
    pts[2].x = -v;
    pts[2].y = v * 0.5f;
    pts[3].x = v * -0.5f;
    pts[3].y = v * 0.5f;
    pts[4].x = v * -0.5f;
    pts[4].y = v * -0.5f;
    pts[5].x = -v;
    pts[5].y = v * -0.5f;
    pts[6].x = v;
    pts[6].y = v * 1.45f;
    pts[7].x = v;
    pts[7].y = v * -1.45f;
    for (i = 0; i < 8; i++) {
        out[i].x = (float)(c * pts[i].x - pts[i].y * s + x);
        out[i].y = (float)(y + (s * pts[i].x + c * pts[i].y));
    }
    DrawLine3(&out[0].x, &out[1].x, color);
    DrawLine3(&out[2].x, &out[3].x, color);
    DrawLine3(&out[3].x, &out[4].x, color);
    DrawLine3(&out[4].x, &out[5].x, color);
    DrawLine3(&out[5].x, &out[2].x, color);
    DrawLine3(&out[3].x, &out[6].x, color);
    DrawLine3(&out[6].x, &out[7].x, color);
    DrawLine3(&out[7].x, &out[4].x, color);
}

/* 0x418350 */
/* near: retail loads t first for -(t * v) (flds t; fmul st1) */
void DrawIconTriangle(int x, int y, int angle, float size, int color)
{
    float c, s, v; float t;
    MedVec pts[45], out[45];
    double r;
    int i;

    r = (90 - angle) * (3.14159 / 180.0);
    t = (float)sin(3.14159 / 3.0);
    c = (float)cos(r);
    s = (float)sin(r);
    v = (float)(size * 256.0);
    pts[0].x = 0.0f;
    pts[0].y = 0.0f;
    pts[1].x = (float)(v * 1.3);
    pts[1].y = 0.0f;
    pts[2].x = v;
    pts[2].y = 0.0f;
    pts[3].x = -(v * t);
    pts[3].y = v;
    pts[4].x = -(v * t);
    pts[4].y = -v;
    for (i = 0; i < 6; i++) {
        out[i].x = (float)(c * pts[i].x - pts[i].y * s + x);
        out[i].y = (float)(y + (s * pts[i].x + c * pts[i].y));
    }
    DrawLine3(&out[0].x, &out[1].x, color);
    DrawLine3(&out[2].x, &out[3].x, color);
    DrawLine3(&out[3].x, &out[4].x, color);
    DrawLine3(&out[4].x, &out[2].x, color);
}

/* 0x4184a0 */
void DrawIconDashed(int x, int y, int angle, float size, int color)
{
    float c, s, v;
    MedVec pts[45], out[45];
    double r;
    int i;

    r = (90 - angle) * (3.14159 / 180.0);
    c = (float)cos(r);
    s = (float)sin(r);
    v = (float)(size * 256.0);
    pts[0].x = v * -0.5f;
    pts[0].y = 0.0f;
    pts[1].x = v * 0.5f;
    pts[1].y = 0.0f;
    pts[2].x = v * -0.5f;
    pts[2].y = v * 0.05f;
    pts[3].x = v * -0.5f;
    pts[3].y = v * -0.05f;
    pts[4].x = v * 0.5f;
    pts[4].y = v * 0.05f;
    pts[5].x = v * 0.5f;
    pts[5].y = v * -0.05f;
    for (i = 0; i < 6; i++) {
        out[i].x = (float)(c * pts[i].x - pts[i].y * s + x);
        out[i].y = (float)(y + (s * pts[i].x + c * pts[i].y));
    }
    DrawDashedLine3(&out[0].x, &out[1].x, color, 0xff0000);
    DrawDashedLine3(&out[2].x, &out[3].x, color, 0xff0000);
    DrawDashedLine3(&out[4].x, &out[5].x, color, 0xff0000);
}

/* 0x418600 */
/* near: scheduling only (retail does the fcos before the store of pts[1].y,
 * and sets a and i after the second out[0]); the order of the statements
 * does not change it */
void DrawIconCircleDir(int x, int y, int angle, float size, int color)
{
    int a;
    float fy, c, fx, s;
    MedVec out[45], pts[45];
    double r;
    int i;

    r = (90 - angle) * (3.14159 / 180.0);
    c = (float)cos(r);
    s = (float)sin(r);
    size = (float)(size * 256.0);
    pts[0].x = 0.0f;
    pts[0].y = 0.0f;
    pts[1].x = (float)(size * 1.3);
    pts[1].y = 0.0f;
    out[0].x = c * pts[0].x - s * pts[0].y + x;
    out[0].y = s * pts[0].x + c * pts[0].y + y;
    out[1].x = c * pts[1].x - s * pts[1].y + x;
    out[1].y = s * pts[1].x + c * pts[1].y + y;
    DrawLine3(&out[0].x, &out[1].x, color);

    size *= 0.8f;
    pts[0].y = pts[0].x = size;
    r = 0 * (3.14159 / 180.0);
    c = (float)cos(r);
    s = (float)sin(r);
    out[0].x = c * pts[0].x - s * pts[0].y + x;
    out[0].y = s * pts[0].x + c * pts[0].y + y;
    for (i = 1, a = 10; i < 36; i++) {
        pts[i].x = size;
        r = a * (3.14159 / 180.0);
        c = (float)cos(r);
        s = (float)sin(r);
        pts[i].y = size;
        out[i].x = c * pts[i].x - s * pts[i].y + x;
        out[i].y = s * pts[i].x + c * pts[i].y + y;
        DrawLine3(&out[i - 1].x, &out[i].x, color);
        a += 10;
    }
    DrawLine3(&out[35].x, &out[0].x, color);
}

/* 0x418810 */
/* near: scheduling only: retail loads color into edi and sets a and i
 * before the store of size. (float)x and (float)y are common terms, not
 * locals: VC6 keeps them in stack slots */
void DrawIconCircle(int x, int y, int angle, float size, int color)
{
    float fy;
    int a;
    float c, fx, s;
    MedVec out[45], pts[45];
    double r;
    int i;

    size = (float)(size * 256.0);
    pts[0].y = pts[0].x = size;
    r = 0 * (3.14159 / 180.0);
    c = (float)cos(r);
    s = (float)sin(r);
    out[0].x = c * pts[0].x - s * pts[0].y + x;
    out[0].y = s * pts[0].x + c * pts[0].y + y;
    for (i = 1, a = 10; i < 36; i++) {
        r = a * (3.14159 / 180.0);
        pts[i].x = size;
        c = (float)cos(r);
        s = (float)sin(r);
        pts[i].y = size;
        out[i].x = c * pts[i].x - s * pts[i].y + x;
        out[i].y = s * pts[i].x + c * pts[i].y + y;
        DrawLine3(&out[i - 1].x, &out[i].x, color);
        a += 10;
    }
    DrawLine3(&out[35].x, &out[0].x, color);
}

/* 0x418960 */
/* near: the arc loop computes cos late (retail stores cos before sin) */
void DrawIconSquareCone(int x, int y, int angle, float size, int fov, int color)
{
    float c, s, fx, fy;
    MedVec pts[45], out[45];
    double r;
    int i, n, a, a1, a2, half;

    r = (90 - angle) * (3.14159 / 180.0);
    size = (float)(size * 256.0);
    pts[0].x = 0.0f;
    pts[0].y = 0.0f;
    pts[1].x = (float)(size * 1.3);
    pts[1].y = 0.0f;
    pts[2].x = size;
    pts[2].y = 0.0f;
    pts[3].x = 0.0f;
    pts[3].y = size;
    pts[4].x = -size;
    pts[4].y = 0.0f;
    pts[5].x = 0.0f;
    pts[5].y = -size;
    c = (float)cos(r);
    s = (float)sin(r);
    fx = (float)x;
    fy = (float)y;
    for (i = 0; i < 6; i++) {
        out[i].x = c * pts[i].x - s * pts[i].y + fx;
        out[i].y = c * pts[i].y + s * pts[i].x + fy;
    }
    DrawLine3(&out[0].x, &out[1].x, color);
    DrawLine3(&out[2].x, &out[3].x, color);
    DrawLine3(&out[3].x, &out[4].x, color);
    DrawLine3(&out[4].x, &out[5].x, color);
    DrawLine3(&out[5].x, &out[2].x, color);
    if (fov) {
        half = fov / 2;
        a1 = 90 - half - angle;
        a2 = half - angle + 90;
        n = 1;
        for (a = a1; a < a2; a += 10) {
            r = a * (3.14159 / 180.0);
            c = (float)cos(r);
            s = (float)sin(r);
            pts[n].x = size * 8.0f;
            pts[n].y = 0.0f;
            out[n].x = c * pts[n].x + fx;
            out[n].y = s * pts[n].x + fy;
            n++;
        }
        r = a2 * (3.14159 / 180.0);
        c = (float)cos(r);
        s = (float)sin(r);
        pts[n].x = size * 8.0f;
        pts[n].y = 0.0f;
        out[n].x = c * pts[n].x + fx;
        out[n].y = s * pts[n].x + fy;
        for (i = 1; i <= n; i++)
            DrawLine3(&out[i - 1].x, &out[i].x, color);
        DrawLine3(&out[0].x, &out[n].x, color);
    }
}

/* 0x418c30 */
/* near: the arc loop computes cos late (retail stores cos before sin) */
void DrawIconCone(int x, int y, int angle, float size, int fov, int color)
{
    float c, s, fx, fy;
    MedVec pts[45], out[45];
    double r;
    int i, n, a, a1, a2, half;

    r = (90 - angle) * (3.14159 / 180.0);
    pts[0].x = 0.0f;
    pts[0].y = 0.0f;
    pts[1].x = 332.8f;
    pts[1].y = 0.0f;
    pts[2].x = 256.0f;
    pts[2].y = 0.0f;
    pts[3].x = 0.0f;
    pts[3].y = 256.0f;
    pts[4].x = -256.0f;
    pts[4].y = 0.0f;
    pts[5].x = 0.0f;
    pts[5].y = -256.0f;
    c = (float)cos(r);
    s = (float)sin(r);
    fx = (float)x;
    fy = (float)y;
    for (i = 0; i < 6; i++) {
        out[i].x = (float)((c * pts[i].x - s * pts[i].y) * 0.5468 + fx);
        out[i].y = (float)((s * pts[i].x + c * pts[i].y) * 0.5468 + fy);
    }
    DrawLine3(&out[0].x, &out[1].x, color);
    DrawLine3(&out[2].x, &out[3].x, color);
    DrawLine3(&out[3].x, &out[4].x, color);
    DrawLine3(&out[4].x, &out[5].x, color);
    DrawLine3(&out[5].x, &out[2].x, color);
    if (fov) {
        half = fov / 2;
        a1 = 90 - half - angle;
        a2 = half - angle + 90;
        n = 1;
        for (a = a1; a < a2; a += 10) {
            r = a * (3.14159 / 180.0);
            c = (float)cos(r);
            s = (float)sin(r);
            pts[n].x = size * 256.0f;
            pts[n].y = 0.0f;
            out[n].x = c * pts[n].x + fx;
            out[n].y = s * pts[n].x + fy;
            n++;
        }
        r = a2 * (3.14159 / 180.0);
        c = (float)cos(r);
        s = (float)sin(r);
        pts[n].x = size * 256.0f;
        pts[n].y = 0.0f;
        out[n].x = c * pts[n].x + fx;
        out[n].y = s * pts[n].x + fy;
        for (i = 1; i <= n; i++)
            DrawLine3(&out[i - 1].x, &out[i].x, color);
        DrawLine3(&out[0].x, &out[n].x, color);
    }
}

typedef struct MedItem {
    int level;              /* 0x0 */
    int unk4;
    int type;               /* 0x8 */
    int x, y, z;            /* 0xc: 24.8 fixed point */
    int angle;              /* 0x18: the heading, in degrees */
    int pitch;              /* 0x1c */
    int unk20;
    int sub;                /* 0x24: the team */
    char pad28[0x50 - 0x28];
    int unk50;              /* 0x50: the size of the arrow of a path, the range */
    int fov;                /* 0x54 */
    char pad58[0xd8 - 0x58];
    int def;                /* 0xd8: the index of the definition */
    int hidden;             /* 0xdc */
    int layer;              /* 0xe0 */
    int flags;              /* 0xe4 */
    char pade8[0x108 - 0xe8];
    int tile;               /* 0x108: the tile list of a tile item */
    char pad10c[0x128 - 0x10c];
    int length;             /* 0x128: the length of a line item (16.16) */
    char pad12c[0x170 - 0x12c];
    int link;               /* 0x170 */
    char pad174[0x17c - 0x174];
} MedItem;

#define DOC_ITEMS(doc) ((MedItem *)((doc) + 0x15c1380))
#define DOC_NSEL(doc) (*(int *)((doc) + 0x18b0500))
#define DOC_SEL(doc) ((int *)((doc) + 0x18b0504))
#define DOC_HWND(doc) (*(HWND *)((doc) + 0x58))

/* A path: a line of items (0x60c bytes, 128 at 0x18b8884 in the document) */
typedef struct MedPath {
    int flags;              /* bit 0: open */
    int color;
    int count;
    int nodes[384];
} MedPath;

/* A zone: a rectangle (0x138 bytes, 100 at 0x1947010 in the document) */
typedef struct MedZone {
    int color;
    int used;
    int item;
    int x0, y0, x1, y1;
    char pad[0x138 - 0x1c];
} MedZone;

#define DOC_PATHS(doc) ((MedPath *)((doc) + 0x18b8884))
#define DOC_ZONES(doc) ((MedZone *)((doc) + 0x1947010))
#define DOC_NITEMS(doc) (*(int *)((doc) + 0x15c137c))

/* A named color (36 bytes) */
typedef struct MedColor {
    int rgb;
    char name[32];
} MedColor;

/* 0x4a8640: the named colors (in .data between the texts of the dialogs and of the tool modes) */
MedColor g_Colors[23] = {
    { 0xff8f00, "ORANGE" },
    { 0x000000, "BLACK" },
    { 0xffff00, "YELLOW" },
    { 0xff0000, "RED" },
    { 0x00ff00, "GREEN" },
    { 0x0000ff, "BLUE" },
    { 0x8f8f8f, "GRAY" },
    { 0xdcdcdc, "LTGRAY" },
    { 0x8f008f, "PURPLE" },
    { 0x00ffff, "CYAN" },
    { 0xbb7106, "BROWN" },
    { 0x009186, "AQUA" },
    { 0xb2006a, "INDIGO" },
    { 0xf4ac35, "TAN" },
    { 0x008f8f, "TEAL" },
    { 0x8f0000, "DARKRED" },
    { 0xffffff, "WHITE" },
    { 0x8f8fff, "VIOLET" },
    { 0xff008f, "PINK" },
    { 0xff00ff, "MAGENTA" },
    { 0x00008f, "DARKBLUE" },
    { 0x008f00, "DARKGREEN" },
    { 0xa07b00, "DARKYELLOW" },
};
#define COLOR(i) ((i) >= 0 && (i) < 23 ? g_Colors[i].rgb : 0xffffff)

void med_43d690(char *doc); // 0x43d690 (e07)
void med_43d870(char *doc); // 0x43d870 (e07)

/* The vertices of the three kinds of models */
typedef struct MedVert2C {
    float x, y, z;
    char pad[0x2c - 0xc];
} MedVert2C;

typedef struct MedVert30 {
    float x, y, z;
    char pad[0x30 - 0xc];
} MedVert30;

typedef struct MedVert3C {
    float x, y, z;
    char pad[0x3c - 0xc];
} MedVert3C;

/* A model of an item definition, as much as this file uses */
/* A primitive of a model: a list of triangles or a strip */
typedef struct MedPrim {
    char pad0[8];
    unsigned short count;   /* 0x8: the number of indices */
    short padA;
    int mode;               /* 0xc: 0 triangles, 1 a strip */
    int first;              /* 0x10: the first vertex */
    char pad14[0x28 - 0x14];
    unsigned short idx[1];  /* 0x28 */
} MedPrim;

/* A primitive of the second form (the indices at 0x30) */
typedef struct MedPrim2 {
    char pad0[8];
    unsigned short count;   /* 0x8 */
    short padA;
    int mode;               /* 0xc */
    int first;              /* 0x10 */
    char pad14[0x30 - 0x14];
    unsigned short idx[1];  /* 0x30 */
} MedPrim2;

/* Two lists of primitives (0x20 bytes) */
typedef struct MedPrimList {
    MedPrim *prims0;
    int n0;
    MedPrim *prims1;
    int n1;
    char pad10[0x20 - 0x10];
} MedPrimList;

/* A part of a level of detail (0x48 bytes) */
typedef struct MedPart {
    MedPrimList *lists;
    char pad4[0x48 - 4];
} MedPart;

/* A level of detail of a model */
typedef struct MedLod {
    char pad0[0x10];
    int nparts;             /* 0x10 */
    MedPart *parts;         /* 0x14 */
    char pad18[0x54 - 0x18];
    MedPrimList **lists;    /* 0x54 */
} MedLod;

typedef struct MedModel {
    char magic[4];          /* "GPM", "GPS" or "GPP" */
    char pad4[0x1c - 4];
    int nlods;              /* 0x1c */
    char pad20[0x64 - 0x20];
    int radius;             /* 0x64: 24.8 fixed point */
    char pad68[0x84 - 0x68];
    struct MedShape *parts; /* 0x84 */
    char pad88[0x8c - 0x88];
    void *verts;            /* 0x8c: MedVert2C, MedVert30 or MedVert3C */
    MedLod *lod[3];         /* 0x90 */
} MedModel;

/* An item definition (0x358 bytes) */
typedef struct MedDef {
    char name[0x9c];
    MedModel *model;        /* 0x9c */
    char pada0[0x144 - 0xa0];
    int unk144;             /* 0x144 */
    char pad148[0x358 - 0x148];
} MedDef;

extern MedDef *g_8c082c0;   // 0x8c082c0: the item definitions
extern int g_849832c;       // 0x849832c: the color mode (0 by type, 1 by team, 2 by layer)
int med_423a70(int id);     // 0x423a70 (e05): the index of the definition of an id

#define DOC_LAYERCOLOR(doc, l) (*(int *)((doc) + 0x1944f8c + (l) * 0x104))

static __inline int GetColor(int i)
{
    int c;

    if (i >= 0 && i < 23)
        c = g_Colors[i].rgb;
    else
        c = 0xffffff;
    return c;
}

void Map2DDrawModel(int x, int y, int angle, int pitch, MedModel *m, MedLod *lod, int color, int scale);
struct MedShape;
void DrawModelParts(int x, int y, int angle, int pitch, MedModel *m, struct MedShape *sh, int color, int scale);

/* 0x418ef0 */
void DrawItem(char *doc, int i, int sel)
{
    MedDef *def;
    MedModel *model;
    int x, y, color, k, n;
    float r, rr, sx, sy;
    MedLod *lod;
    char name[256];

    x = DOC_ITEMS(doc)[i].x >> 8;
    y = DOC_ITEMS(doc)[i].y >> 8;
    def = &g_8c082c0[DOC_ITEMS(doc)[i].def];
    model = def->model;
    if (sel) {
        color = 0xffff00;
    } else if (DOC_ITEMS(doc)[i].flags & 2) {
        color = 0x8f8fff;
    } else if (g_849832c == 2) {
        color = GetColor(DOC_LAYERCOLOR(doc, DOC_ITEMS(doc)[i].layer));
    } else if (g_849832c == 1) {
        switch (DOC_ITEMS(doc)[i].sub) {
        case 0: color = 0xff00; break;
        case 1: color = 0xff; break;
        case 2: color = 0xff0000; break;
        case 3: color = 0xa07b00; break;
        case 4: color = 0x8f8fff; break;
        }
    } else if (g_849832c == 0) {
        switch (DOC_ITEMS(doc)[i].type) {
        case 1: color = 0xff0000; break;
        case 3: color = 0xff00; break;
        case 10: color = 0x8f008f; break;
        case 4: case 6: color = 0xffff; break;
        case 7: color = 0x9186; break;
        case 0: case 2: case 5: case 8: case 9: color = 0x8f8f8f; break;
        }
    }
    if (DOC_ITEMS(doc)[i].type == 0x65) {
        if (DOC_ITEMS(doc)[i].level >= 3)
            r = 4096.0f;
    } else if (DOC_ITEMS(doc)[i].type == 3 || DOC_ITEMS(doc)[i].type == 4 || !model) {
        r = 512.0f;
    } else {
        r = (float)(model->radius >> 8);
    }
    rr = g_ViewZoom * r;
    sx = (x - g_ViewPos[0]) * g_ViewZoom + g_CenterX;
    sy = g_CenterY - (y - g_ViewPos[1]) * g_ViewZoom;
    if (sx + rr < 0.0f || sx - rr > 1200.0f || sy + rr < 0.0f || sy - rr > 1024.0f)
        return;
    if (DOC_ITEMS(doc)[i].type == 4) {
        if (DOC_ITEMS(doc)[i].level == 0x1775 || DOC_ITEMS(doc)[i].level == 0x178a
            || DOC_ITEMS(doc)[i].level == 0x178c || DOC_ITEMS(doc)[i].level == 0x178b
            || DOC_ITEMS(doc)[i].level == 0x17cc || DOC_ITEMS(doc)[i].level == 0x17cd) {
            if (g_8498300 & 0x2000)
                DrawIconCircle(x, y, DOC_ITEMS(doc)[i].angle, (float)DOC_ITEMS(doc)[i].unk50,
                               sel ? 0xffff00 : 0xff8f00);
            DrawIconSquareCone(x, y, DOC_ITEMS(doc)[i].angle, 1.0f, 0, sel ? 0xffff00 : 0xff);
        } else if (DOC_ITEMS(doc)[i].level == 0x1776) {
            DrawIconCone(x, y, DOC_ITEMS(doc)[i].angle, (float)DOC_ITEMS(doc)[i].unk50, 360, color);
        } else {
        strcpy(name, def->name);
        n = strlen(name) - 1;
        if (name[0] == 's') {
            if (name[1] == 'n') {
                if (name[2] == 'd') {
                    DrawIconArrow(x, y, DOC_ITEMS(doc)[i].angle, 1.0f, sel ? 0xffff00 : 0xff8f00);
                    return;
                }
            } else if (name[1] == 't' && name[2] == 'a' && name[3] == 'r' && name[4] == 't') {
                DrawIconTriangle(x, y, DOC_ITEMS(doc)[i].angle, 1.0f, sel ? 0xffff00 : 0x9186);
                return;
            }
        } else if (name[0] == 'n' && name[1] == 'u' && name[2] == 'l' && name[3] == 'l') {
            DrawIconCircleDir(x, y, DOC_ITEMS(doc)[i].angle, 1.0f, sel ? 0xffff00 : 0xff0000);
            return;
        }
        if (name[n] == 'e' && name[n - 1] == 's' && name[n - 2] == 'a' && name[n - 3] == 'b') {
            DrawIconSquareDir(x, y, DOC_ITEMS(doc)[i].angle, 1.0f, sel ? 0xffff00 : 0xff);
            return;
        }
        DrawIconSquareCone(x, y, DOC_ITEMS(doc)[i].angle, 1.0f, 0, sel ? 0xffff00 : 0xff);
        }
    } else if (DOC_ITEMS(doc)[i].type == 3) {
        if (g_8498300 & 0x800)
            DrawIconSquareCone(x, y, DOC_ITEMS(doc)[i].angle, 1.0f, DOC_ITEMS(doc)[i].fov, color);
        else
            DrawIconSquareCone(x, y, DOC_ITEMS(doc)[i].angle, 1.0f, 0, color);
    } else if (DOC_ITEMS(doc)[i].type == 0x65) {
        if (DOC_ITEMS(doc)[i].level < 3) {
            DrawIconDashed(x, y, DOC_ITEMS(doc)[i].angle, DOC_ITEMS(doc)[i].length * 1.52587890625e-05f,
                           sel ? 0xffff00 : 0xffffff);
            return;
        }
        if (DOC_ITEMS(doc)[i].tile < 0)
            return;
        if (!(g_8498300 & 0x1000))
            return;
        DrawTile(*(void **)(med_425ae0() + 0x76cb78 + g_849833c * 4), DOC_ITEMS(doc)[i].tile);
        if (color == 0xffff00)
            DrawIconSquare(x, y, 0, 7.6f, 0xffff00);
        else
            DrawIconSquare(x, y, 0, 7.6f, 0);
    } else if (!model) {
        DrawIconCross(x, y, DOC_ITEMS(doc)[i].angle, 1.0f, sel ? 0xffff00 : 0xff0000);
    } else {
    k = med_423a70(DOC_ITEMS(doc)[i].level);
    if (rr > 150.0) {
        lod = model->lod[0];
    } else if (rr > 80.0f) {
        if (model->nlods >= 2)
            lod = model->lod[1];
        else
            lod = model->lod[0];
    } else {
        if (model->nlods >= 3)
            lod = model->lod[2];
        else if (model->nlods >= 2)
            lod = model->lod[1];
        else
            lod = model->lod[0];
    }
    if (*(int *)(med_425ae0() + 0x75867c)) {
        DrawModelParts(x, y, DOC_ITEMS(doc)[i].angle, DOC_ITEMS(doc)[i].pitch, model, model->parts,
                       color, g_8c082c0[k].unk144);
        return;
    }
    if (lod) {
        Map2DDrawModel(x, y, DOC_ITEMS(doc)[i].angle, DOC_ITEMS(doc)[i].pitch, model, lod, color,
                  g_8c082c0[k].unk144);
        return;
    }
    DrawIconCross(x, y, DOC_ITEMS(doc)[i].angle, 1.0f, sel ? 0xffff00 : 0xff8f00);
    }
}

/* 0x4196f0 */
void DrawSelection(char *doc, int unused, int dx, int dy, int dz, int snap)
{
    int ox, oy, oz, i;

    ox = (int)g_ViewPos[0];
    oy = (int)g_ViewPos[1];
    oz = (int)g_ViewPos[2];
    dx >>= 8;
    g_ViewPos[0] = (float)(ox - dx);
    dy >>= 8;
    g_ViewPos[1] = (float)(oy - dy);
    g_ViewPos[2] = (float)(oz - dz);
    g_4bd958 = g_4bd95c = 0;
    if (snap) {
        g_4bd958 = ox - (dx & ~0xff);
        g_4bd95c = oy - (dy & ~0xff);
    }
    for (i = 0; i < DOC_NSEL(doc); i++) {
        if (IsItemVisible(doc, DOC_SEL(doc)[i]))
            DrawItem(doc, DOC_SEL(doc)[i], 1);
    }
    g_ViewPos[0] = (float)ox;
    g_ViewPos[1] = (float)oy;
    g_ViewPos[2] = (float)oz;
    if (snap) {
        g_4bd958 = ox;
        g_4bd95c = oy;
    }
}

/* 0x419820 */
int IsItemVisible(char *doc, int i)
{
    if (DOC_ITEMS(doc)[i].hidden)
        return 0;
    if (DOC_ITEMS(doc)[i].type <= 15 && !((1 << DOC_ITEMS(doc)[i].type) & g_8498300))
        return 0;
    if (DOC_ITEMS(doc)[i].type <= 31 && !((1 << (DOC_ITEMS(doc)[i].sub + 16)) & g_8498300))
        return 0;
    if ((1 << DOC_ITEMS(doc)[i].layer) & *(int *)(doc + 0x4c4))
        return 0;
    if (DOC_ITEMS(doc)[i].type == 0x65 && DOC_ITEMS(doc)[i].level >= 3 && !(g_8498300 & 0x1000))
        return 0;
    return 1;
}

/* 0x4198d0 */
void BlitMap(void)
{
    HDC dc;
    RECT rc;
    POINT pt;
    char buf[256];

    dc = GetDC(DOC_HWND(med_425ae0()));
    if (!SetDIBitsToDevice(dc, 0, 0, MED_BMP(med_425ae0())->w, MED_BMP(med_425ae0())->h,
                           0, 0, 0, MED_BMP(med_425ae0())->h,
                           *(void **)(med_425ae0() + 0x10c),
                           (BITMAPINFO *)(med_425ae0() + 0x110), 0))
        GetLastError();
    if (g_8498320) {
        GetClientRect(DOC_HWND(med_425ae0()), &rc);
        rc.top += 10;
        rc.right -= 10;
        DrawTextA(dc, med_444c60("Tool Modes", "INSERT_MODE"), -1, &rc, 0x122);
    }
    if (g_8498324) {
        GetClientRect(DOC_HWND(med_425ae0()), &rc);
        rc.top += 10;
        rc.right -= 10;
        DrawTextA(dc, med_444c60("Tool Modes", "PAINT_MODE"), -1, &rc, 0x122);
    }
    if (g_8498328) {
        med_424fb0(&pt.x, &pt.y);
        GetClientRect(DOC_HWND(med_425ae0()), &rc);
        rc.top += 30;
        rc.right -= 10;
        sprintf(buf, med_444c60("Tool Modes", "DEPTHPIXEL_MODE"), pt.x, pt.y);
        DrawTextA(dc, buf, -1, &rc, 0x122);
    }
    ReleaseDC(DOC_HWND(med_425ae0()), dc);
}

/* 0x419a90 */
void DrawPathArrow(float *a, float *b, int color, int size)
{
    float dx, c, s, v, ang;
    MedVec pts[3], out[3];
    int i;

    if (g_8498300 & 0x800) {
        dx = b[0] - a[0];
        ang = (float)atan((b[1] - a[1]) / dx);
        if (dx < 0.0f)
            ang += 3.14159f;
        pts[0].x = 0.0f;
        pts[0].y = 0.0f;
        c = (float)cos(ang);
        s = (float)sin(ang);
        v = size * 256.0f;
        pts[1].x = -v;
        pts[1].y = v * 0.5f;
        pts[2].x = -v;
        pts[2].y = v * -0.5f;
        for (i = 0; i < 3; i++) {
            out[i].x = c * pts[i].x - pts[i].y * s + b[0];
            out[i].y = b[1] + (s * pts[i].x + c * pts[i].y);
        }
        DrawLine3(&out[0].x, &out[1].x, color);
        DrawLine3(&out[1].x, &out[2].x, color);
        DrawLine3(&out[2].x, &out[0].x, color);
    }
}

/* 0x419ba0 */
/* near: FP store order of the temporaries of the coordinates */
void DrawPaths(char *doc)
{
    MedPath *p;
    float bx, by;
    float va[3], vb[3];
    int k, i;

    med_43d690(doc);
    for (k = 0; k < 128; k++) {
        p = &DOC_PATHS(doc)[k];
        if (p->count > 1 && IsItemVisible(doc, p->nodes[0])) {
            for (i = 0; i < p->count - 1; i++) {
                bx = (float)(DOC_ITEMS(doc)[p->nodes[i + 1]].x >> 8);
                by = (float)(DOC_ITEMS(doc)[p->nodes[i + 1]].y >> 8);
                med_446550(va, (float)(DOC_ITEMS(doc)[p->nodes[i]].x >> 8),
                           (float)(DOC_ITEMS(doc)[p->nodes[i]].y >> 8), 0.0f);
                med_446550(vb, bx, by, 0.0f);
                DrawLine3(va, vb, COLOR(p->color));
                DrawPathArrow(va, vb, COLOR(p->color), DOC_ITEMS(doc)[p->nodes[i + 1]].unk50);
            }
            if (!(p->flags & 1)) {
                bx = (float)(DOC_ITEMS(doc)[p->nodes[0]].x >> 8);
                by = (float)(DOC_ITEMS(doc)[p->nodes[0]].y >> 8);
                med_446550(va, (float)(DOC_ITEMS(doc)[p->nodes[i]].x >> 8),
                           (float)(DOC_ITEMS(doc)[p->nodes[i]].y >> 8), 0.0f);
                med_446550(vb, bx, by, 0.0f);
                DrawLine3(va, vb, COLOR(p->color));
                DrawPathArrow(va, vb, COLOR(p->color), DOC_ITEMS(doc)[p->nodes[0]].unk50);
            }
        }
    }
}

/* 0x419e40 */
void DrawZones(char *doc)
{
    MedZone *z;
    MedVec q[4];
    int k, color;

    if (g_8498300 & 0x200000) {
        med_43d870(doc);
        for (k = 0; k < 100; k++) {
            z = &DOC_ZONES(doc)[k];
            if (z->used && IsItemVisible(doc, z->item)) {
                q[0].x = (float)(z->x0 >> 8);
                q[0].y = (float)(z->y0 >> 8);
                q[1].x = (float)(z->x1 >> 8);
                q[1].y = (float)(z->y0 >> 8);
                q[2].x = (float)(z->x1 >> 8);
                q[2].y = (float)(z->y1 >> 8);
                q[3].x = (float)(z->x0 >> 8);
                q[3].y = (float)(z->y1 >> 8);
                color = COLOR(z->color);
                DrawLine3(&q[0].x, &q[1].x, color);
                DrawLine3(&q[1].x, &q[2].x, color);
                DrawLine3(&q[2].x, &q[3].x, color);
                DrawLine3(&q[3].x, &q[0].x, color);
            }
        }
    }
}

/* 0x419f70 */
void DrawLinks(char *doc)
{
    MedItem *src, *dst, *it;
    float va[3], vb[3];
    int i, j, color;

    src = NULL;
    if (g_8498300 & 0x10) {
        for (i = 0; i < DOC_NITEMS(doc); i++) {
            it = &DOC_ITEMS(doc)[i];
            if (it->level == 0x178e) {
                color = 0x8f;
                src = it;
            } else if (it->level == 0x178f || it->level == 0x1790 || it->level == 0x1791) {
                color = 0xff0000;
                src = it;
            }
            if (src && src->link) {
                dst = NULL;
                for (j = 0; j < DOC_NITEMS(doc); j++) {
                    if (DOC_ITEMS(doc)[j].unk4 == src->link)
                        dst = &DOC_ITEMS(doc)[j];
                }
                if (dst) {
                    med_446550(va, (float)(src->x >> 8), (float)(src->y >> 8), 0.0f);
                    med_446550(vb, (float)(dst->x >> 8), (float)(dst->y >> 8), 0.0f);
                    DrawLine3(va, vb, color);
                    DrawPathArrow(va, vb, color, 8);
                    src = NULL;
                }
            }
        }
    }
}

/* 0x41a0d0 */
int FindColor(char *name)
{
    int i;

    for (i = 0; i < 23; i++) {
        if (!_stricmp(name, g_Colors[i].name))
            return i;
    }
    return 0;
}

/* 0x41a110 */
/* near: mode 1 swaps esi and edi (idx and the vertices), and retail pushes
 * the arguments of the first DrawLine3 between the stores of p1.x and p1.y.
 * A pointer for the strip (t = idx) is worse */
void DrawModelGpm(int x, int y, float c1, float s1, float c2, float s2, MedModel *m,
                  unsigned short *idx, int count, int mode, int first, int color, int scale)
{
    MedVec p1, q1, p0, p2, q2;
    float a0, b0, d0;
    MedVert2C *v;
    int i;

    if (!scale)
        scale = 0x10000;
    if (mode == 0) {
        v = (MedVert2C *)m->verts + first;
        for (i = 0; i < count; i += 3) {
            a0 = v[idx[i]].z;
            b0 = -v[idx[i]].y;
            d0 = -v[idx[i]].x;
            q1.x = v[idx[i + 1]].z;
            q1.y = -v[idx[i + 1]].y;
            q1.z = -v[idx[i + 1]].x;
            q2.x = v[idx[i + 2]].z;
            q2.y = -v[idx[i + 2]].y;
            q2.z = -v[idx[i + 2]].x;
            p0.x = (-(a0 * s1 * s2) - b0 * s1 * c2 - d0 * c1) * (scale / 256.0f) + x;
            p0.y = ((a0 * s2 + b0 * c2) * c1 - d0 * s1) * (scale / 256.0f) + y;
            p1.x = (-(q1.x * s1 * s2) - q1.y * s1 * c2 - q1.z * c1) * (scale / 256.0f) + x;
            p1.y = ((q1.x * s2 + q1.y * c2) * c1 - q1.z * s1) * (scale / 256.0f) + y;
            p2.x = (-(q2.x * s1 * s2) - q2.y * s1 * c2 - q2.z * c1) * (scale / 256.0f) + x;
            p2.y = ((q2.x * s2 + q2.y * c2) * c1 - q2.z * s1) * (scale / 256.0f) + y;
            if (p0.x != p1.x || p0.y != p1.y)
                DrawLine3(&p0.x, &p1.x, color);
            if (p1.x != p2.x || p1.y != p2.y)
                DrawLine3(&p1.x, &p2.x, color);
            if (p2.x != p0.x || p2.y != p0.y)
                DrawLine3(&p2.x, &p0.x, color);
        }
    } else if (mode == 1) {
        v = (MedVert2C *)m->verts + first;
        a0 = v[idx[0]].z;
        b0 = -v[idx[0]].y;
        d0 = -v[idx[0]].x;
        q1.x = v[idx[1]].z;
        q1.y = -v[idx[1]].y;
        q1.z = -v[idx[1]].x;
        p0.x = (-(a0 * s1 * s2) - b0 * s1 * c2 - d0 * c1) * (scale / 256.0f) + x;
        p0.y = ((a0 * s2 + b0 * c2) * c1 - d0 * s1) * (scale / 256.0f) + y;
        p1.x = ((q1.y * c2 - q1.x * s2) * s1 - q1.z * c1) * (scale / 256.0f) + x;
        p1.y = ((q1.x * s2 + q1.y * c2) * c1 - q1.z * s1) * (scale / 256.0f) + y;
        DrawLine3(&p0.x, &p1.x, color);
        for (i = 2; i < count; i++) {
            if (idx[2] != idx[1] && idx[1] != idx[0] && idx[0] != idx[2]) {
                a0 = v[idx[2]].z;
                b0 = -v[idx[2]].y;
                d0 = -v[idx[2]].x;
                p2.x = (-(a0 * s1 * s2) - b0 * s1 * c2 - d0 * c1) * (scale / 256.0f) + x;
                p2.y = ((a0 * s2 + b0 * c2) * c1 - d0 * s1) * (scale / 256.0f) + y;
                DrawLine3(&p2.x, &p1.x, color);
                DrawLine3(&p2.x, &p0.x, color);
                p0 = p1;
                p1 = p2;
            }
            idx++;
        }
    }
}

/* 0x41a630 */
/* near: in mode 1 retail pushes the arguments of the first DrawLine3
 * between the stores of p1.x and p1.y (6 blocks) */
void DrawModelGps(int x, int y, float c1, float s1, float c2, float s2, MedModel *m,
                  unsigned short *idx, int count, int mode, int first, int color, int scale)
{
    MedVec p1, q1, p0, p2, q2;
    float a0, b0, d0;
    MedVert30 *v, *w;
    int i;

    if (!scale)
        scale = 0x10000;
    if (mode == 0) {
        v = (MedVert30 *)m->verts + first;
        for (i = 0; i < count; i += 3) {
            w = &v[idx[i]];
            a0 = w->z;
            b0 = -w->y;
            d0 = -w->x;
            w = &v[idx[i + 1]];
            q1.x = w->z;
            q1.y = -w->y;
            q1.z = -w->x;
            w = &v[idx[i + 2]];
            q2.x = w->z;
            q2.y = -w->y;
            q2.z = -w->x;
            p0.x = (-(a0 * s1 * s2) - b0 * s1 * c2 - d0 * c1) * (scale / 256.0f) + x;
            p0.y = ((a0 * s2 + b0 * c2) * c1 - d0 * s1) * (scale / 256.0f) + y;
            p1.x = (-(q1.x * s1 * s2) - q1.y * s1 * c2 - q1.z * c1) * (scale / 256.0f) + x;
            p1.y = ((q1.x * s2 + q1.y * c2) * c1 - q1.z * s1) * (scale / 256.0f) + y;
            p2.x = (-(q2.x * s1 * s2) - q2.y * s1 * c2 - q2.z * c1) * (scale / 256.0f) + x;
            p2.y = ((q2.x * s2 + q2.y * c2) * c1 - q2.z * s1) * (scale / 256.0f) + y;
            if (p0.x != p1.x || p0.y != p1.y)
                DrawLine3(&p0.x, &p1.x, color);
            if (p1.x != p2.x || p1.y != p2.y)
                DrawLine3(&p1.x, &p2.x, color);
            if (p2.x != p0.x || p2.y != p0.y)
                DrawLine3(&p2.x, &p0.x, color);
        }
    } else if (mode == 1) {
        v = (MedVert30 *)m->verts + first;
        w = &v[idx[0]];
        a0 = w->z;
        b0 = -w->y;
        d0 = -w->x;
        w = &v[idx[1]];
        q1.x = w->z;
        q1.y = -w->y;
        q1.z = -w->x;
        p0.x = (-(a0 * s1 * s2) - b0 * s1 * c2 - d0 * c1) * (scale / 256.0f) + x;
        p0.y = ((a0 * s2 + b0 * c2) * c1 - d0 * s1) * (scale / 256.0f) + y;
        p1.x = ((q1.y * c2 - q1.x * s2) * s1 - q1.z * c1) * (scale / 256.0f) + x;
        p1.y = ((q1.x * s2 + q1.y * c2) * c1 - q1.z * s1) * (scale / 256.0f) + y;
        DrawLine3(&p0.x, &p1.x, color);
        for (i = 2; i < count; i++) {
            if (idx[2] != idx[1] && idx[1] != idx[0] && idx[0] != idx[2]) {
                w = &v[idx[2]];
                a0 = w->z;
                b0 = -w->y;
                d0 = -w->x;
                p2.x = (-(a0 * s1 * s2) - b0 * s1 * c2 - d0 * c1) * (scale / 256.0f) + x;
                p2.y = ((a0 * s2 + b0 * c2) * c1 - d0 * s1) * (scale / 256.0f) + y;
                DrawLine3(&p2.x, &p1.x, color);
                DrawLine3(&p2.x, &p0.x, color);
                p0 = p1;
                p1 = p2;
            }
            idx++;
        }
    }
}

/* 0x41ab40 */
/* near: as DrawModelGpm: mode 1 swaps esi and edi, and the pushes of
 * the first DrawLine3 are in another place (12 blocks) */
void DrawModelGpp(int x, int y, float c1, float s1, float c2, float s2, MedModel *m,
                  unsigned short *idx, int count, int mode, int first, int color, int scale)
{
    MedVec p1, q1, p0, p2, q2;
    float a0, b0, d0;
    MedVert3C *v, *w;
    int i;

    if (!scale)
        scale = 0x10000;
    if (mode == 0) {
        v = (MedVert3C *)m->verts + first;
        for (i = 0; i < count; i += 3) {
            w = &v[idx[i]];
            a0 = w->y;
            b0 = -w->z;
            d0 = -w->x;
            w = &v[idx[i + 1]];
            q1.x = w->y;
            q1.y = -w->z;
            q1.z = -w->x;
            w = &v[idx[i + 2]];
            q2.x = w->y;
            q2.y = -w->z;
            q2.z = -w->x;
            p0.x = (-(a0 * s1 * s2) - b0 * s1 * c2 - d0 * c1) * (scale / 256.0f) + x;
            p0.y = ((a0 * s2 + b0 * c2) * c1 - d0 * s1) * (scale / 256.0f) + y;
            p1.x = (-(q1.x * s1 * s2) - q1.y * s1 * c2 - q1.z * c1) * (scale / 256.0f) + x;
            p1.y = ((q1.x * s2 + q1.y * c2) * c1 - q1.z * s1) * (scale / 256.0f) + y;
            p2.x = (-(q2.x * s1 * s2) - q2.y * s1 * c2 - q2.z * c1) * (scale / 256.0f) + x;
            p2.y = ((q2.x * s2 + q2.y * c2) * c1 - q2.z * s1) * (scale / 256.0f) + y;
            if (p0.x != p1.x || p0.y != p1.y)
                DrawLine3(&p0.x, &p1.x, color);
            if (p1.x != p2.x || p1.y != p2.y)
                DrawLine3(&p1.x, &p2.x, color);
            if (p2.x != p0.x || p2.y != p0.y)
                DrawLine3(&p2.x, &p0.x, color);
        }
    } else if (mode == 1) {
        v = (MedVert3C *)m->verts + first;
        w = &v[idx[0]];
        a0 = w->y;
        b0 = -w->z;
        d0 = -w->x;
        w = &v[idx[1]];
        q1.x = w->y;
        q1.y = -w->z;
        q1.z = -w->x;
        p0.x = (-(a0 * s1 * s2) - b0 * s1 * c2 - d0 * c1) * (scale / 256.0f) + x;
        p0.y = ((a0 * s2 + b0 * c2) * c1 - d0 * s1) * (scale / 256.0f) + y;
        p1.x = ((q1.y * c2 - q1.x * s2) * s1 - q1.z * c1) * (scale / 256.0f) + x;
        p1.y = ((q1.x * s2 + q1.y * c2) * c1 - q1.z * s1) * (scale / 256.0f) + y;
        DrawLine3(&p0.x, &p1.x, color);
        for (i = 2; i < count; i++) {
            if (idx[2] != idx[1] && idx[1] != idx[0] && idx[0] != idx[2]) {
                w = &v[idx[2]];
                a0 = w->y;
                b0 = -w->z;
                d0 = -w->x;
                p2.x = (-(a0 * s1 * s2) - b0 * s1 * c2 - d0 * c1) * (scale / 256.0f) + x;
                p2.y = ((a0 * s2 + b0 * c2) * c1 - d0 * s1) * (scale / 256.0f) + y;
                DrawLine3(&p2.x, &p1.x, color);
                DrawLine3(&p2.x, &p0.x, color);
                p0 = p1;
                p1 = p2;
            }
            idx++;
        }
    }
}

void DrawModelGpm(int x, int y, float c1, float s1, float c2, float s2, MedModel *m,
                  unsigned short *idx, int count, int mode, int first, int color, int scale);
void DrawModelGps(int x, int y, float c1, float s1, float c2, float s2, MedModel *m,
                  unsigned short *idx, int count, int mode, int first, int color, int scale);
void DrawModelGpp(int x, int y, float c1, float s1, float c2, float s2, MedModel *m,
                  unsigned short *idx, int count, int mode, int first, int color, int scale);
void DrawModelLists(int x, int y, int angle, int pitch, MedModel *m, MedLod *lod, int color, int scale);

/* 0x41b060 */
/* near: retail does the fcos of angle before the test of lod->parts */
void Map2DDrawModel(int x, int y, int angle, int pitch, MedModel *m, MedLod *lod, int color, int scale)
{
    float c2, s1, c1, s2;
    double r;
    MedPart *e;
    MedPrimList *g;
    MedPrim *p;
    unsigned short *idx;
    int kind, k;

    if (!scale)
        scale = 0x10000;
    r = -angle * (3.14159 / 180.0);
    c1 = (float)cos(r);
    s1 = (float)sin(r);
    pitch = 90 - pitch;
    r = pitch * (3.14159 / 180.0);
    c2 = (float)cos(r);
    s2 = (float)sin(r);
    if (!lod->parts[0].lists || !lod->parts[0].lists->n0)
        lod = m->lod[0];
    if (!lod) {
        DrawIconCross(x, y, angle, 10.0f, 0xff8f00);
        return;
    }
    if (!lod->parts[0].lists) {
        DrawModelLists(x, y, angle, pitch, m, lod, color, scale);
        return;
    }
    if (m->magic[0] == 'G' && m->magic[1] == 'P' && m->magic[2] == 'M')
        kind = 1;
    if (m->magic[0] == 'G' && m->magic[1] == 'P' && m->magic[2] == 'S')
        kind = 2;
    if (m->magic[0] == 'G' && m->magic[1] == 'P' && m->magic[2] == 'P')
        kind = 3;
    for (e = lod->parts; e < lod->parts + lod->nparts; e++) {
        for (g = e->lists; g < e->lists + 1; g++) {
            p = g->prims0;
            idx = p->idx;
            for (k = 0; k < g->n0; k++) {
                switch (kind) {
                case 1:
                    DrawModelGpm(x, y, c1, s1, c2, s2, m, idx, p->count, p->mode, p->first, color, scale);
                    break;
                case 2:
                    DrawModelGps(x, y, c1, s1, c2, s2, m, idx, p->count, p->mode, p->first, color, scale);
                    break;
                case 3:
                    DrawModelGpp(x, y, c1, s1, c2, s2, m, idx, p->count, p->mode, p->first, color, scale);
                    break;
                }
                p = (MedPrim *)(idx + p->count);
                idx = p->idx;
            }
            p = g->prims1;
            idx = p->idx;
            for (k = 0; k < g->n1; k++) {
                switch (kind) {
                case 1:
                    DrawModelGpm(x, y, c1, s1, c2, s2, m, idx, p->count, p->mode, p->first, color, scale);
                    break;
                case 2:
                    DrawModelGps(x, y, c1, s1, c2, s2, m, idx, p->count, p->mode, p->first, color, scale);
                    break;
                case 3:
                    DrawModelGpp(x, y, c1, s1, c2, s2, m, idx, p->count, p->mode, p->first, color, scale);
                    break;
                }
                p = (MedPrim *)(idx + p->count);
                idx = p->idx;
            }
        }
    }
}

/* 0x41b420 */
/* near: retail keeps lists in esi and reads *lists again (ours keeps *lists
 * in a register), thus other registers and ebx saved late */
void DrawModelLists(int x, int y, int angle, int pitch, MedModel *m, MedLod *lod, int color, int scale)
{
    float s1, c1, c2, s2;
    double r;
    MedPrimList **lists;
    MedPrimList *g;
    MedPrim2 *p;
    unsigned short *idx;
    int kind, k;

    kind = 0;
    if (!scale)
        scale = 0x10000;
    angle += 180;
    r = -angle * (3.14159 / 180.0);
    c1 = (float)cos(r);
    s1 = (float)sin(r);
    r = (90 - pitch) * (3.14159 / 180.0);
    c2 = (float)cos(r);
    s2 = (float)sin(r);
    if (!lod->parts[0].lists || !lod->parts[0].lists->n0)
        lod = m->lod[0];
    if (!lod) {
        DrawIconCross(x, y, angle, 10.0f, 0xff8f00);
        return;
    }
    lists = lod->lists;
    if (!*lists) {
        DrawIconCross(x, y, angle, 10.0f, 0xff8f00);
        return;
    }
    if (m->magic[0] == 'G' && m->magic[1] == 'P' && m->magic[2] == 'M')
        kind = 1;
    if (m->magic[0] == 'G' && m->magic[1] == 'P' && m->magic[2] == 'S')
        kind = 2;
    if (m->magic[0] == 'G' && m->magic[1] == 'P' && m->magic[2] == 'P')
        kind = 3;
    for (g = *lists; g < *lists + 1; g++) {
        p = (MedPrim2 *)g->prims0;
        idx = p->idx;
        for (k = 0; k < g->n0; k++) {
            switch (kind) {
            case 1:
                DrawModelGpm(x, y, c1, s1, c2, s2, m, idx, p->count, p->mode, p->first, color, scale);
                break;
            case 2:
                DrawModelGps(x, y, c1, s1, c2, s2, m, idx, p->count, p->mode, p->first, color, scale);
                break;
            case 3:
                DrawModelGpp(x, y, c1, s1, c2, s2, m, idx, p->count, p->mode, p->first, color, scale);
                break;
            }
            p = (MedPrim2 *)(idx + p->count);
            idx = p->idx;
        }
        idx = ((MedPrim2 *)g->prims1)->idx;
        for (k = 0; k < g->n1; k++) {
            p = (MedPrim2 *)g->prims0;
            switch (kind) {
            case 1:
                DrawModelGpm(x, y, c1, s1, c2, s2, m, idx, p->count, p->mode, p->first, color, scale);
                break;
            case 2:
                DrawModelGps(x, y, c1, s1, c2, s2, m, idx, p->count, p->mode, p->first, color, scale);
                break;
            case 3:
                DrawModelGpp(x, y, c1, s1, c2, s2, m, idx, p->count, p->mode, p->first, color, scale);
                break;
            }
            idx = ((MedPrim2 *)(idx + p->count))->idx;
        }
    }
}

/* A tile of the tile manager (12 bytes) */
typedef struct MedTile {
    int x, y;               /* 24.8 fixed point */
    unsigned char image;    /* 0x8 */
    unsigned char flags;    /* 0x9: 1 and 2 mirror, 4 turns */
    unsigned short layer;   /* 0xa */
} MedTile;

void *med_425760(void *list, int image); // 0x425760 (e05): the image of a tile

/* 0x41b7a0 */
/* near: retail keeps x and the pixel pointer in stack slots and negates step in the loops */
void DrawTile(void *list, int i)
{
    MedTile *t;
    int (*pix)[64];
    int *row;
    int *p;
    int step, sx, sy, x, y, u, u2, v, v2, a, b, c;
    unsigned char fl;
    char *doc;

    doc = med_425ae0();
    if (!list)
        return;
    t = (MedTile *)med_425730(list, i);
    if (!t)
        return;
    pix = med_425760(list, t->image);
    if (!pix)
        return;
    step = (int)(0.015625f / g_ViewZoom * 8192.0f);
    pix = *(int (**)[64])pix;
    sx = (int)((int)(((t->x >> 8) - g_4bd958 - 0x800) * g_ViewZoom) * g_ViewScale + g_CenterX);
    sy = (int)(g_CenterY - (int)(((t->y >> 8) - g_4bd95c + 0x800) * g_ViewZoom) * g_ViewScale);
    row = (int *)MED_BMP(med_425ae0())->unk0 + MED_BMP(med_425ae0())->w * sy + sx;
    v = 0;
    v2 = 0x80000;
    for (y = sy; v2 > 0; y++) {
        p = row;
        if (y >= 0 && y < MED_BMP(med_425ae0())->h) {
            u = 0;
            u2 = 0x80000;
            for (x = sx; u2 > 0; x++) {
                if (x >= 0 && x < MED_BMP(med_425ae0())->w) {
                    fl = t->flags;
                    a = v;
                    if (fl & 2)
                        a = v2;
                    b = u;
                    if (fl & 1)
                        b = u2;
                    if (fl & 4) {
                        c = b;
                        b = a;
                        a = 0x80000 - c;
                    }
                    c = pix[a >> 13][b >> 13];
                    if (c & 0xff000000)
                        *p = c & 0xffffff;
                }
                p++;
                u += step;
                u2 -= step;
            }
        }
        v += step;
        v2 -= step;
        row += MED_BMP(med_425ae0())->w;
    }
}

/* A vertex of a part (8 bytes, 8.8 fixed point) */
typedef struct MedPartVert {
    short x, y, z, pad;
} MedPartVert;

/* A face of a part (0x2c bytes) */
typedef struct MedPartFace {
    short idx[3];
    char pad6[0x2c - 6];
} MedPartFace;

/* A part (0x80 bytes) */
typedef struct MedShapePart {
    char pad0[8];
    MedPartVert *verts;     /* 0x8 */
    int nfaces;             /* 0xc */
    MedPartFace *faces;     /* 0x10 */
    char pad14[0x80 - 0x14];
} MedShapePart;

/* The parts of a model (model+0x84) */
typedef struct MedShape {
    char pad0[0x48];
    int nparts;             /* 0x48 */
    MedShapePart *parts;    /* 0x4c */
} MedShape;

/* 0x41b9e0 */
/* near: retail loads c1 and s1 before q0.z and q1.z (the order of the
 * operands of the two products does not change it), and the fcos before
 * the shl of nparts */
void DrawModelParts(int x, int y, int angle, int pitch, MedModel *m, MedShape *sh, int color, int scale)
{
    float s2, c2;
    MedVec p1, p0, p2, q0, q1;
    float c1, s1;
    MedVec q2;
    double r;
    MedShapePart *e;
    MedPartFace *f;
    int k;

    if (!sh) {
        DrawIconCross(x, y, angle, 10.0f, 0xff0000);
        return;
    }
    if (!scale)
        scale = 0x10000;
    r = -angle * (3.14159 / 180.0);
    c1 = (float)cos(r);
    s1 = (float)sin(r);
    r = (90 - pitch) * (3.14159 / 180.0);
    c2 = (float)cos(r);
    s2 = (float)sin(r);
    for (e = sh->parts; e < sh->parts + sh->nparts; e++) {
        f = e->faces;
        for (k = 0; k < e->nfaces; k++) {
            if (f->idx[0] != f->idx[1] && f->idx[1] != f->idx[2] && f->idx[2] != f->idx[0]) {
                q0.x = e->verts[f->idx[0]].x / 256.0f;
                q0.z = e->verts[f->idx[0]].y / 256.0f;
                q0.y = e->verts[f->idx[0]].z / -256.0f;
                p0.x = (-(q0.x * s2 * s1) - q0.y * c2 * s1 - q0.z * c1) * (scale / 256.0f) + x;
                p0.y = ((q0.y * c2 + q0.x * s2) * c1 - q0.z * s1) * (scale / 256.0f) + y;
                q1.x = e->verts[f->idx[1]].x / 256.0f;
                q1.z = e->verts[f->idx[1]].y / 256.0f;
                q1.y = e->verts[f->idx[1]].z / -256.0f;
                p1.x = (-(q1.x * s2 * s1) - q1.y * c2 * s1 - q1.z * c1) * (scale / 256.0f) + x;
                p1.y = ((q1.y * c2 + q1.x * s2) * c1 - q1.z * s1) * (scale / 256.0f) + y;
                q2.x = e->verts[f->idx[2]].x / 256.0f;
                q2.z = e->verts[f->idx[2]].y / 256.0f;
                q2.y = e->verts[f->idx[2]].z / -256.0f;
                p2.x = (-(q2.x * s2 * s1) - q2.y * c2 * s1 - q2.z * c1) * (scale / 256.0f) + x;
                p2.y = ((q2.y * c2 + q2.x * s2) * c1 - q2.z * s1) * (scale / 256.0f) + y;
                if (p0.x != p1.x || p0.y != p1.y)
                    DrawLine3(&p0.x, &p1.x, color);
                if (p1.x != p2.x || p1.y != p2.y)
                    DrawLine3(&p1.x, &p2.x, color);
                if (p2.x != p0.x || p2.y != p0.y)
                    DrawLine3(&p2.x, &p0.x, color);
            }
            f++;
        }
    }
}
