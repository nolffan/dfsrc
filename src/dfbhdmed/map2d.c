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
void med_446550(float *v, float x, float y, float z); // 0x446550 (e12): sets a vector
void med_4465a0(float *a, float *b, float *out); // 0x4465a0 (e12): out = a - b

/* Globals of other ranges */
extern int g_8498300; // 0x8498300: the display flags
extern float g_849830c; // 0x849830c: the zoom of the 2D map
extern int g_8498310; // 0x8498310: the position of the 2D view (x, y, z)
extern int g_8498314; // 0x8498314
extern int g_8498318; // 0x8498318
extern int g_849831c; // 0x849831c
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
int med_419820(char *doc, int i);
void med_418ef0(char *doc, int i, int sel);
void med_4196f0(char *doc, int a, int b, int c, int d, int e);
void med_4198d0(void);
void med_41b7a0(void *list, int i);

#define SWAP(a, b) { a ^= b; b ^= a; a ^= b; }

/* 0x416df0 */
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
                            med_41b7a0(list, i);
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
            if (med_419820(doc, i))
                med_418ef0(doc, i, 0);
        }
    }
    med_4196f0(doc, 1, 0, 0, 0, 1);
    med_41e460();
    med_4198d0();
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

/* 0x418810 */
/* near: FP store scheduling, the store of size and of fx */
void DrawIconCircle(int x, int y, int angle, float size, int color)
{
    float fy;
    int a;
    float c, fx, s;
    MedVec out[45], pts[45];
    double r;
    int i;

    a = 10;
    size = (float)(size * 256.0);
    pts[0].y = pts[0].x = size;
    r = 0 * (3.14159 / 180.0);
    c = (float)cos(r);
    s = (float)sin(r);
    fx = (float)x;
    out[0].x = c * pts[0].x - s * pts[0].y + fx;
    fy = (float)y;
    out[0].y = s * pts[0].x + c * pts[0].y + fy;
    for (i = 1; i < 36; i++) {
        r = a * (3.14159 / 180.0);
        pts[i].x = size;
        pts[i].y = size;
        c = (float)cos(r);
        s = (float)sin(r);
        out[i].x = c * pts[i].x - s * pts[i].y + fx;
        out[i].y = s * pts[i].x + c * pts[i].y + fy;
        DrawLine3(&out[i - 1].x, &out[i].x, color);
        a += 10;
    }
    DrawLine3(&out[35].x, &out[0].x, color);
}
