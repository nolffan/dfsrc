// view3dwnd.c -- the 3D view of the mission editor: the window "view3D",
// its camera, the drawing of the map items in 3D, and its window
// procedure.
// Reconstructed for dfsrc from dfbhdmed.exe (0x44be60..0x451340, part of
// the file; the functions before 0x44be60 are in another range).

#include <windows.h>
#include <math.h>

// The state of the 3D view (one block; the offsets are those of retail).
typedef struct VIEW3D {
    int keys[256];              // 0x000: the keys that are down (VK_*)
    int f400;                   // 0x400
    int f404;                   // 0x404: make the window
    int active;                 // 0x408
    HWND hParent;               // 0x40c
    HWND hWnd;                  // 0x410
    HDC hDC;                    // 0x414
    HINSTANCE hInstance;        // 0x418
    char *doc;                  // 0x41c: the document of the view
    int f420;                   // 0x420
    int width;                  // 0x424
    int height;                 // 0x428
    int x;                      // 0x42c
    int y;                      // 0x430
    char *f434;                 // 0x434
    int yaw;                    // 0x438: degrees
    int pitch;                  // 0x43c: degrees
    int orgX;                   // 0x440: the origin of the view
    int orgY;                   // 0x444
    int orgZ;                   // 0x448
    int camZ;                   // 0x44c
    int camX;                   // 0x450
    int camY;                   // 0x454
    int posZ;                   // 0x458
    int posX;                   // 0x45c
    int posY;                   // 0x460
    int zoom;                   // 0x464
    int f468;                   // 0x468: all areas are selected
    int terrain;                // 0x46c: draw the ground
    int f470;                   // 0x470
    int f474;                   // 0x474
    int zones;                  // 0x478: draw the zones
    int f47c;                   // 0x47c: less detail
    int f480;                   // 0x480
    int f484;                   // 0x484
    int downX;                  // 0x488: the place of the last button down
    int downY;                  // 0x48c
    int mouseX;                 // 0x490: the place of the mouse
    int mouseY;                 // 0x494
    int upX;                    // 0x498: the place of the last button up
    int upY;                    // 0x49c
    int lbutton;                // 0x4a0: the left button is down
    int rbutton;                // 0x4a4: the right button is down
    int sel;                    // 0x4a8: the selected area
    struct MODEL *m4ac;         // 0x4ac
    struct MODEL *m4b0;         // 0x4b0: the models of the areas
    struct MODEL *m4b4;         // 0x4b4
    struct MODEL *m4b8;         // 0x4b8
    struct MODEL *m4bc;         // 0x4bc
    struct MODEL *m4c0;         // 0x4c0
    struct MODEL *m4c4;         // 0x4c4
    struct MODEL *m4c8;         // 0x4c8: the default model
} VIEW3D;

// A model of the 3D view, with its levels of detail.
typedef struct VERT {
    short x, y, z, w;
} VERT;

typedef struct FACE {
    short idx[3];               // 0x00: the vertices
    char _pad06[0x2c - 6];
} FACE;

// A mesh of a model (0x80 bytes).
typedef struct MESH {
    int f00;                    // 0x00
    int f04;                    // 0x04
    VERT *verts;                // 0x08
    int nfaces;                 // 0x0c
    FACE *faces;                // 0x10
    char _pad14[0x80 - 0x14];
} MESH;

typedef struct MODEL {
    char _pad00[0x48];
    int nmeshes;                // 0x48
    MESH *meshes;               // 0x4c
    char _pad50[0x64 - 0x50];
    int radius;                 // 0x64: 16.16
    char _pad68[0x84 - 0x68];
    int f84;                    // 0x84
    char _pad88[0x90 - 0x88];
    int lod0;                   // 0x90
    int lod3;                   // 0x94: zoom < 0x400
    int lod2;                   // 0x98: zoom < 0x100
    int lod1;                   // 0x9c: zoom < 0x40
} MODEL;

// An area of the mission (0x17c bytes, at doc + 0x15c1380).
typedef struct AREA {
    int type;                   // 0x00
    int f04;                    // 0x04
    int kind;                   // 0x08
    int x;                      // 0x0c
    int y;                      // 0x10
    int z;                      // 0x14
    int rotA;                   // 0x18
    int rotB;                   // 0x1c
    char _pad20[0x4c - 0x20];
    int zone;                   // 0x4c
    char _pad50[0xd8 - 0x50];
    int def;                    // 0xd8: the index of its definition
    char _paddc[0x128 - 0xdc];
    int height;                 // 0x128
    char _pad12c[0x17c - 0x12c];
} AREA;

// The document (only the fields that this file uses).
typedef struct DOC {
    char _pad0[0x15c137c];
    int nareas;                 // 0x15c137c
    AREA areas[1];              // 0x15c1380
} DOC;

// A zone of the mission (0x138 bytes): a box.
typedef struct ZONE {
    int used;                   // 0x00
    int f04;                    // 0x04
    int x0, y0, x1, y1, z0, z1; // 0x08
    char _pad20[0x138 - 0x20];
} ZONE;

#define DOC_AREA(d) (((DOC *)(d))->areas)
#define DOC_ZONE(d) ((ZONE *)((d) + 0x1947014))
#define DOC_NAREAS(d) (((DOC *)(d))->nareas)
#define DOC_NSEL(d) (*(int *)((d) + 0x18b0500))
#define DOC_SEL(d) ((int *)((d) + 0x18b0504))

// The selection of the application (0x8498380 + 0x764ccc).
#define APP_NSEL(app) (*(int *)((app) + 0x764ccc))
#define APP_SEL(app) ((int *)((app) + 0x764cd0))

// The definitions of the objects (0x358 bytes each).
typedef struct OBJDEF {
    char _pad00[0x9c];
    MODEL *model;               // 0x9c
    char _pada0[0x358 - 0xa0];
} OBJDEF;
extern OBJDEF *g_8c082c0;                               // 0x8c082c0
#define OBJDEF_MODEL(i) (g_8c082c0[i].model)

// The documents (missions) of the editor (other ranges).
extern char g_38a25a0[][0x1951ec8];                     // 0x38a25a0
extern int g_849833c;                                   // 0x849833c: the current document

char *GetMed(void);                                 // 0x425ae0: the block of the application (0x8498380)
void med_RestoreSelection(char *app, char *doc);                  // 0x42e1a0
void med_SaveSelection(char *app, char *doc, int sel);         // 0x42e100
void MedBuildAreas(char *doc);                             // 0x43d870
int GroundHeight(char *doc, int x, int y);                // 0x424f90: the height of the ground
void DrawBox(VIEW3D *v, int x0, int y1, int x1, int y0, int z1, int z0, int color); // 0x447090
void DrawItemCylinder(VIEW3D *v, int area, int x, int y, int z0, int z1, int color); // 0x446bf0
void DrawModelMarks(VIEW3D *v, int x, int y, int z, float yaw, float pitch, float a, float b,
    MODEL *m, int color);                               // 0x44aaa0
void DrawModel(VIEW3D *v, int area, int x, int y, int z, float yaw, float pitch, float a,
    float b, MODEL *m, int lod, int color, int ax, int ay, int az); // 0x44a6c0
void DrawGpmModel(VIEW3D *v, int area, int x, int y, int z, float yaw, float pitch, float a,
    float b, MODEL *m, int lod, int color, int ax, int ay, int az); // 0x448f50
void View3DKeys(VIEW3D *v, short mods);                 // 0x44fe60
void med_42abf0(int f);                                 // 0x42abf0
void med_Update3DView(char *app, int f);                      // 0x42eab0
void med_SaveUndoMove(char *app, int dx, int dy, int dz, int flag, int f); // 0x42dd40: move the selection
void med_SaveUndoRotate(char *app, int angle, int flag);        // 0x42d6f0: rotate the selection
void MedClearSelection(char *doc);                             // 0x43d240: clear the selection
void MedSelectItem(char *doc, int item);                   // 0x43d280: select an item
void med_Redo(char *app);                             // 0x42e200
void med_Undo(char *app);                             // 0x42e640
extern unsigned int g_8498300;                          // 0x8498300: the options of the editor
void surf_Clear(char *a, int b);                        // 0x444900
extern LRESULT (*g_8498224)(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam); // 0x8498224
void DrawWater(VIEW3D *v);                             // 0x448790
void DrawSelAxes(VIEW3D *v);                             // 0x447ff0
void View3DDrawGround(VIEW3D *v, int x, int y, int z, float yaw, float pitch, int r, int lod); // 0x44d970
void DrawLine(VIEW3D *v, int x0, int y0, int x1, int y1, int color); // 0x448c90: draw a line
struct MODEL *LoadGpmModel(char *name, int *n);           // 0x4439b0: load a model (.3di)
extern char g_4bd950[];                                 // 0x4bd950: the title of the view
void SetView(VIEW3D *v, int x, int y, int z, float yaw, float pitch, float ra, float rb,
    int color, int ax, int ay, int az, int f);          // 0x4465d0
void DrawLine3D(float *p0, float *p1);                  // 0x4467a0: draw a line
void View3DDrawModel(VIEW3D *v, int x, int y, int z, float yaw, float pitch, float a, float b,
    MODEL *m, int lod, int color, int ax, int ay, int az);
void View3DDrawModel2(VIEW3D *v, int x, int y, int z, float yaw, float pitch, float a, float b,
    MODEL *m, int lod, int color, int ax, int ay, int az);

void View3DKill(VIEW3D *v);                             // 0x44fa80
int View3DCreate(VIEW3D *v, char *title);               // 0x44fb90
LRESULT CALLBACK View3DProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam); // 0x451340

// The place of a vertex of the mesh, turned and moved into the view.
#define VTRANSFORM(p, k) \
    pv = &mesh->verts[k]; \
    a = -pv->y * 0.00390625f; \
    b = pv->z * 0.00390625f; \
    c = pv->x * 0.00390625f; \
    p[2] = b * sb * sa + a * ca - c * cb * sa + ex + fx; \
    p[1] = b * cb + c * sb + ez + fz; \
    p[0] = a * sa - b * sb * ca + c * cb * ca + ey + fy

// near: the code and registers are the same; only the schedule of the
// last vertex differs: here VC6 moves the two pushes of the first
// DrawLine3D call up into the computation of the last vertex. The sine
// and cosine of the yaw in locals give retail's order of loads (camZ,
// camX after the fsin/fcos). Tried: p2, p1, p0 as the order of the
// arrays (the same schedule, other slots).
// 0x44d590: draw the edges of the faces of a model (wire frame).
void View3DDrawModel2(VIEW3D *v, int x, int y, int z, float yaw, float pitch, float ra, float rb,
    MODEL *m, int lod, int color, int ax, int ay, int az)
{
    float sa, ca, cb, sb, sy, cy;
    float fx, ez, fz, ey, fy, ex;
    float p1[3], p0[3], p2[3];
    float a, b, c;
    MESH *mesh;
    FACE *f;
    VERT *pv;
    int i;

    sa = (float)sin(ra);
    ca = (float)cos(ra);
    sb = (float)sin(rb);
    cb = (float)cos(rb);
    fx = x * 1.52587890625e-05f;
    fy = y * 1.52587890625e-05f;
    fz = z * 1.52587890625e-05f;
    sy = (float)sin(yaw);
    cy = (float)cos(yaw);
    ex = v->camZ * sy * -1.52587890625e-05f - v->camX * cy * 1.52587890625e-05f;
    ey = v->camX * sy * 1.52587890625e-05f - v->camZ * cy * 1.52587890625e-05f;
    ez = v->camY * 1.52587890625e-05f;
    if (!m)
        return;
    SetView(v, x, y, z, yaw, pitch, ra, rb, color, ax, ay, az, 0);
    for (mesh = m->meshes; mesh < m->meshes + m->nmeshes; mesh++) {
        for (i = 0, f = mesh->faces; i < mesh->nfaces; i++, f++) {
            VTRANSFORM(p0, f->idx[0]);
            VTRANSFORM(p1, f->idx[1]);
            VTRANSFORM(p2, f->idx[2]);
            DrawLine3D(p0, p1);
            DrawLine3D(p1, p2);
            DrawLine3D(p2, p0);
        }
    }
}

// near: 5034 of 5432 bytes. Retail stores the four screen values (fsts,
// fstps) and loads them again before the test of f480; here VC6 keeps
// them on the FPU stack. Retail also does not use a[1] * c2 again for b
// (it keeps b[1] * c2 out of the loop). Tried: x0..y1 scaled in place
// (shorter), the values in an array (shorter), one call for both cases.
// 0x44d970: draw the ground around the point (x, y) as a grid of lines.
// r is the half size of the grid in cells of 0x10000; with lod > 0 each
// edge of a cell has lod parts, with lod < 1 a line spans 1 - lod cells.
#define GROUND_K 1.52587890625e-05f
#define GROUND_H(px, py) \
    (GroundHeight(v->doc, (px) + v->orgX + x, (py) + v->orgY + y) * GROUND_K + ez + fz)
#define GROUND_LINE() \
    x0 = (a[1] * c2 - a[0] * s2) * (zoom * 0.00390625f) + cx; \
    y0 = (a[1] * sp * s2 - a[2] * cp + a[0] * sp * c2) * (zoom * 0.00390625f) + cy; \
    x1 = (b[1] * c2 - b[0] * s2) * (zoom * 0.00390625f) + cx; \
    y1 = (b[1] * sp * s2 - b[2] * cp + b[0] * sp * c2) * (zoom * 0.00390625f) + cy; \
    if (v->f480) \
        DrawLine(v, (int)(x0 * 0.5f), (int)(y0 * 0.5f), (int)(x1 * 0.5f), (int)(y1 * 0.5f), color); \
    else \
        DrawLine(v, (int)x0, (int)y0, (int)x1, (int)y1, color)

/* The same with the depth of the two ends: in perspective (f480) the
 * ends are divided by 2048 / depth. */
#define GROUND_LINE_P() \
    x0 = (a[1] * c2 - a[0] * s2) * (zoom * 0.00390625f) + cx; \
    y0 = (a[1] * sp * s2 - a[2] * cp + a[0] * sp * c2) * (zoom * 0.00390625f) + cy; \
    w0 = (a[1] * cp * s2 - a[0] * cp * s2) * (zoom * 0.00390625f) + 1024.0f; \
    x1 = (b[1] * c2 - b[0] * s2) * (zoom * 0.00390625f) + cx; \
    y1 = (b[1] * sp * s2 - b[2] * cp + b[0] * sp * c2) * (zoom * 0.00390625f) + cy; \
    w1 = (b[1] * cp * s2 - b[0] * cp * s2) * (zoom * 0.00390625f) + 1024.0f; \
    if (v->f480) \
        DrawLine(v, (int)(x0 / (2048.0f / w0)), (int)(y0 / (2048.0f / w0)), \
            (int)(x1 / (2048.0f / w1)), (int)(y1 / (2048.0f / w1)), color); \
    else \
        DrawLine(v, (int)x0, (int)y0, (int)x1, (int)y1, color)

void View3DDrawGround(VIEW3D *v, int x, int y, int z, float yaw, float pitch, int r, int lod)
{
    float step = 1.0f / lod;
    int zoom = v->zoom;
    int cx = v->width >> 1;
    int cy = v->height >> 1;
    float fx = x * GROUND_K;
    float fy = y * GROUND_K;
    float fz = (z - GroundHeight(v->doc, v->orgX + x, v->orgY + y)) * GROUND_K;
    float ex, ey, ez;
    float s2, c2, sp, cp;
    float a[3], b[3];
    float x0, y0, w0, x1, y1, w1;
    float xi, yj, t;
    int color;
    int i, j, k;

    ex = v->camZ * (float)sin(yaw) * -GROUND_K - v->camX * (float)cos(yaw) * GROUND_K;
    ey = (v->camX * (float)sin(yaw) + v->camZ * (float)cos(yaw)) * GROUND_K;
    ez = v->camY * GROUND_K;
    if (pitch > 0)
        color = v->f47c ? 0xcccc77 : 0x888844;
    else
        color = v->f47c ? 0x88ff88 : 0x11ee11;
    s2 = (float)sin(yaw + 1.57077);
    c2 = (float)cos(yaw + 1.57077);
    sp = (float)sin(pitch);
    cp = (float)cos(pitch);
    if (r <= 0)
        r = 1;

    for (j = -r; j < r; ) {
        yj = (float)j + ey + fy;
        for (i = -r; i < r; ) {
            /* the edge along x */
            a[1] = yj;
            xi = (float)i + ex + fx;
            a[0] = xi;
            a[2] = GROUND_H(i << 16, j << 16);
            if (lod > 0) {
                b[1] = yj;
                k = 1;
                do {
                    t = k * step;
                    b[0] = (float)i + t + ex + fx;
                    b[2] = GROUND_H((i << 16) - (int)(t * -65536.0f), j << 16);
                    GROUND_LINE();
                    a[2] = b[2];
                    a[0] = b[0];
                    a[1] = b[1];
                } while (k++ < lod);
            } else {
                b[1] = yj;
                b[0] = (1 - lod) + (float)i + ex + fx;
                b[2] = GROUND_H((i + 1 - lod) << 16, j << 16);
                GROUND_LINE_P();
            }
            /* the edge along y */
            a[0] = xi;
            a[1] = yj;
            a[2] = GROUND_H(i << 16, j << 16);
            if (lod > 0) {
                b[0] = xi;
                k = 1;
                do {
                    t = k * step;
                    b[1] = (float)j + t + ey + fy;
                    b[2] = GROUND_H(i << 16, (j << 16) - (int)(t * -65536.0f));
                    GROUND_LINE();
                    a[2] = b[2];
                    a[0] = b[0];
                    a[1] = b[1];
                } while (k++ < lod);
            } else {
                b[0] = xi;
                b[1] = (1 - lod) + (float)j + ey + fy;
                b[2] = GROUND_H(i << 16, (j + 1 - lod) << 16);
                GROUND_LINE_P();
            }
            if (lod < 1)
                i += 1 - lod;
            else
                i++;
        }
        /* the last edge along y */
        xi = (float)i + ex + fx;
        a[0] = xi;
        a[1] = yj;
        a[2] = GROUND_H(i << 16, j << 16);
        if (lod > 0) {
            b[0] = xi;
            k = 1;
            do {
                t = k * step;
                b[1] = (float)j + t + ey + fy;
                b[2] = GROUND_H(i << 16, (j << 16) - (int)(t * -65536.0f));
                GROUND_LINE();
                a[2] = b[2];
                a[0] = b[0];
                a[1] = b[1];
            } while (k++ < lod);
        } else {
            b[0] = xi;
            b[1] = (1 - lod) + (float)j + ey + fy;
            b[2] = GROUND_H(i << 16, (j + 1 - lod) << 16);
            GROUND_LINE_P();
        }
        if (lod < 1)
            j += 1 - lod;
        else
            j++;
    }
    /* the last edge along x */
    yj = (float)j + ey + fy;
    for (i = -r; i < r; ) {
        a[1] = yj;
        xi = (float)i + ex + fx;
        a[0] = xi;
        a[2] = GROUND_H(i << 16, j << 16);
        if (lod > 0) {
            b[1] = yj;
            k = 1;
            do {
                t = k * step;
                b[0] = (float)i + t + ex + fx;
                b[2] = GROUND_H((i << 16) - (int)(t * -65536.0f), j << 16);
                GROUND_LINE();
                a[2] = b[2];
                a[0] = b[0];
                a[1] = b[1];
            } while (k++ < lod);
        } else {
            b[1] = yj;
            b[0] = (1 - lod) + (float)i + ex + fx;
            b[2] = GROUND_H((i + 1 - lod) << 16, j << 16);
            GROUND_LINE_P();
        }
        if (lod < 1)
            i += 1 - lod;
        else
            i++;
    }
}

// 0x44eeb0: draw the boxes of the zones that an area is in.
void View3DDrawZones(VIEW3D *v)
{
    char *doc = v->doc;
    int x = DOC_AREA(doc)[v->sel].x;
    int y = DOC_AREA(doc)[v->sel].y;
    int h = GroundHeight(doc, x, y);
    int dx = -v->orgX;
    int dy = -v->orgY;
    int i, j;

    h -= v->orgZ;
    med_RestoreSelection(GetMed(), doc);
    MedBuildAreas(doc);
    for (i = 1; i < 100; i++) {
        if (DOC_ZONE(doc)[i].used) {
            for (j = 0; j < DOC_NSEL(doc); j++) {
                if (DOC_AREA(doc)[DOC_SEL(doc)[j]].zone == i) {
                    DrawBox(v, DOC_ZONE(doc)[i].x0 + dx, DOC_ZONE(doc)[i].y1 + dy,
                        DOC_ZONE(doc)[i].x1 + dx, DOC_ZONE(doc)[i].y0 + dy,
                        DOC_ZONE(doc)[i].z1 + h, DOC_ZONE(doc)[i].z0 + h, 0xdd77ff);
                    break;
                }
            }
        }
    }
    med_SaveSelection(GetMed(), doc, v->sel);
}

// near: the load of g_8c082c0 is early (edx) here, after the index in
// retail (eax); two subtractions of the origin are scheduled in another
// order. Tried: the model and the flag set after the declarations.
// 0x44eff0: draw an area with its model.
void View3DDrawArea(VIEW3D *v, int idx)
{
    char *doc = v->doc;
    int x = DOC_AREA(doc)[idx].x;
    int y = DOC_AREA(doc)[idx].y;
    int z = GroundHeight(doc, x, y) + DOC_AREA(doc)[idx].z;
    MODEL *m;
    int flag;
    int lod;
    float yaw, pitch, ra, rb;
    int j;

    m = OBJDEF_MODEL(DOC_AREA(doc)[idx].def);
    flag = 0;
    if (!m) {
        if (DOC_AREA(doc)[idx].kind == 4) {
            switch (DOC_AREA(doc)[idx].type) {
            case 0x1775:
                m = v->m4b0;
                break;
            case 0x177d:
                m = v->m4b4;
                break;
            case 0x1776:
                m = v->m4b0;
                flag = 1;
                break;
            case 0x1780: case 0x1781: case 0x1782: case 0x1783:
                m = v->m4c4;
                break;
            case 0x1771: case 0x1772: case 0x1773: case 0x1774:
            case 0x17ce: case 0x17cf: case 0x17d0: case 0x17d1: case 0x17d2: case 0x17d3:
                m = v->m4b8;
                break;
            }
        } else if (DOC_AREA(doc)[idx].kind == 3)
            m = v->m4b8;
        if (!m)
            m = v->m4c8;
    }
    lod = m->lod0;
    if (v->zoom < 0x40 && m->lod1)
        lod = m->lod1;
    else if (v->zoom < 0x100 && m->lod2)
        lod = m->lod2;
    else if (v->zoom < 0x400 && m->lod3)
        lod = m->lod3;
    yaw = v->yaw * 0.017453279f;
    x -= v->orgX;
    pitch = v->pitch * 0.017453279f;
    y -= v->orgY;
    z -= v->orgZ;
    ra = DOC_AREA(doc)[idx].rotA * -0.017453279f;
    rb = DOC_AREA(doc)[idx].rotB * 0.017453279f;
    for (j = 0; j < DOC_NSEL(doc); j++) {
        if (v->f468 || DOC_SEL(doc)[j] == idx) {
            if (*(int *)(GetMed() + 0x75867c))
                DrawModel(v, idx, x, y, z, yaw, pitch, ra, rb, m, m->f84, 0xffff00, DOC_AREA(doc)[idx].x, DOC_AREA(doc)[idx].y, DOC_AREA(doc)[idx].z);
            else
                DrawGpmModel(v, idx, x, y, z, yaw, pitch, ra, rb, m, lod, 0xffff00, DOC_AREA(doc)[idx].x, DOC_AREA(doc)[idx].y, DOC_AREA(doc)[idx].z);
            DrawModelMarks(v, x, y, z, yaw, pitch, ra, rb, m, 0xff00ff);
            if (flag)
                DrawItemCylinder(v, idx, x, y, z - DOC_AREA(doc)[idx].z, z - DOC_AREA(doc)[idx].z + DOC_AREA(doc)[idx].height, 0xffff00);
            return;
        }
    }
    if (*(int *)(GetMed() + 0x75867c))
        View3DDrawModel2(v, x, y, z, yaw, pitch, ra, rb, m, m->f84, 0xcccccc, DOC_AREA(doc)[idx].x, DOC_AREA(doc)[idx].y, DOC_AREA(doc)[idx].z);
    else
        View3DDrawModel(v, x, y, z, yaw, pitch, ra, rb, m, lod, 0xcccccc, DOC_AREA(doc)[idx].x, DOC_AREA(doc)[idx].y, DOC_AREA(doc)[idx].z);
    DrawModelMarks(v, x, y, z, yaw, pitch, ra, rb, m, 0xff88ff);
    if (flag)
        DrawItemCylinder(v, idx, x, y, z - DOC_AREA(doc)[idx].z, z - DOC_AREA(doc)[idx].z + DOC_AREA(doc)[idx].height, 0xffff88);
}

// 0x44f460: draw the ground around an area (idx -1: around the origin).
void View3DDrawTerrain(VIEW3D *v, int idx)
{
    char *doc = v->doc;
    MODEL *m;
    int px, py, z, r, lod;
    float yaw, pitch;

    if (idx != -1) {
        m = OBJDEF_MODEL(DOC_AREA(doc)[idx].def);
        if (m)
            r = (m->radius >> 16) + 1;
        else {
            r = 1;
            if (DOC_AREA(doc)[idx].kind == 4 && DOC_AREA(doc)[idx].type == 0x1776)
                return;
        }
        px = DOC_AREA(doc)[idx].x;
        py = DOC_AREA(doc)[idx].y;
        z = GroundHeight(doc, px, py);
        px -= v->orgX;
        py -= v->orgY;
        z -= v->orgZ;
        lod = 0;
    } else {
        r = 0x400;
        px = 0;
        py = 0;
        z = GroundHeight(doc, px, py);
        lod = -16;
    }
    yaw = v->yaw * 0.017453279f;
    pitch = v->pitch * 0.017453279f;
    if (v->zoom <= 0x10)
        lod -= 5;
    else if (v->zoom <= 0x20)
        lod -= 4;
    else if (v->zoom <= 0x40)
        lod -= 3;
    else if (v->zoom <= 0x80)
        lod -= 2;
    else if (v->zoom <= 0x100)
        lod -= 1;
    else if (v->zoom <= 0x200)
        ;
    else if (v->zoom <= 0x400)
        lod += 1;
    else if (v->zoom <= 0x800)
        lod += 2;
    else if (v->zoom <= 0x1000)
        lod += 3;
    else if (v->zoom <= 0x2000)
        lod += 4;
    else if (v->zoom <= 0x4000)
        lod += 5;
    else if (v->zoom <= 0x8000)
        lod += 6;
    else if (v->zoom <= 0x10000)
        lod += 7;
    if (v->f47c && lod > 1)
        lod -= 2;
    View3DDrawGround(v, px, py, z, yaw, pitch, r, lod);
}

// 0x44f610: draw the scene of the 3D view.
void View3DDrawScene(VIEW3D *v)
{
    char *a;
    char *doc;
    int i;

    v->doc = g_38a25a0[g_849833c];
    doc = v->doc;
    a = GetMed();
    if (APP_NSEL(a)) {
        v->orgX = DOC_AREA(doc)[v->sel].x;
        v->orgY = DOC_AREA(doc)[v->sel].y;
        v->orgZ = GroundHeight(v->doc, v->orgX, v->orgY) + DOC_AREA(doc)[v->sel].z;
        if (v->terrain)
            for (i = 0; i < APP_NSEL(a); i++)
                View3DDrawTerrain(v, APP_SEL(a)[i]);
        if (v->f484)
            DrawWater(v);
        if (v->f474)
            DrawSelAxes(v);
        if (v->zones)
            View3DDrawZones(v);
        for (i = 0; i < APP_NSEL(a); i++)
            View3DDrawArea(v, APP_SEL(a)[i]);
    } else {
        v->sel = -1;
        v->orgX = 0;
        v->orgY = 0;
        v->orgZ = 0;
        if (v->terrain)
            View3DDrawTerrain(v, -1);
        if (v->f484)
            DrawWater(v);
        if (v->f474)
            DrawSelAxes(v);
        if (v->zones)
            View3DDrawZones(v);
        for (i = 0; i < DOC_NAREAS(doc); i++)
            View3DDrawArea(v, i);
    }
}

// 0x44f7d0: set the 3D view to its start state.
void View3DInit(VIEW3D *v, int f420, HINSTANCE hInstance, HWND hParent, int x, int y,
    int width, int height)
{
    v->f400 = 0;
    v->active = 0;
    v->hParent = hParent;
    v->hWnd = NULL;
    v->hDC = NULL;
    v->hInstance = hInstance;
    v->doc = NULL;
    v->f434 = GetMed() + 0x75417c;
    v->f404 = 1;
    v->f420 = f420;
    v->width = width;
    v->height = height;
    v->x = x;
    v->y = y;
    v->yaw = 180;
    v->pitch = 0;
    v->zoom = 0x400;
    v->camZ = 0;
    v->camX = 0;
    v->camY = 0;
    v->posZ = 0;
    v->posX = 0;
    v->posY = 0;
    v->orgX = 0;
    v->orgY = 0;
    v->orgZ = 0;
    v->downX = 0;
    v->downY = 0;
    v->mouseX = 0;
    v->mouseY = 0;
    v->upX = 0;
    v->upY = 0;
    v->lbutton = 0;
    v->rbutton = 0;
    v->f47c = 0;
    v->f480 = 0;
    v->m4ac = NULL;
    v->m4b4 = NULL;
    v->m4b8 = NULL;
    v->m4bc = NULL;
    v->m4c0 = NULL;
    v->m4b0 = NULL;
    v->f468 = 0;
    v->terrain = 1;
    v->f470 = 1;
    v->f474 = 1;
    v->zones = 1;
    v->f484 = 1;
    v->sel = -1;
}

// 0x44f940: open the 3D view on the current document.
int View3DOpen(VIEW3D *v)
{
    int n;

    v->doc = g_38a25a0[g_849833c];
    med_SaveSelection(GetMed(), v->doc, -1);
    v->sel = DOC_SEL(v->doc)[DOC_NSEL(v->doc) - 1];
    if (v->f404 && View3DCreate(v, g_4bd950)) {
        v->active = 1;
        v->m4ac = LoadGpmModel("person.3di", &n);
        v->m4b0 = LoadGpmModel("waypoint.3di", &n);
        v->m4b4 = LoadGpmModel("atrigger.3di", &n);
        v->m4b8 = LoadGpmModel("person.3di", &n);
        v->m4bc = LoadGpmModel("soundloc.3di", &n);
        v->m4c0 = NULL;
        v->m4c4 = LoadGpmModel("pointer2.3di", &n);
        v->m4c8 = LoadGpmModel("pointer1.3di", &n);
        return v->active;
    }
    med_RestoreSelection(GetMed(), v->doc);
    View3DKill(v);
    return v->active;
}

// 0x44fa80: close the window of the 3D view.
void View3DKill(VIEW3D *v)
{
    ChangeDisplaySettingsA(NULL, 0);
    ShowCursor(TRUE);
    if (v->hDC && !ReleaseDC(v->hWnd, v->hDC)) {
        MessageBoxA(NULL, "Release Device Context Failed.", "SHUTDOWN ERROR", MB_ICONINFORMATION);
        v->hDC = NULL;
    }
    if (v->hWnd && !DestroyWindow(v->hWnd)) {
        MessageBoxA(NULL, "Could Not Release hWnd.", "SHUTDOWN ERROR", MB_ICONINFORMATION);
        v->hWnd = NULL;
    }
    if (!UnregisterClassA("view3D", v->hInstance)) {
        MessageBoxA(NULL, "Could Not Unregister Class.", "SHUTDOWN ERROR", MB_ICONINFORMATION);
        v->hInstance = NULL;
    }
    if (v->active) {
        v->doc = g_38a25a0[g_849833c];
        med_RestoreSelection(GetMed(), v->doc);
        ShowWindow(*(HWND *)(GetMed() + 0x58), SW_SHOW);
        SetFocus(v->hParent);
    }
    v->active = 0;
    DestroyWindow(v->hWnd);
}

static __inline void View3DSize(VIEW3D *v, int w, int h)
{
    if (h == 0)
        h = 1;
    v->width = w;
    v->height = h;
}

// 0x44fb90: make the window of the 3D view.
int View3DCreate(VIEW3D *v, char *title)
{
    RECT rect;
    WNDCLASSA wc;
    int w = v->width;
    int h = v->height;

    rect.left = 0;
    rect.right = w;
    rect.top = 0;
    rect.bottom = h;
    wc.style = CS_VREDRAW | CS_HREDRAW | CS_DBLCLKS | CS_OWNDC;
    wc.lpfnWndProc = View3DProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = v->hInstance;
    wc.hIcon = LoadIconA(NULL, MAKEINTRESOURCE(6009));
    wc.hCursor = LoadCursorA(NULL, IDC_CROSS);
    wc.hbrBackground = CreateSolidBrush(0);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = "view3D";
    if (!RegisterClassA(&wc)) {
        MessageBoxA(NULL, "Failed To Register The Window Class (view3D).", "ERROR", MB_ICONEXCLAMATION);
        return 0;
    }
    ShowCursor(TRUE);
    AdjustWindowRectEx(&rect, 0, FALSE, WS_EX_CLIENTEDGE);
    v->hWnd = CreateWindowExA(WS_EX_CLIENTEDGE, "view3D", title,
        WS_CHILD | WS_VISIBLE, v->x, v->y,
        rect.right - rect.left, rect.bottom - rect.top,
        v->hParent, NULL, v->hInstance, NULL);
    if (!v->hWnd) {
        MessageBoxA(NULL, "Window Creation Error.", "ERROR", MB_ICONEXCLAMATION);
        return 0;
    }
    v->hDC = GetDC(v->hWnd);
    if (!v->hDC) {
        MessageBoxA(NULL, "Can't Create A Device Context.", "ERROR", MB_ICONEXCLAMATION);
        return 0;
    }
    View3DSize(v, w, h);
    ShowWindow(v->hWnd, SW_SHOW);
    SetForegroundWindow(v->hWnd);
    SetFocus(v->hParent);
    return 1;
}

// `sin(p) * (fy * k / zoom)` (the sine first) gives retail's code: VC6
// then keeps the product as a common term and fy and zoom in stack slots.
// 0x44fd50: move the camera by a drag of the mouse to (x, y).
void View3DDrag(VIEW3D *v, int x, int y)
{
    float fy = (float)(y - (v->height >> 1));
    int dx = x - (v->width >> 1);
    float zoom = (float)v->zoom;

    v->posZ += (int)(dx * -16777216.0f / zoom);
    if (v->pitch >= 0) {
        v->posX -= (int)(sin(v->pitch) * (fy * 16777216.0f / zoom));
        v->posY += (int)(cos(v->pitch) * (fy * 16777216.0f / zoom));
    } else {
        v->posX += (int)(sin(v->pitch) * (fy * 16777216.0f / zoom));
        v->posY -= (int)(cos(v->pitch) * (fy * 16777216.0f / zoom));
    }
    v->camZ = v->posZ;
    v->camX = v->posX;
    v->camY = v->posY;
}

// The height of the ground under the selected area, with the height of the
// area.
static __inline int SelHeight(VIEW3D *v)
{
    AREA *p = &DOC_AREA(v->doc)[v->sel];

    return GroundHeight(v->doc, p->x, p->y) + p->z;
}
#define SEL_HEIGHT(v) SelHeight(v)
#define MOVE_FLAG (g_8498300 & 0x800000)
#define ZERO_CAMERA(v) \
    (v)->camZ = 0; \
    (v)->camX = 0; \
    (v)->camY = 0; \
    (v)->posZ = 0; \
    (v)->posX = 0; \
    (v)->posY = 0

// 0x44fe60: the keys of the 3D view (mods: 4 shift, 8 control).
void View3DKeys(VIEW3D *v, short mods)
{
    float r = v->yaw * 0.017453279f;
    float s = (float)sin(r);
    float c = (float)cos(r);
    int h;
    char *a;
    int i;

    if (v->keys[VK_ESCAPE]) {
        View3DKill(v);
        SendMessageA(*(HWND *)(GetMed() + 0x90), BM_SETSTYLE, 0x1000, 1);
        return;
    }
    if (v->keys[VK_NUMPAD3] || v->keys[VK_ADD] || v->keys[VK_PRIOR]) {
        v->zoom = (int)(v->zoom * 1.1f);
        if (v->zoom > 0x10000)
            v->zoom = 0x10000;
    }
    if (v->keys[VK_NUMPAD9] || v->keys[VK_SUBTRACT] || v->keys[VK_NEXT]) {
        v->zoom = (int)(v->zoom * 0.9f);
        if (v->zoom < 0x10)
            v->zoom = 0x10;
    }
    if (v->keys[VK_INSERT]) {
        v->yaw -= 5;
        if (v->yaw < 0)
            v->yaw += 360;
    }
    if (v->keys[VK_DELETE]) {
        v->yaw += 5;
        if (v->yaw > 359)
            v->yaw -= 360;
    }
    if (v->keys[VK_HOME]) {
        v->pitch -= 5;
        if (v->pitch < -90)
            v->pitch = -90;
    }
    if (v->keys[VK_END]) {
        v->pitch += 5;
        if (v->pitch > 90)
            v->pitch = 90;
    }
    if (v->keys[VK_RETURN]) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            med_42abf0(1);
        else if (mods & 8)
            ;
        else
            med_42abf0(0);
        med_Update3DView(GetMed(), 1);
    } else if (v->keys[VK_UP]) {
        if ((mods & 4) && (mods & 8)) {
            h = SEL_HEIGHT(v);
            med_SaveUndoMove(GetMed(), 0, 0, 0x100, MOVE_FLAG, 1);
            v->camY += SEL_HEIGHT(v) - h;
        } else if (mods & 4) {
            h = SEL_HEIGHT(v);
            med_SaveUndoMove(GetMed(), 0, 0, 0x10000, MOVE_FLAG, 1);
            v->camY += SEL_HEIGHT(v) - h;
        } else if (mods & 8) {
            h = SEL_HEIGHT(v);
            med_SaveUndoMove(GetMed(), 0, 0x100, 0, MOVE_FLAG, 1);
            v->camZ += (int)(c * -256.0f);
            v->camX += (int)(s * 256.0f);
            v->camY += SEL_HEIGHT(v) - h;
        } else {
            h = SEL_HEIGHT(v);
            med_SaveUndoMove(GetMed(), 0, 0x10000, 0, MOVE_FLAG, 1);
            v->camZ += (int)(c * -65536.0f);
            v->camX += (int)(s * 65536.0f);
            v->camY += SEL_HEIGHT(v) - h;
        }
    } else if (v->keys[VK_DOWN]) {
        if ((mods & 4) && (mods & 8)) {
            h = SEL_HEIGHT(v);
            med_SaveUndoMove(GetMed(), 0, 0, -0x100, MOVE_FLAG, 1);
            v->camY += SEL_HEIGHT(v) - h;
        } else if (mods & 4) {
            h = SEL_HEIGHT(v);
            med_SaveUndoMove(GetMed(), 0, 0, -0x10000, MOVE_FLAG, 1);
            v->camY += SEL_HEIGHT(v) - h;
        } else if (mods & 8) {
            h = SEL_HEIGHT(v);
            med_SaveUndoMove(GetMed(), 0, -0x100, 0, MOVE_FLAG, 1);
            v->camZ += (int)(c * 256.0f);
            v->camX += (int)(s * -256.0f);
            v->camY += SEL_HEIGHT(v) - h;
        } else {
            h = SEL_HEIGHT(v);
            med_SaveUndoMove(GetMed(), 0, -0x10000, 0, MOVE_FLAG, 1);
            v->camZ += (int)(c * 65536.0f);
            v->camX += (int)(s * -65536.0f);
            v->camY += SEL_HEIGHT(v) - h;
        }
    } else if (v->keys[VK_LEFT]) {
        if ((mods & 4) && (mods & 8)) {
            med_SaveUndoRotate(GetMed(), -90, MOVE_FLAG);
            return;
        } else if (mods & 4) {
            med_SaveUndoRotate(GetMed(), -1, MOVE_FLAG);
            return;
        } else if (mods & 8) {
            h = SEL_HEIGHT(v);
            med_SaveUndoMove(GetMed(), -0x100, 0, 0, MOVE_FLAG, 1);
            v->camZ += (int)(s * 256.0f);
            v->camX += (int)(c * 256.0f);
            v->camY += SEL_HEIGHT(v) - h;
        } else {
            h = SEL_HEIGHT(v);
            med_SaveUndoMove(GetMed(), -0x10000, 0, 0, MOVE_FLAG, 1);
            v->camZ += (int)(s * 65536.0f);
            v->camX += (int)(c * 65536.0f);
            v->camY += SEL_HEIGHT(v) - h;
        }
    } else if (v->keys[VK_RIGHT]) {
        if ((mods & 4) && (mods & 8)) {
            med_SaveUndoRotate(GetMed(), 90, MOVE_FLAG);
            return;
        } else if (mods & 4) {
            med_SaveUndoRotate(GetMed(), 1, MOVE_FLAG);
            return;
        } else if (mods & 8) {
            h = SEL_HEIGHT(v);
            med_SaveUndoMove(GetMed(), 0x100, 0, 0, MOVE_FLAG, 1);
            v->camZ += (int)(s * -256.0f);
            v->camX += (int)(c * -256.0f);
            v->camY += SEL_HEIGHT(v) - h;
        } else {
            h = SEL_HEIGHT(v);
            med_SaveUndoMove(GetMed(), 0x10000, 0, 0, MOVE_FLAG, 1);
            v->camZ += (int)(s * -65536.0f);
            v->camX += (int)(c * -65536.0f);
            v->camY += SEL_HEIGHT(v) - h;
        }
    } else if (v->keys[VK_NUMPAD8]) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8) {
            a = GetMed();
            for (i = 0; i < APP_NSEL(a); i++) {
                if (v->sel == APP_SEL(a)[i]) {
                    if (i == APP_NSEL(a) - 1)
                        v->sel = APP_SEL(a)[0];
                    else
                        v->sel = APP_SEL(a)[i + 1];
                    break;
                }
            }
            MedClearSelection(v->doc);
            MedSelectItem(v->doc, v->sel);
            ZERO_CAMERA(v);
        } else
            v->camY += 0x40000;
    } else if (v->keys[VK_NUMPAD2]) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8) {
            a = GetMed();
            for (i = 0; i < APP_NSEL(a); i++) {
                if (v->sel == APP_SEL(a)[i]) {
                    if (i == 0)
                        v->sel = APP_SEL(a)[APP_NSEL(a) - 1];
                    else
                        v->sel = APP_SEL(a)[i - 1];
                    break;
                }
            }
            MedClearSelection(v->doc);
            MedSelectItem(v->doc, v->sel);
            ZERO_CAMERA(v);
        } else
            v->camY -= 0x40000;
    } else if (v->keys[VK_NUMPAD4]) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8) {
            v->yaw += 90;
            if (v->yaw < 0)
                v->yaw -= 360;
        } else
            v->camZ -= 0x40000;
    } else if (v->keys[VK_NUMPAD6]) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8) {
            v->yaw -= 90;
            if (v->yaw < 0)
                v->yaw += 360;
        } else
            v->camZ += 0x40000;
    } else if (v->keys[0xdb]) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4) {
            if (v->f468) {
                v->f468 = 0;
                med_SaveSelection(GetMed(), v->doc, v->sel);
            }
            a = GetMed();
            for (i = 0; i < APP_NSEL(a); i++) {
                if (v->sel == APP_SEL(a)[i]) {
                    if (i == 0)
                        v->sel = APP_SEL(a)[APP_NSEL(a) - 1];
                    else
                        v->sel = APP_SEL(a)[i - 1];
                    break;
                }
            }
            MedClearSelection(v->doc);
            MedSelectItem(v->doc, v->sel);
            ZERO_CAMERA(v);
            med_Update3DView(GetMed(), 1);
        } else if (mods & 8)
            ;
        else {
            if (v->f468) {
                v->f468 = 0;
                med_SaveSelection(GetMed(), v->doc, v->sel);
            }
            a = GetMed();
            for (i = 0; i < APP_NSEL(a); i++) {
                if (v->sel == APP_SEL(a)[i]) {
                    if (i == 0)
                        v->sel = APP_SEL(a)[APP_NSEL(a) - 1];
                    else
                        v->sel = APP_SEL(a)[i - 1];
                    break;
                }
            }
            MedClearSelection(v->doc);
            MedSelectItem(v->doc, v->sel);
            ZERO_CAMERA(v);
            med_Update3DView(GetMed(), 1);
        }
    } else if (v->keys[0xdd]) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4) {
            if (v->f468) {
                v->f468 = 0;
                med_SaveSelection(GetMed(), v->doc, v->sel);
            }
            a = GetMed();
            for (i = 0; i < APP_NSEL(a); i++) {
                if (v->sel == APP_SEL(a)[i]) {
                    if (i == APP_NSEL(a) - 1)
                        v->sel = APP_SEL(a)[0];
                    else
                        v->sel = APP_SEL(a)[i + 1];
                    break;
                }
            }
            MedClearSelection(v->doc);
            MedSelectItem(v->doc, v->sel);
            ZERO_CAMERA(v);
            med_Update3DView(GetMed(), 1);
        } else if (mods & 8)
            ;
        else {
            if (v->f468) {
                v->f468 = 0;
                med_SaveSelection(GetMed(), v->doc, v->sel);
            }
            a = GetMed();
            for (i = 0; i < APP_NSEL(a); i++) {
                if (v->sel == APP_SEL(a)[i]) {
                    if (i == APP_NSEL(a) - 1)
                        v->sel = APP_SEL(a)[0];
                    else
                        v->sel = APP_SEL(a)[i + 1];
                    break;
                }
            }
            MedClearSelection(v->doc);
            MedSelectItem(v->doc, v->sel);
            ZERO_CAMERA(v);
            med_Update3DView(GetMed(), 1);
        }
    } else if (v->keys['A'] || v->keys['a']) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8)
            ;
        else {
            if (v->f468)
                med_SaveSelection(GetMed(), v->doc, v->sel);
            v->f468 = !v->f468;
            if (v->f468)
                med_RestoreSelection(GetMed(), v->doc);
            med_Update3DView(GetMed(), 1);
        }
    } else if (v->keys['C'] || v->keys['c']) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8)
            ;
        else
            v->f470 = !v->f470;
    } else if (v->keys['D'] || v->keys['d']) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8)
            ;
        else {
            View3DKill(v);
            SendMessageA(*(HWND *)(GetMed() + 0x90), BM_SETSTYLE, 0x1000, 1);
        }
    } else if (v->keys['E'] || v->keys['e']) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8)
            ;
        else
            v->zones = !v->zones;
    } else if (v->keys['G'] || v->keys['g']) {
        v->terrain = !v->terrain;
    } else if (v->keys['M'] || v->keys['m']) {
    } else if (v->keys['N'] || v->keys['n']) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8) {
            a = GetMed();
            for (i = 0; i < APP_NSEL(a); i++) {
                if (v->sel == APP_SEL(a)[i]) {
                    if (i == APP_NSEL(a) - 1)
                        v->sel = APP_SEL(a)[0];
                    else
                        v->sel = APP_SEL(a)[i + 1];
                    break;
                }
            }
            MedClearSelection(v->doc);
            MedSelectItem(v->doc, v->sel);
            ZERO_CAMERA(v);
            med_Update3DView(GetMed(), 1);
        }
    } else if (v->keys['P'] || v->keys['p']) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8) {
            a = GetMed();
            for (i = 0; i < APP_NSEL(a); i++) {
                if (v->sel == APP_SEL(a)[i]) {
                    if (i == 0)
                        v->sel = APP_SEL(a)[APP_NSEL(a) - 1];
                    else
                        v->sel = APP_SEL(a)[i - 1];
                    break;
                }
            }
            MedClearSelection(v->doc);
            MedSelectItem(v->doc, v->sel);
            ZERO_CAMERA(v);
            med_Update3DView(GetMed(), 1);
        } else
            v->f480 = !v->f480;
    } else if (v->keys['R'] || v->keys['r']) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8) {
            ZERO_CAMERA(v);
        } else {
            ZERO_CAMERA(v);
            v->zoom = 0x400;
        }
    } else if (v->keys['S'] || v->keys['s']) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8) {
            ZERO_CAMERA(v);
            v->pitch = 0;
        } else {
            ZERO_CAMERA(v);
            v->pitch = 0;
            v->yaw = 270;
        }
    } else if (v->keys['T'] || v->keys['t']) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8) {
            ZERO_CAMERA(v);
            v->pitch = -90;
        } else {
            ZERO_CAMERA(v);
            v->pitch = -90;
            v->yaw = 270;
        }
    } else if (v->keys['U'] || v->keys['u']) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8)
            ;
        else {
            if (v->f468) {
                v->f468 = 0;
                med_SaveSelection(GetMed(), v->doc, v->sel);
            }
            MedClearSelection(v->doc);
            med_Update3DView(GetMed(), 1);
        }
    } else if (v->keys['V'] || v->keys['v']) {
    } else if (v->keys['W'] || v->keys['w']) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8)
            ;
        else
            v->f484 = !v->f484;
    } else if (v->keys['X'] || v->keys['x']) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8)
            ;
        else
            v->f474 = !v->f474;
    } else if (v->keys['Y'] || v->keys['y']) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8)
            med_Redo(GetMed());
    } else if (v->keys['Z'] || v->keys['z']) {
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8)
            med_Undo(GetMed());
        else
            v->zoom = 0x400;
    }
}

// 0x451340: the window procedure of the 3D view.
// The order of the cases is not the order of the code: VC6 keeps the copy
// of a common tail (an epilogue, the InvalidateRect call) from the case
// that is last in the source. Thus WM_KEYDOWN comes after WM_LBUTTONUP and
// WM_PAINT after WM_MOUSEMOVE.
LRESULT CALLBACK View3DProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT ps;
    VIEW3D *v = (VIEW3D *)(GetMed() + 0x7581a4);
    short mods = 0;
    LRESULT r;
    int dx, dy;
    float zoom, t;
    char *s;
    int h;

    if (GetAsyncKeyState(VK_CONTROL))
        mods = 8;
    if (GetAsyncKeyState(VK_SHIFT))
        mods |= 4;
    r = g_8498224(hWnd, msg, wParam, lParam);
    if (r)
        return r;
    switch (msg) {
    case WM_SIZE:
        return 0;
    case WM_ACTIVATE:
        if (!HIWORD(wParam))
            v->f400 = 1;
        else
            v->f400 = 0;
        return 0;
    case WM_CLOSE:
        v->f468 = 0;
        View3DKill(v);
        DestroyWindow(hWnd);
        return 0;
    case WM_KEYUP:
        return 0;
    case WM_SYSCOMMAND:
        switch (wParam) {
        case SC_SCREENSAVE:
        case SC_MONITORPOWER:
            return 0;
        }
        break;
    case WM_LBUTTONDOWN:
        if (v->lbutton)
            return 0;
        v->lbutton = 1;
        if ((mods & 4) && (mods & 8))
            ;
        else if (mods & 4)
            ;
        else if (mods & 8)
            ;
        else {
            v->mouseX = v->downX = LOWORD(lParam);
            v->mouseY = v->downY = HIWORD(lParam);
            SetCapture(hWnd);
            v->f47c = 1;
        }
        return 0;
    case WM_RBUTTONDOWN:
        if (v->rbutton)
            return 0;
        v->rbutton = 1;
        v->downX = LOWORD(lParam);
        v->downY = HIWORD(lParam);
        v->mouseX = v->downX;
        v->mouseY = v->downY;
        SetCapture(hWnd);
        v->f47c = 1;
        return 0;
    case WM_LBUTTONUP:
        if (!v->lbutton)
            return 0;
        v->lbutton = 0;
        v->upX = LOWORD(lParam);
        v->upY = HIWORD(lParam);
        ReleaseCapture();
        v->f47c = 0;
        if ((mods & 4) && (mods & 8))
            View3DDrag(v, v->upX, v->upY);
        if (v->active)
            InvalidateRect(v->hWnd, NULL, FALSE);
        return 0;
    case WM_KEYDOWN:
        if (v->f468)
            med_RestoreSelection(GetMed(), v->doc);
        v->keys[wParam] = 1;
        View3DKeys(v, mods);
        v->keys[wParam] = 0;
        if (v->f468)
            med_SaveSelection(GetMed(), v->doc, v->sel);
        if (v->active)
            InvalidateRect(v->hWnd, NULL, FALSE);
        return 0;
    case WM_RBUTTONUP:
        if (v->rbutton) {
            v->rbutton = 0;
            v->upX = LOWORD(lParam);
            v->upY = HIWORD(lParam);
            ReleaseCapture();
            v->f47c = 0;
            if (v->active)
                InvalidateRect(v->hWnd, NULL, FALSE);
        }
        return 0;
    case WM_MOUSEMOVE:
        dx = LOWORD(lParam) - v->mouseX;
        dy = HIWORD(lParam) - v->mouseY;
        v->mouseX += dx;
        v->mouseY += dy;
        if (v->lbutton && v->rbutton)
            ;
        else if (v->lbutton) {
            if ((mods & 4) && (mods & 8))
                ;
            else if (mods & 4)
                ;
            else if (mods & 8) {
                zoom = (float)v->zoom;
                v->camZ += (int)(dx * 16777216.0f / zoom);
                v->camX += (int)(sin(v->pitch) * (dy * 16777216.0f / zoom));
                v->camY -= (int)(cos(v->pitch) * (dy * 16777216.0f / zoom));
            }
        } else if (v->rbutton) {
            if ((mods & 4) && (mods & 8))
                ;
            else if (mods & 4) {
                if (dx < 0)
                    v->zoom = (int)(v->zoom * 0.9f);
                else if (dx > 0)
                    v->zoom = (int)(v->zoom * 1.1f);
                if (v->zoom < 0x10)
                    v->zoom = 0x10;
                else if (v->zoom > 0x10000)
                    v->zoom = 0x10000;
            } else if (mods & 8) {
                v->yaw += dx >> 2;
                v->pitch -= dy >> 2;
                if (v->yaw < 0)
                    v->yaw += 360;
                else if (v->yaw > 359)
                    v->yaw -= 360;
                if (v->pitch < -90)
                    v->pitch = -90;
                else if (v->pitch > 90)
                    v->pitch = 90;
            }
        }
        return 0;
    case WM_PAINT:
        BeginPaint(v->hWnd, &ps);
        surf_Clear(v->f434, 0);
        ((void (*)(VIEW3D *, int, int, int))View3DDrawScene)(v, 0, 0, 0);
        s = v->f434;
        h = *(int *)(s + 0x400c);
        SetDIBitsToDevice(v->hDC, 0, 0, *(int *)(s + 0x4008), h, 0, 0, 0, h,
            *(void **)(GetMed() + 0x10c), (BITMAPINFO *)(GetMed() + 0x110), DIB_RGB_COLORS);
        EndPaint(v->hWnd, &ps);
        return 0;
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
        return 0;
    case WM_LBUTTONDBLCLK:
        // A case that does nothing: with it VC6 splits the switch at
        // WM_MOUSEMOVE (the middle case), as retail does. VC6 removes a
        // case with only `break` (it goes to the default); a case with a
        // dead store stays.
        mods = mods;
        break;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}
