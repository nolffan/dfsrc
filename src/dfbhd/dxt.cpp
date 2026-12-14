// dxt.cpp -- the transforms of the user points of a model, the DXT
// textures, and the pictures in memory: TGA and PCX files (PICTURE,
// render1.h; IMAGEFILE, nlib.h). Reconstructed for dfsrc from dfbhd.exe
// (0x4ebea0..0x4ed580). The name of the file is ours.

#include "dfint.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "render1.h"
#include "vecmath.h"
#include "object.h"

// The C library (nlib.h; it does not go with glib.h).
extern "C" {
void *fmem_Alloc(int size, int unused1, int unused2);       // 0x5638f0
void *fmem_Free(void *p);                                    // 0x563a20
int file_CloseEx(void);                                      // 0x5641e0
int file_ExistsEx(char *name);                               // 0x564200
int file_OpenEx(char *name);                                 // 0x564380
int file_ReadEx(void *buf, int size);                        // 0x564610
int file_FileSizeEx(char *name);                             // 0x5646d0
int file_SeekEx(DFINT offset, int whence);                     // 0x564670
void *fmem_TempAlloc(int size);                              // 0x563980
void fmem_TempFree(void *p);                                 // 0x5639f0
}

// The header of a .pcx file (as much as the loader reads).
struct PCXHEAD {
    char manufacturer, version, encoding, bits;
    short xmin, ymin, xmax, ymax;               // +0x04
    char unknown0c[0x41 - 0x0c];
    char planes;                                // +0x41
    unsigned short bpl;                         // +0x42, the bytes of a line
    short unknown44;
};

// The initialisers 0x4ebea0 and 0x4ebeb0 are only `ret`: two globals of
// classes with empty constructors (not known yet).
struct DXTUNKNOWN {
    int unknown00;
    DXTUNKNOWN() {}
};
DXTUNKNOWN g_DxtUnknown1;                                    // (0x4ebea0)
DXTUNKNOWN g_DxtUnknown2;                                    // (0x4ebeb0)

struct FMATRIX {
    float m[16];
};
// The model of the renderer (world.h's GMODEL).
struct GMODEL {
    char unknown00[0x10];
    unsigned numparts;                          // +0x10
};
// A drawn instance of a model: its model at +0x90.
struct GMODELINST {
    char unknown00[0x90];
    GMODEL *model;                              // +0x90
};
// A user point of a model: its place, the part it is on.
struct PARTPOINT {
    VECTOR pos;                                 // +0x00
    VECTOR dir;                                 // +0x0c
    unsigned part;                              // +0x18, -1: none
};
extern "C" {
void FMatrixFrom(FMATRIX *m, MATRIX *from);                  // 0x55d400 (fixmath.cpp)
void MatrixFromF(MATRIX *m, FMATRIX *from);                  // 0x55d4e0 (fixmath.cpp)
void MatrixToPlace(PLACE *place, MATRIX *m);                  // 0x55e450 (fixmath.cpp)
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160 (fixmath.cpp)
void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out);       // 0x560240 (fixmath.cpp)
FMATRIX *AnimateParts(GMODEL *model, FMATRIX *mats, int a);  // 0x4fd850 (mdtcache.cpp; the name
                                                             // PartMatrices is 0x48ca40's, effects.cpp)
FMATRIX *FMulMatrix(FMATRIX *a, FMATRIX *b);                 // 0x55d780 (fixmath.cpp)
FMATRIX *FMatrixFromDir(D3DVECTOR *dir);                     // 0x55dfe0 (fixmath.cpp: D3DXVECTOR3)
}

// 0x4ebec0: the place of a user point of a drawn model in the world, from
// the matrix of the object and the matrix of its part (and its direction
// in dir); the place of the object when it has no definition. near:
// retail keeps the part in ebx and the copy pointer of the loop in a
// stack slot (the slot of obj), with inst in esi and i in edx; ours keeps
// inst in ebx and the part in the slot. Tried: inst->model in each place
// (no change), a pointer local for the copy, the part from one ?:
// expression.
void PartPointPlace(PLACE *out, MATRIX *m, VECTOR *dir, OBJECT *obj, PARTPOINT *pt, GMODELINST *inst)
{
    FMATRIX mats[64];
    MATRIX pm;
    VECTOR v;
    unsigned part;
    GMODEL *model;
    int i;

    if (!obj->def) {
        *out = obj->place;
        return;
    }
    part = pt->part;
    if (part == (unsigned)-1 || part > inst->model->numparts)
        part = 0;
    FMatrixFrom(&mats[0], m);
    model = inst->model;
    for (i = 1; i < (int)model->numparts; i++)
        mats[i] = mats[0];
    MatrixFromF(&pm, AnimateParts(model, mats, 0) + part);
    v.x = pt->pos.x;
    v.y = pt->pos.y;
    v.z = pt->pos.z;
    TransformPoint(&pm, &v, &v);
    MatrixToPlace(out, &pm);
    out->pos.x = v.x;
    out->pos.y = v.y;
    out->pos.z = v.z;
    if (dir)
        TransformDir(&pm, &pt->dir, dir);
}

// 0x4ebfe0: the matrix of a user point of a drawn model in the world (its
// z axis is the direction of the point); the matrix of the object when
// it has no definition.
void PartPointMatrix(MATRIX *out, MATRIX *m, OBJECT *obj, PARTPOINT *pt, GMODELINST *inst)
{
    FMATRIX mats[64];
    D3DVECTOR t, v;
    unsigned part;
    GMODEL *model;
    FMATRIX *pm, *r;
    int i;

    if (!obj->def) {
        *out = *(MATRIX *)((char *)obj + 0x88);     // the matrix of the object
        return;
    }
    part = pt->part;
    if (part == (unsigned)-1)
        part = 0;
    FMatrixFrom(&mats[0], m);
    model = inst->model;
    for (i = 1; i < (int)model->numparts; i++)
        mats[i] = mats[0];
    pm = AnimateParts(model, mats, 0);
    v.x = -pt->pos.y * (1.0f / 65536);
    v.y = pt->pos.z * (1.0f / 65536);
    v.z = pt->pos.x * (1.0f / 65536);
    t.x = v.z * pm[part].m[8] + v.y * pm[part].m[4] + v.x * pm[part].m[0] + pm[part].m[12];
    t.y = v.z * pm[part].m[9] + v.y * pm[part].m[5] + v.x * pm[part].m[1] + pm[part].m[13];
    t.z = v.z * pm[part].m[10] + v.y * pm[part].m[6] + v.x * pm[part].m[2] + pm[part].m[14];
    v.x = pt->dir.y * (1.0f / 65536);
    v.y = pt->dir.z * (1.0f / 65536);
    v.z = pt->dir.x * (1.0f / 65536);
    r = FMulMatrix(FMatrixFromDir(&v), &mats[part]);
    r->m[12] = t.x;
    r->m[13] = t.y;
    r->m[14] = t.z;
    MatrixFromF(out, r);
}

// What has a light of its own (an object): the light + 1, 0 if none.
struct LIGHTOWNER {
    char unknown000[0x158];
    unsigned short light;                       // +0x158
};

// The lights of a model (MODEL+0xb8): 0x30 bytes each.
struct MODELLIGHT {
    char flicker[0x0c];                         // +0x00, the name of its flicker
    float x, y, z;                              // +0x0c, in the space of the model
    char unknown18[4];
    float radius;                               // +0x1c
    unsigned char owner2;                       // +0x20, the part of the owner
    char unknown21[0x30 - 0x21];
};
struct MODELLIGHTS {
    char unknown00[0x24];
    int count;                                  // +0x24
    MODELLIGHT *lights;                         // +0x28
};
#define MODELLIGHTSOF(m) (*(MODELLIGHTS **)((char *)(m) + 0xb8))
extern OBJECT *g_Objects2;                                   // 0x715908
extern "C" {
void FindStaticHit(VECTOR *pos, unsigned *plane, int *hit);  // 0x4753a0 (bms.cpp)
void FPlaceMatrix(FMATRIX *m, PLACE *place);                 // 0x55db60 (fixmath.cpp)
void D3DToVec(VECTOR *out, D3DVECTOR *v);                    // 0x55d610 (fixmath.cpp)
int AddLight(VECTOR *pos, int radius, CColor color, int mode, int time); // 0x50ca40 (lights.cpp, P10)
void SetLightFlicker(int id, char *flicker);                 // 0x50cc80 (lights.cpp)
void SetLightIntensity(int id, float v);                     // 0x50cbf0
void SetLightFade(int id, int mode, int time);               // 0x50ccb0
void SetLightOwner(int id, LIGHTOWNER *owner, int owner2);   // 0x50ccf0
void MoveLight(int id, VECTOR *pos);                         // 0x50cd30
}
// AddLight with the colour as a structure without a copy constructor.
typedef int (*ADDLIGHTFN)(VECTOR *pos, int radius, GColor color, int mode, int time);

// 0x4ec190: the lights of the model of an object (each one owned by the
// object, or by the static object under it).
void Unknown4ec190(OBJECT *obj)
{
    MODEL *model = obj->model;
    MODELLIGHT *l;
    FMATRIX m;
    D3DVECTOR t, v;
    VECTOR pos;
    unsigned plane[16];
    int hit;
    int i, off, id;

    if (!MODELLIGHTSOF(model)->count)
        return;
    hit = 0;
    if (obj->def->category != 5)
        FindStaticHit(&obj->pos, plane, &hit);
    for (i = 0, off = 0; i < MODELLIGHTSOF(model)->count; i++, off += sizeof(MODELLIGHT)) {
        l = (MODELLIGHT *)((char *)MODELLIGHTSOF(model)->lights + off);
        FPlaceMatrix(&m, &obj->place);
        t.x = l->x * m.m[0] + l->y * m.m[4] + l->z * m.m[8] + m.m[12];
        t.y = l->x * m.m[1] + l->y * m.m[5] + l->z * m.m[9] + m.m[13];
        t.z = l->x * m.m[2] + l->y * m.m[6] + l->z * m.m[10] + m.m[14];
        v = t;
        D3DToVec(&pos, &v);
        id = ((ADDLIGHTFN)AddLight)(&pos, (int)(l->radius * 65536.0f), GColor(0xffffffff), 1, -1);
        if (l->flicker[0])
            SetLightFlicker(id, l->flicker);
        if (l->owner2)
            SetLightOwner(id, (LIGHTOWNER *)obj, l->owner2);
        else if (hit)
            SetLightOwner(id, (LIGHTOWNER *)&g_Objects2[plane[0] >> 20], (plane[0] >> 12) & 0x1f);
        ((LIGHTOWNER *)obj)->light = id;
    }
}

// 0x4ec3c0
void FreePicture(PICTURE *pic)
{
    if (pic->data)
        fmem_Free(pic->data);
    memset(pic, 0, sizeof(*pic));
}

// 0x4ec3f0
void FreeImage(IMAGEFILE *img)
{
    if (img->data)
        fmem_Free(img->data);
    memset(img, 0, sizeof(*img));
}

// 0x4ec420: a picture of 32-bit pixels, cleared.
void AllocPicture(PICTURE *pic, int width, int height)
{
    if (pic->data) {
        fmem_Free(pic->data);
        pic->data = 0;
    }
    memset(pic, 0, sizeof(*pic));
    pic->size = width * height;
    pic->data = (unsigned char *)fmem_Alloc(pic->size * 4, 0x20, 0);
    pic->height = height;
    pic->width = width;
    memset(pic->data, 0, pic->size * 4);
}

// The header (its start; SaveImage writes the palette and the filler from
// arrays of its own) of a .pcx file that SaveImage writes.
struct PCXHEAD1 {
    char manufacturer, version, encoding, bits;
    short xmin, ymin, xmax, ymax;
    short hdpi, vdpi;
    char pal[48];
    char reserved, planes;
    short bpl;
    short palinfo;
};

// 0x4ec4a0: the 32-bit picture as a .pcx file of three planes (red,
// green, blue), RLE coded. 1: the file cannot be made; 2: no picture; 3:
// no memory. A retail bug: the planes of a line are w bytes apart, but the
// coder reads 3 * bpl bytes (one more of each plane when w is odd).
extern "C" int SaveImage(IMAGEFILE *img, char *name);        // (polytrn2.cpp declares it void)
int SaveImage(IMAGEFILE *img, char *name)
{
    unsigned char c;
    unsigned char *buf;
    unsigned char *data;
    int bpl;
    unsigned char *q;
    int w;
    int h, y, x, i;
    unsigned char cnt, code;
    FILE *f;
    PCXHEAD1 h1;
    unsigned char pal[48];
    unsigned char filler[58];

    f = fopen(name, "wb");
    if (!f)
        return 1;
    data = (unsigned char *)img->data;
    if (!data) {
#ifdef DFSRC_MODERN
        fclose(f);
#endif
        return 2;
    }
    w = img->width;
    h = img->height;
    bpl = w;
    if (w & 1)
        bpl = w + 1;
    h1.manufacturer = 10;
    h1.version = 5;
    h1.encoding = 1;
    h1.bits = 8;
    h1.xmin = 0;
    h1.ymin = 0;
    h1.xmax = w - 1;
    h1.ymax = h - 1;
    h1.hdpi = 75;
    h1.vdpi = 75;
    h1.reserved = 0;
    h1.planes = 3;
    h1.bpl = bpl;
    h1.palinfo = 1;
    memset(pal, 0, sizeof(pal));
    memset(filler, 0, sizeof(filler));
    fwrite(&h1.manufacturer, 1, 1, f);
    fwrite(&h1.version, 1, 1, f);
    fwrite(&h1.encoding, 1, 1, f);
    fwrite(&h1.bits, 1, 1, f);
    fwrite(&h1.xmin, 2, 1, f);
    fwrite(&h1.ymin, 2, 1, f);
    fwrite(&h1.xmax, 2, 1, f);
    fwrite(&h1.ymax, 2, 1, f);
    fwrite(&h1.hdpi, 2, 1, f);
    fwrite(&h1.vdpi, 2, 1, f);
    fwrite(pal, 0x30, 1, f);
    fwrite(&h1.reserved, 1, 1, f);
    fwrite(&h1.planes, 1, 1, f);
    fwrite(&h1.bpl, 2, 1, f);
    fwrite(&h1.palinfo, 2, 1, f);
    fwrite(filler, 0x3a, 1, f);
#ifdef DFSRC_MODERN
    // the three planes of a line, bpl bytes apart, and one byte more for
    // the compare of the coder; retail has 0x1000 bytes (too few for a
    // width over 1365) and planes w bytes apart (RETAIL_BUGS.md)
    buf = (unsigned char *)fmem_TempAlloc(bpl * 3 + 1);
    if (!buf) {
        fclose(f);
        return 3;
    }
    memset(buf, 0, bpl * 3 + 1);
    for (y = 0; y < h; y++) {
        q = data + y * w * 4;
        for (x = 0; x < w; x++, q += 4) {
            buf[x] = q[2];
            buf[bpl + x] = q[1];
            buf[bpl * 2 + x] = q[0];
        }
#else
    buf = (unsigned char *)fmem_TempAlloc(0x1000);
    if (!buf)
        return 3;
    for (y = 0; y < h; y++) {
        q = data + y * w * 4;
        for (x = 0; x < w; x++, q += 4) {
            buf[x] = q[2];
            buf[w + x] = q[1];
            buf[w * 2 + x] = q[0];
        }
#endif
        for (i = 0; i < bpl * 3; i += cnt) {
            c = buf[i];
            cnt = 1;
            while (1) {
                if (buf[i + cnt] != c)
                    break;
                cnt++;
                if (cnt >= 0x3f)
                    break;
            }
            if (i + cnt > bpl * 3)
                cnt = bpl * 3 - i;
            if (cnt == 1) {
                if ((c & 0xc0) == 0xc0) {
                    code = 0xc1;
                    fwrite(&code, 1, 1, f);
                    fwrite(&c, 1, 1, f);
                } else {
                    fwrite(&c, 1, 1, f);
                }
            } else {
                code = cnt | 0xc0;
                fwrite(&code, 1, 1, f);
                fwrite(&c, 1, 1, f);
            }
        }
    }
    fmem_TempFree(buf);
    fclose(f);
    return 0;
}

// 0x4ec7c0: the name of the picture (without the path), the bits and
// masks of its sides when they are powers of 2, and the flag of a zero
// (transparent) pixel.
void SetPictureInfo(PICTURE *pic, char *path)
{
    int n = strlen(path);
    int i;

    while (n > 0 && path[n - 1] != '\\')
        n--;
    strcpy(pic->name, path + n);
    for (i = 1; i < 15; i++) {
        if ((1 << i) == pic->width) {
            pic->wbits = i;
            break;
        }
    }
    for (i = 1; i < 15; i++) {
        if ((1 << i) == pic->height) {
            pic->hbits = i;
            break;
        }
    }
    if ((1 << pic->wbits) == pic->width && (1 << pic->hbits) == pic->height)
        pic->flags |= 0x10;
    pic->wmask = 0;
    for (i = 0; i < pic->wbits; i++)
        pic->wmask |= 1 << i;
    pic->hmask = 0;
    for (i = 0; i < pic->hbits; i++)
        pic->hmask |= 1 << i;
    for (i = 0; i < pic->size; i++) {
        if (!pic->data[i]) {
            pic->flags |= 1;
            break;
        }
    }
}

// 0x4ec8d0: the same for an image file: its name is at most 8
// characters, without the extension.
void SetImageInfo(IMAGEFILE *img, char *path)
{
    int n = strlen(path);
    int i;
    char c;

    while (n > 0 && path[n - 1] != '\\')
        n--;
    for (i = n; i < n + 9; i++) {
        c = path[i];
        if (!c || c == '.') {
            img->name[i - n] = 0;
            break;
        }
        img->name[i - n] = c;
    }
    img->name[8] = 0;
    for (i = 1; i < 15; i++) {
        if ((1 << i) == img->width) {
            img->wbits = i;
            break;
        }
    }
    for (i = 1; i < 15; i++) {
        if ((1 << i) == img->height) {
            img->hbits = i;
            break;
        }
    }
    if ((1 << img->wbits) == img->width && (1 << img->hbits) == img->height)
        img->flags |= 0x10;
    img->wmask = 0;
    for (i = 0; i < img->wbits; i++)
        img->wmask |= 1 << i;
    img->hmask = 0;
    for (i = 0; i < img->hbits; i++)
        img->hmask |= 1 << i;
}

// 0x4ec9e0: a .pcx file of 8-bit pixels and its palette (as 32-bit
// colours after the pixels). 1: there is no file; 2: no memory; 3: not
// 8 bits. near: retail keeps pic in edi and the zero in esi (thus it loads
// pic again after the memset, and g gets a slot of its own); ours the
// reverse. Tried: a zero initialiser on each of the locals (no change).
// The fill is possibly a loop, as in LoadPicture (0x4ed1c0); with the
// registers wrong, the loop is 3 bytes longer than the memset here.
int LoadPcxPicture(PICTURE *pic, char *name)
{
    unsigned char g;
    char mark;
    int pos;
    int x;
    unsigned char *buf;
    int y;
    unsigned char n;
    unsigned char *line;
    PCXHEAD h;
    unsigned char r, b, c;
    int size, i, j;

    if (!file_ExistsEx(name))
        return 1;
    file_OpenEx(name);
    file_ReadEx(&h, sizeof(h));
    if (pic->data) {
        fmem_Free(pic->data);
        pic->data = 0;
    }
    if (h.bits != 8)
        return 3;
    pic->width = h.xmax - h.xmin + 1;
    pic->height = h.ymax - h.ymin + 1;
    pic->size = pic->width * pic->height;
    pic->flags = 0;
    pic->data = (unsigned char *)fmem_Alloc(pic->size + 0x400, 0x20, 0);
    if (!pic->data)
        return 2;
    pic->pal = pic->data + pic->size;
    file_SeekEx(-0x301, 2);
    file_ReadEx(&mark, 1);
    file_ReadEx(pic->pal, 0x300);
    file_CloseEx();
    for (i = 0x2fd, j = 0x3fc; i >= 0; i -= 3, j -= 4) {
        r = pic->pal[i];
        g = pic->pal[i + 1];
        b = pic->pal[i + 2];
        pic->pal[j] = b;
        pic->pal[j + 1] = g;
        pic->pal[j + 2] = r;
        pic->pal[j + 3] = 0;
    }
    size = file_FileSizeEx(name);
    buf = (unsigned char *)fmem_TempAlloc(size);
    if (!buf)
        return 2;
    file_OpenEx(name);
    file_ReadEx(buf, size);
    file_CloseEx();
    pos = 0x80;
    for (y = 0; y < pic->height; y++) {
        line = pic->data + pic->width * y;
        for (x = 0; x < h.bpl; ) {
            c = buf[pos++];
            if ((c & 0xc0) == 0xc0) {
                n = c & 0x3f;
                c = buf[pos++];
                if (n > 0) {
                    memset(line + x, c, n);
                    x += n;
                }
            } else {
                line[x++] = c;
            }
        }
    }
    fmem_TempFree(buf);
    SetPictureInfo(pic, name);
    return 0;
}

// 0x4ecc20: the whole file in memory. 1: there is no file; 2: no memory.
int LoadPictureFile(PICTURE *pic, char *name)
{
    int size;
    void *data;

    if (!file_ExistsEx(name))
        return 1;
    file_OpenEx(name);
    size = file_FileSizeEx(name);
    data = fmem_Alloc(size, 0x20, 0);
    if (!data)
        return 2;
    file_OpenEx(name);
    file_ReadEx(data, size);
    file_CloseEx();
    pic->data = (unsigned char *)data;
    pic->size = size;
    return 0;
}

// 0x4ecc90: a DXT file, through a texture, as 32-bit pixels.
int LoadDxtPicture(PICTURE *pic, char *name)
{
    int size, width, height;
    void *data;
    GTexture *tex;

    if (!file_ExistsEx(name))
        return 1;
    file_OpenEx(name);
    size = file_FileSizeEx(name);
    data = fmem_Alloc(size, 0x20, 0);
    if (!data)
        return 2;
    file_OpenEx(name);
    file_ReadEx(data, size);
    file_CloseEx();
    tex = Ghw_LoadTextureFromMemory("DXTTEMP", data, size, 0, 0xc0000000);
    fmem_Free(data);
    Ghw_GetTextureSize(tex, &width, &height);
    pic->width = width;
    pic->height = height;
    pic->size = width * height;
    pic->data = (unsigned char *)fmem_Alloc(pic->size * 4, 0x10, 0);
    Ghw_GetTexturePixels(tex, (DWORD *)pic->data, 0);
    Ghw_DestroyTexture(tex);
    return 0;
}

// The header of a .tga file (18 bytes).
#pragma pack(push, 1)
struct TGAHEAD {
    unsigned char idlen;                        // +0x00
    unsigned char cmaptype;                     // +0x01
    unsigned char type;                         // +0x02
    unsigned short cmapstart;                   // +0x03
    unsigned short cmaplen;                     // +0x05
    unsigned char cmapbits;                     // +0x07
    short xorg, yorg;                           // +0x08
    short width, height;                        // +0x0c
    unsigned char bits;                         // +0x10
    unsigned char desc;                         // +0x11
};
#pragma pack(pop)

// 0x4ecd70: a .tga file (colour mapped, true colour, grey, run length
// true colour) as 32-bit pixels; other kinds give black pixels. The name
// of the picture is the file name without its path and extension. 1:
// there is no file; 2: no memory. near: retail adds the palette to the
// pixels as (n + p) + 2 * n, ours as (p + 2 * n) + n. Tried: n * 2 + n,
// (n << 1) + n, 3 * n, n in a local, &src[...], the sum from buf,
// src + n + n * 2, n + src + n * 2, (int) and (unsigned) casts of n, a
// pointer to a structure of 3 bytes plus n, two or three statements
// (idx = src; idx += n; idx += n * 2).
int LoadTGA(IMAGEFILE *img, char *name)
{
    TGAHEAD head;
    unsigned char *buf;
    unsigned char *dst;
    unsigned char *src;
    unsigned char *idx;
    unsigned char c;
    int size;
    int n, i, j, k, x, y;
    DWORD *a, *b;

    if (!file_ExistsEx(name))
        return 1;
    size = file_FileSizeEx(name);
    for (i = strlen(name); i > 0 && name[i - 1] != '\\'; i--)
        ;
    for (j = i; j < i + 9; j++) {
        if (!name[j] || name[j] == '.') {
            img->name[j - i] = 0;
            break;
        }
        img->name[j - i] = name[j];
    }
    img->name[8] = 0;
    file_OpenEx(name);
    file_ReadEx(&head, sizeof(head));
    file_CloseEx();
    if (img->data) {
        fmem_Free(img->data);
        img->data = 0;
    }
    img->width = head.width;
    img->height = head.height;
    img->size = img->width * img->height;
    img->flags = 0;
    img->data = fmem_Alloc(img->size * 4, 0x20, 0);
    if (!img->data)
        return 2;
    buf = (unsigned char *)malloc(size);
    if (!buf)
        return 2;
    file_OpenEx(name);
    file_ReadEx(buf, size);
    file_CloseEx();
    src = buf + sizeof(head) + head.idlen;
    n = img->size;
    dst = (unsigned char *)img->data;
    switch (head.type) {
    case 1:
        if (head.cmapbits == 24) {
            idx = src + head.cmaplen * 3;
            for (i = 0; i < n; i++) {
                dst[i * 4 + 0] = src[idx[i] * 3 + 0];
                dst[i * 4 + 1] = src[idx[i] * 3 + 1];
                dst[i * 4 + 2] = src[idx[i] * 3 + 2];
                dst[i * 4 + 3] = 0xff;
            }
        } else {
            memset(dst, 0, n * 4);
        }
        break;
    case 2:
        if (head.bits == 24) {
            for (i = 0; i < n; i++) {
                dst[i * 4 + 0] = src[i * 3 + 0];
                dst[i * 4 + 1] = src[i * 3 + 1];
                dst[i * 4 + 2] = src[i * 3 + 2];
                dst[i * 4 + 3] = 0xff;
            }
        } else if (head.bits == 32) {
            memcpy(dst, src, n * 4);
        } else {
            memset(dst, 0, n * 4);
        }
        break;
    case 3:
        if (head.bits == 8) {
            for (i = 0; i < n; i++) {
                dst[i * 4 + 0] = src[i];
                dst[i * 4 + 1] = src[i];
                dst[i * 4 + 2] = src[i];
                dst[i * 4 + 3] = 0xff;
            }
        }
        break;
    case 10:
        if (head.bits == 24) {
            for (i = 0; i < n;) {
                c = *src++;
                if (c & 0x80) {
                    c = (c & 0x7f) + 1;
                    for (k = 0; k < c; k++) {
                        if (i >= n)
                            break;
                        dst[i * 4 + 0] = src[0];
                        dst[i * 4 + 1] = src[1];
                        dst[i * 4 + 2] = src[2];
                        dst[i * 4 + 3] = 0xff;
                        i++;
                    }
                    src += 3;
                } else {
                    c = (c & 0x7f) + 1;
                    for (k = 0; k < c; k++) {
                        if (i >= n)
                            break;
                        dst[i * 4 + 0] = src[0];
                        dst[i * 4 + 1] = src[1];
                        dst[i * 4 + 2] = src[2];
                        src += 3;
                        dst[i * 4 + 3] = 0xff;
                        i++;
                    }
                }
            }
        } else if (head.bits == 32) {
            for (i = 0; i < n;) {
                c = *src++;
                if (c & 0x80) {
                    c = (c & 0x7f) + 1;
                    for (k = 0; k < c; k++) {
                        if (i >= n)
                            break;
                        dst[i * 4 + 0] = src[0];
                        dst[i * 4 + 1] = src[1];
                        dst[i * 4 + 2] = src[2];
                        dst[i * 4 + 3] = src[3];
                        i++;
                    }
                    src += 4;
                } else {
                    c = (c & 0x7f) + 1;
                    for (k = 0; k < c; k++) {
                        if (i >= n)
                            break;
                        dst[i * 4 + 0] = src[0];
                        dst[i * 4 + 1] = src[1];
                        dst[i * 4 + 2] = src[2];
                        dst[i * 4 + 3] = src[3];
                        src += 4;
                        i++;
                    }
                }
            }
        } else {
            memset(dst, 0, n * 4);
        }
        break;
    case 9:
    case 11:
        memset(dst, 0, n * 4);
        break;
    }
    free(buf);
    for (y = 0; y < img->height >> 1; y++) {
        a = (DWORD *)img->data + img->width * y;
        b = (DWORD *)img->data + (img->height - y - 1) * img->width;
        for (x = 0; x < img->width; x++) {
            a[x] ^= b[x];
            b[x] ^= a[x];
            a[x] ^= b[x];
        }
    }
    return 0;
}

// 0x4ed1c0: a .pcx file of 8-bit pixels (with its palette) or of three
// planes, as 32-bit pixels. 1: there is no file; 2: no memory; 3: not 8
// bits.
int LoadPicture(IMAGEFILE *img, char *name)
{
    unsigned char c;
    char v;
    int y;
    int x;
    unsigned char *buf;
    unsigned char val;
    int size, i, n;
    unsigned char *p, *q;
    DWORD *row;
    PCXHEAD h;
    DWORD pal[256];
    unsigned char line[0x1800];

    if (!file_ExistsEx(name))
        return 1;
    size = file_FileSizeEx(name);
    file_OpenEx(name);
    file_ReadEx(&h, sizeof(h));
    if (img->data) {
        fmem_Free(img->data);
        img->data = 0;
    }
    if (h.bits != 8) {
        file_CloseEx();
        return 3;
    }
    img->width = h.xmax - h.xmin + 1;
    img->height = h.ymax - h.ymin + 1;
    img->size = img->width * img->height;
    img->flags = 0;
    img->data = fmem_Alloc(img->size * 4, 0x20, 0);
    if (!img->data) {
        file_CloseEx();
        return 2;
    }
    if (h.planes == 3) {
        file_SeekEx(0x80, 0);
        for (y = 0; y < img->height; y++) {
            for (x = 0; x < h.bpl * 3; ) {
                file_ReadEx(&c, 1);
                if ((c & 0xc0) == 0xc0) {
                    c &= 0x3f;
                    file_ReadEx(&v, 1);
                    n = c;
                    if (n > 0) {
                        // VC6 makes an inline memset from this loop, with
                        // retail's byte load of the value.
                        unsigned char *d = line + x;
                        char t = v;
                        int k;

                        for (k = n; k; k--)
                            *d++ = t;
                        x += n;
                    }
                } else {
                    line[x++] = c;
                }
            }
            row = (DWORD *)img->data + img->width * y;
            for (x = 0; x < img->width; x++)
                *row++ = ((((line[x] + 0xff00) << 8) + line[img->width + x]) << 8) + line[img->width * 2 + x];
        }
    } else {
        file_SeekEx(-0x300, 2);
        file_ReadEx(line, 0x300);
        for (i = 255; i >= 0; i--)
            pal[i] = ((((line[i * 3] + 0xff00) << 8) + line[i * 3 + 1]) << 8) + line[i * 3 + 2];
        buf = (unsigned char *)fmem_TempAlloc(size - 0x380);
        if (!buf) {
            file_CloseEx();
            return 2;
        }
        p = buf;
        file_SeekEx(0x80, 0);
        file_ReadEx(buf, size - 0x380);
        for (y = 0; y < img->height; y++) {
            row = (DWORD *)img->data + img->width * y;
            for (x = 0; x < h.bpl; ) {
                c = *p++;
                if ((c & 0xc0) == 0xc0) {
                    c &= 0x3f;
                    val = *p++;
                    for (i = 0; i < c; i++)
                        row[x++] = pal[val];
                } else {
                    row[x++] = pal[c];
                }
            }
        }
        fmem_TempFree(buf);
    }
    file_CloseEx();
    SetImageInfo(img, name);
    return 0;
}

// 0x4ed540
void InitPicture(PICTURE *pic)
{
    memset(pic, 0, sizeof(*pic));
}

// 0x4ed560
void InitImage(IMAGEFILE *img)
{
    memset(img, 0, sizeof(*img));
}


// 0x4ec330: the light of a shot (action.cpp and weapon.cpp call it
// MuzzleLight).
void MuzzleLight(LIGHTOWNER *obj, VECTOR *pos)
{
    if (!obj->light)
        obj->light = AddLight(pos, 0x18000, CColor(0xffe0a0), 3, -1);
    SetLightFade(obj->light, 4, 5);
    SetLightOwner(obj->light, obj, 0);
    MoveLight(obj->light, pos);
    SetLightIntensity(obj->light, 1.0f);
}
