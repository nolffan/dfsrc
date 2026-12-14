// chardefs.cpp -- the character classes of the multiplayer game: the
// "charattr.def" file (the bonuses and penalties of each class, its
// camouflage and its special attributes), the switches that disable each
// attribute, the record of the current player that is saved with the
// game, and the test of the view and a point in a triangle.
// Reconstructed for dfsrc from dfbhd.exe (0x418190..0x4194b0); the
// thirteenth object of the link. The name of the file is ours.

#include "dfint.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "object.h"
#include "client.h"
#include "sky.h"
#include "display.h"

// A configuration file of the C library (0x6c bytes).
struct CFGFILE {
    char unknown00[0x6c];
};

// An attribute name of "ATTRIBUTES" and its bit.
struct ATTRNAME {
    char name[16];
    int bit;
};

// The record of the current player in the save file (0x44 bytes).
struct PLAYERREC {
    char name[16];                              // +0x00
    int unknown10;                              // +0x10
    int unknown14;                              // +0x14
    char name2[0x24];                           // +0x18
    int unknown3c;                              // +0x3c
    int unknown40;                              // +0x40
};

// A vertex of a collision mesh (8 bytes).
struct SVERT {
    short x, y, z, w;
};

// A transform matrix of the renderer (empty constructor).
struct RMATRIX {
    float m[16];
    RMATRIX() {}
};

extern "C" {
void Error(char *message);                                   // 0x4c5ee0
int Crc32(void *p, int size);                             // 0x4c6010
int CfgOpen(char *name, CFGFILE *f);                         // 0x566200
void CfgClose(CFGFILE *f);                                   // 0x566300
DFINT CfgFindSection(char *section, CFGFILE *f);               // 0x5663e0
int CfgGetValue(char *section, char *key, int a, int b, void *out, int type, int count, CFGFILE *f); // 0x5674b0
int CfgGetFirst(char *key, char *buf, int size, int a, int type, int index, CFGFILE *f); // 0x5671f0
int CfgGetNext(char *key, char *buf, int size, int a, int type, int index, CFGFILE *f); // 0x566c50
int ClipSphere(VIEW *v, VECTOR *p, int r);
int LoadCharAttrs(void);
void SetAttrMask(unsigned int mask);
int GetAttrMask(void);
void EnableAttr(int attr, int on);
int HasCharAttr(char id, int bit);
int CharAttrsOn(void);
int GetCammo(char id, char attr);
int GetCharValue(char id, char attr, int *out);
int SetCharValue(char id, char attr, float value);
int CharAttrCheck(char id, int crc);
void ReadPlayerRec(char *name);
void WritePlayerRec(void);
int PointInTriangle(int *p, short *idx, short *verts, unsigned char axes);
}

extern int g_PlayerRec872368;                                // 0x872368
extern "C" FILE *g_CmdRecord;                                // 0x87239c (pilot.cpp)
extern "C" FILE *g_CmdReplay;                                // 0x8723a0 (pilot.cpp)
extern struct CMDREC g_ReplayRec;                            // 0x8723a4 (overlay.cpp)
extern char g_PlayerName[];                                  // 0x9f1f28
extern int g_Player9f1f38;                                   // 0x9f1f38
extern int g_Player9f1f3c;                                   // 0x9f1f3c
extern char g_9f1f62[];                                      // 0x9f1f62
extern int g_Player9f2148;                                   // 0x9f2148
extern int g_Player9f2468;                                   // 0x9f2468

// The index of a character class: the ids are 1..14.
#define CHARINDEX(id) ((char)(((id) - 1) & 0xf))

static ATTRNAME g_AttrNames[] = {                            // 0x622fb0
    { "AutoScope", 1 },
    { "SpreadBonus", 2 },
    { "KnifeBonus", 4 },
    { "Medic", 8 },
    { "AutoLob", 0x10 },
    { "WaterGirl", 0x20 },
    { "", 0 },
};

RMATRIX g_ViewMatrix;                                        // 0x418190 (its initialiser)

char g_CharSection[0x80];                                    // 0x715ac8
int g_AttrOff[14];                                           // 0x715b48, not 0: the attribute is off
CHARATTR g_CharAttrs[14];                                    // 0x715b80

// The view that SetCamera starts from (game.h's CAMERA, 0x40 bytes).
struct VIEWSPEC {
    int unknown00;
    PLACE place;                                // +0x04
    int width;                                  // +0x1c
    int height;                                 // +0x20
    int left;                                   // +0x24
    int top;                                    // +0x28
    int right;                                  // +0x2c
    int bottom;                                 // +0x30
    int unknown34[2];
    int fov;                                    // +0x3c, 16.16 degrees
};

// A matrix of floats (Direct3D).
struct FMATRIX {
    float m[16];
};

extern "C" {
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0 (fixmath.cpp)
void IdentityMatrix(MATRIX *m);                              // 0x55e960
void AxisMatrix(MATRIX *m, int axis, int c, int s);          // 0x55e990
void TranslationMatrix(MATRIX *m, int x, int y, int z);      // 0x55ea30
void MulMatrix(MATRIX *a, MATRIX *b, MATRIX *out);           // 0x55ea70
void FIdentity(FMATRIX *m);                                  // 0x55d650
void FAxisMatrix(FMATRIX *m, int axis, int c, int s);        // 0x55dad0
void FTranslation(FMATRIX *m, float x, float y, float z);    // 0x55d680
FMATRIX *FMulMatrix(FMATRIX *a, FMATRIX *b);                 // 0x55d780
FMATRIX *FMatrixInvert(FMATRIX *m);                          // 0x55d920
void MatrixRow3(MATRIX *m, VECTOR *v);                       // 0x55e330
}

extern "C" void SetCamera(VIEW *v, VIEWSPEC *c);

// The fields of a VIEW that client.h does not name.
#define VIEWF(v, T, off) (*(T *)((char *)(v) + (off)))

// near: 21 bytes short; the order of the float terms of the planes (the
// zeros are volatile here: retail adds them from the stack). Wave 4: the
// constant of the angle is 0.01745329 / 65536.0 (the double of retail
// at 0x6115b8), not pi / 180 / 65536.
// 0x4181a0: sets up a view from a camera: the focal length from the field
// of view, the planes of the view (2.22: near, left, right, top, bottom),
// the size and the centre of the screen, the place, the matrix of the
// view (fixed point and Direct3D), and the planes in the world (floats).
void SetCamera(VIEW *v, VIEWSPEC *c)
{
    int half;
    int focal;
    int ca;
    int sa;
    int cb;
    int sb;
    int nca;
    float fx;
    volatile float fy;
    volatile float fz;
    volatile float ox;
    volatile float oy;
    volatile float oz;
    float k;
    float x;
    float y;
    float z;
    float eye[3];
    FMATRIX inv;
    FMATRIX rz;
    FMATRIX rx;
    FMATRIX ry;
    FMATRIX t;
    MATRIX mz;
    MATRIX mx;
    MATRIX my;
    MATRIX mt;
    double a;
    double b;

    half = c->fov >> 1;
    a = half * (0.01745329 / 65536.0);
#ifdef DFSRC_MODERN
    /* Hor+: a view wider than 4:3 sees more at its sides (the planes of
     * the view); the field of view stays the one of a 4:3 view
     * (display.cpp, texcache.cpp's SetViewMatrix) */
    a = atan(tan(a) * display_Aspect((float)(c->right - c->left + 1),
                                     (float)(c->bottom - c->top + 1)));
#endif
    focal = (int)((c->right - c->left + 1) * 0.5 / tan(a) + 0.5);
    ca = (int)(cos(a) * 4194304.0);
    sa = (int)(sin(a) * 4194304.0);
    b = atan2((double)((c->bottom - c->top + 2) >> 1) / focal, 1.0);
    cb = (int)(cos(b) * 4194304.0);
    sb = (int)(sin(b) * 4194304.0);
    v->planes[0].x = 0x400000;
    v->planes[0].y = 0;
    v->planes[0].z = 0;
    v->planes[0].d = 0x800;
    v->planes[1].x = sa;
    v->planes[1].y = nca = -ca;
    v->planes[1].z = 0;
    v->planes[1].d = 0;
    v->planes[2].x = v->planes[1].x;
    v->planes[2].y = -v->planes[1].y;
    v->planes[2].z = 0;
    v->planes[2].d = 0;
    v->planes[3].x = sb;
    v->planes[3].y = 0;
    v->planes[3].z = -cb;
    v->planes[3].d = 0;
    v->planes[4].x = v->planes[3].x;
    v->planes[4].y = 0;
    v->planes[4].z = -v->planes[3].z;
    v->planes[4].d = 0;
    v->focal = focal;
    VIEWF(v, int, 0x34) = c->right - c->left + 1;
    VIEWF(v, int, 0x38) = c->bottom - c->top + 1;
    VIEWF(v, int, 0x44) = (VIEWF(v, int, 0x34) >> 1) + c->left;
    VIEWF(v, int, 0x48) = (VIEWF(v, int, 0x38) >> 1) + c->top;
    v->cx = VIEWF(v, int, 0x44) << 16;
    v->cy = VIEWF(v, int, 0x48) << 16;
    VIEWF(v, int, 0) = c->unknown00;
    VIEWF(v, PLACE, 4) = c->place;
    VIEWF(v, int, 0x1c) = c->width;
    VIEWF(v, int, 0x20) = c->height;
    VIEWF(v, int, 0x24) = c->left;
    VIEWF(v, int, 0x28) = c->top;
    VIEWF(v, int, 0x2c) = c->right;
    VIEWF(v, int, 0x30) = c->bottom;
    VIEWF(v, int, 0x3c) = c->fov;
    SinCos2(VIEWF(v, int, 0x10), &VIEWF(v, int, 0x58), &VIEWF(v, int, 0x54));
    SinCos2(VIEWF(v, int, 0x14), &VIEWF(v, int, 0x60), &VIEWF(v, int, 0x5c));
    SinCos2(VIEWF(v, int, 0x18), &VIEWF(v, int, 0x68), &VIEWF(v, int, 0x64));
    IdentityMatrix(&VIEWF(v, MATRIX, 0xbc));
    AxisMatrix(&mz, 2, VIEWF(v, int, 0x54), -VIEWF(v, int, 0x58));
    AxisMatrix(&mx, 1, VIEWF(v, int, 0x5c), -VIEWF(v, int, 0x60));
    AxisMatrix(&my, 0, VIEWF(v, int, 0x64), -VIEWF(v, int, 0x68));
    TranslationMatrix(&mt, -VIEWF(v, int, 4), -VIEWF(v, int, 8), -VIEWF(v, int, 0xc));
    MulMatrix(&mt, &VIEWF(v, MATRIX, 0xbc), &VIEWF(v, MATRIX, 0xbc));
    MulMatrix(&mz, &VIEWF(v, MATRIX, 0xbc), &VIEWF(v, MATRIX, 0xbc));
    MulMatrix(&mx, &VIEWF(v, MATRIX, 0xbc), &VIEWF(v, MATRIX, 0xbc));
    MulMatrix(&my, &VIEWF(v, MATRIX, 0xbc), &VIEWF(v, MATRIX, 0xbc));
    FIdentity(&VIEWF(v, FMATRIX, 0xfc));
    FAxisMatrix(&rz, 2, VIEWF(v, int, 0x54), VIEWF(v, int, 0x58));
    FAxisMatrix(&rx, 1, VIEWF(v, int, 0x5c), VIEWF(v, int, 0x60));
    FAxisMatrix(&ry, 0, VIEWF(v, int, 0x64), VIEWF(v, int, 0x68));
    FTranslation(&t, VIEWF(v, int, 8) * (1.0f / 65536.0f), -VIEWF(v, int, 0xc) * (1.0f / 65536.0f),
                 -VIEWF(v, int, 4) * (1.0f / 65536.0f));
    VIEWF(v, FMATRIX, 0xfc) = *FMulMatrix(&VIEWF(v, FMATRIX, 0xfc), &t);
    VIEWF(v, FMATRIX, 0xfc) = *FMulMatrix(&VIEWF(v, FMATRIX, 0xfc), &rz);
    VIEWF(v, FMATRIX, 0xfc) = *FMulMatrix(&VIEWF(v, FMATRIX, 0xfc), &rx);
    VIEWF(v, FMATRIX, 0xfc) = *FMulMatrix(&VIEWF(v, FMATRIX, 0xfc), &ry);
    inv = *FMatrixInvert(&VIEWF(v, FMATRIX, 0xfc));
    MatrixRow3((MATRIX *)&inv, (VECTOR *)eye);
    ox = 0;
    oy = 0;
    oz = 0;
    k = ca * (1.0f / 4194304.0f);
    fx = sa * (1.0f / 4194304.0f);
    x = inv.m[8] * fx + inv.m[0] * k + ox;
    VIEWF(v, float, 0x13c) = x;
    y = inv.m[9] * fx + inv.m[1] * k + oy;
    VIEWF(v, float, 0x140) = y;
    VIEWF(v, float, 0x144) = z = inv.m[10] * fx + inv.m[2] * k + oz;
    VIEWF(v, float, 0x148) = -(z * eye[2] + y * eye[1] + x * eye[0]);
    k = nca * (1.0f / 4194304.0f);
    x = inv.m[8] * fx + inv.m[0] * k + ox;
    VIEWF(v, float, 0x14c) = x;
    y = inv.m[9] * fx + inv.m[1] * k + oy;
    VIEWF(v, float, 0x150) = y;
    VIEWF(v, float, 0x154) = z = inv.m[10] * fx + inv.m[2] * k + oz;
    VIEWF(v, float, 0x158) = -(z * eye[2] + y * eye[1] + x * eye[0]);
    fy = 0;
    fz = 0;
    k = -cb * (1.0f / 4194304.0f);
    fx = sb * (1.0f / 4194304.0f);
    x = inv.m[8] * fx + inv.m[4] * k + fy;
    VIEWF(v, float, 0x15c) = x;
    y = inv.m[9] * fx + inv.m[5] * k + fz;
    VIEWF(v, float, 0x160) = y;
    VIEWF(v, float, 0x164) = z = inv.m[10] * fx + inv.m[6] * k + oz;
    VIEWF(v, float, 0x168) = -(z * eye[2] + y * eye[1] + x * eye[0]);
    k = cb * (1.0f / 4194304.0f);
    x = inv.m[8] * fx + inv.m[4] * k + fy;
    VIEWF(v, float, 0x16c) = x;
    y = inv.m[9] * fx + inv.m[5] * k + fz;
    VIEWF(v, float, 0x170) = y;
    VIEWF(v, float, 0x174) = z = inv.m[10] * fx + inv.m[6] * k + oz;
    VIEWF(v, float, 0x178) = -(z * eye[2] + y * eye[1] + x * eye[0]);
    x = inv.m[8] + fy + ox;
    y = inv.m[9] + fz + oy;
    z = inv.m[10] + oz + oz;
    VIEWF(v, float, 0x17c) = x;
    VIEWF(v, float, 0x180) = y;
    VIEWF(v, float, 0x184) = z;
    VIEWF(v, float, 0x188) = -(z * eye[2] + y * eye[1] + x * eye[0]);
}

// 0x4187e0: the clip flags of a sphere against the planes of the view (1:
// outside); a sphere that is not outside is projected to the screen.
// The store of 0 to clip comes first: it gives clip the slot -4 and x the
// slot of p, as in retail.
int ClipSphere(VIEW *v, VECTOR *p, int r)
{
    int y;
    int z;
    int clip;
    int d;
    int n;
    int s;
    int x;

    clip = 0;
    x = p->x;
    y = p->y;
    z = p->z;
    v->clip = 1;
    d = FixedMul22(x, v->planes[0].x) - v->planes[0].d;
    if (d < -r)
        return 1;
    if (d - r > g_Sky.fogdist)
        return 1;
    n = FixedMul(r, 0x12000);
    if (d <= n)
        clip = 2;
    d = FixedMul22(v->planes[1].x, x) + FixedMul22(v->planes[1].y, y);
    if (d < -r)
        return 1;
    if (d <= n)
        clip |= 4;
    d = FixedMul22(v->planes[2].x, x) + FixedMul22(v->planes[2].y, y);
    if (d < -r)
        return 1;
    if (d <= n)
        clip |= 8;
    d = FixedMul22(v->planes[3].x, x) + FixedMul22(v->planes[3].z, z);
    if (d < -r)
        return 1;
    if (d <= n)
        clip |= 0x10;
    d = FixedMul22(v->planes[4].x, x) + FixedMul22(v->planes[4].z, z);
    if (d < -r)
        return 1;
    if (d <= n)
        clip |= 0x20;
    if (x < r) {
        v->clip = 0x3e;
        v->scale = 0x10000000;
        return 0x3e;
    }
    s = FixedDiv(0x10000, x);
    s = FixedMul(s, v->focal << 16);
    n = FixedMul(s, r);
    v->clip = clip;
    v->scale = n;
    p->x = v->cx - FixedMul(y, s);
    p->y = v->cy - FixedMul(z, s);
    p->z = x;
    return clip;
}

// The bit of an attribute name; 0 for an unknown name.
static inline int AttrBit(char *name)
{
    ATTRNAME *a = g_AttrNames;

    if (name) {
        for (; a->name[0]; a++) {
            if (!_stricmp(a->name, name))
                return a->bit;
        }
    }
    return 0;
}

// 0x418a20: reads the 14 character classes of "charattr.def".
int LoadCharAttrs(void)
{
    unsigned int i;
    CFGFILE f;
    char msg[128];
    CHARATTR *c;
    int n;

    i = 0;
    memset(g_CharAttrs, 0, sizeof(g_CharAttrs));
    if (CfgOpen("charattr.def", &f)) {
        for (c = g_CharAttrs; i < 14; i++, c++) {
            sprintf(g_CharSection, "CHARACTER%d", i + 1);
            if (!CfgFindSection(g_CharSection, &f))
                break;
            c->used = 1;
            CfgGetValue(g_CharSection, "STEALTH", 0, 0, &c->stealth, 2, 1, &f);
            CfgGetValue(g_CharSection, "HPBONUS", 0, 0, &c->hpbonus, 2, 1, &f);
            CfgGetValue(g_CharSection, "MANABONUS", 0, 0, &c->manabonus, 2, 1, &f);
            CfgGetValue(g_CharSection, "RECOIL_MUTE", 0, 0, &c->recoil, 2, 1, &f);
            CfgGetValue(g_CharSection, "XHAIR_MUTE", 0, 0, &c->xhair, 2, 1, &f);
            CfgGetValue(g_CharSection, "XHAIRDX_MUTE", 0, 0, &c->xhairdx, 2, 1, &f);
            CfgGetValue(g_CharSection, "SCOPE_MUTE", 0, 0, &c->scope, 2, 1, &f);
            CfgGetValue(g_CharSection, "RELOAD_MUTE", 0, 0, &c->reload, 2, 1, &f);
            CfgGetValue(g_CharSection, "JUNGLE_CAMMO", 0, 0, &c->jungle, 1, 1, &f);
            CfgGetValue(g_CharSection, "DESERT_CAMMO", 0, 0, &c->desert, 1, 1, &f);
            CfgGetValue(g_CharSection, "ARCTIC_CAMMO", 0, 0, &c->arctic, 1, 1, &f);
            CfgGetValue(g_CharSection, "RUN_MODIFIER", 0, 0, &c->run, 1, 1, &f);
            CfgFindSection(g_CharSection, &f);
            if (CfgGetFirst("ATTRIBUTES", g_CharSection, 0x7f, 0, 4, 1, &f)) {
                c->flags |= AttrBit(g_CharSection);
                n = 2;
                while (CfgGetNext("ATTRIBUTES", g_CharSection, 0x7f, 0, 4, n++, &f))
                    c->flags |= AttrBit(g_CharSection);
            }
            c->id = i + 1;
        }
        CfgClose(&f);
        return 1;
    }
    sprintf(msg, "Server ERROR! Could not load charattr definitions.");
    Error(msg);
    return 0;
}

// 0x418d80: the attributes that the server turns off (the bits of its
// options). near: retail repeats the "and 0xff" of the byte for each bit
// (also `and $0xff; and $1` for the bit 0); VC6 here computes the byte one
// time. Tried: an inline function with an unsigned char parameter, an
// unsigned char or char local, a volatile local (a load from the stack
// for each bit), `(mask & 0xff) >> n`, a pointer cast of &mask, bit-field
// structures (as the parameter and through a cast).
void SetAttrMask(unsigned int mask)
{
    g_AttrOff[13] = (unsigned char)mask & 1;
    g_AttrOff[0] = ((unsigned char)mask >> 1) & 1;
    g_AttrOff[6] = ((unsigned char)mask >> 2) & 1;
    g_AttrOff[5] = ((unsigned char)mask >> 3) & 1;
    g_AttrOff[7] = ((unsigned char)mask >> 4) & 1;
    g_AttrOff[9] = ((unsigned char)mask >> 5) & 1;
    g_AttrOff[3] = (mask >> 12) & 1;
    g_AttrOff[4] = (mask >> 13) & 1;
}

// 0x418e20
int GetAttrMask(void)
{
    int mask = 0;

    if (g_AttrOff[13])
        mask = 1;
    if (g_AttrOff[0])
        mask |= 2;
    if (g_AttrOff[6])
        mask |= 4;
    if (g_AttrOff[5])
        mask |= 8;
    if (g_AttrOff[7])
        mask |= 0x10;
    if (g_AttrOff[9])
        mask |= 0x20;
    if (g_AttrOff[3])
        mask |= 0x1000;
    if (g_AttrOff[4])
        mask |= 0x2000;
    return mask;
}

// 0x418ea0
void EnableAttr(int attr, int on)
{
    g_AttrOff[attr] = on == 0;
}

// 0x418ec0: has the class id the special attribute bit?
int HasCharAttr(char id, int bit)
{
    char i = CHARINDEX(id);

    if (g_AttrOff[0])
        return 0;
    if (!g_CharAttrs[i].used)
        return 0;
    return (g_CharAttrs[i].flags & bit) != 0;
}

// 0x418f10
int CharAttrsOn(void)
{
    return g_AttrOff[0] == 0;
}

// 0x418f20: the camouflage of the class id for a terrain (10: jungle, 11:
// desert, 12: arctic).
int GetCammo(char id, char attr)
{
    char i = CHARINDEX(id);

    if (!g_CharAttrs[i].used)
        return 0;
    switch (attr) {
    case 10:
        return g_CharAttrs[i].jungle;
    case 11:
        return g_CharAttrs[i].desert;
    case 12:
        return g_CharAttrs[i].arctic;
    }
    return 0;
}

// 0x418f70
int GetCharValue(char id, char attr, int *out)
{
    char i = CHARINDEX(id);

    if (g_CharAttrs[i].used && !g_AttrOff[attr]) {
        switch (attr) {
        case 10:
            *out = g_CharAttrs[i].jungle;
            return 1;
        case 11:
            *out = g_CharAttrs[i].desert;
            return 1;
        case 12:
            *out = g_CharAttrs[i].arctic;
            return 1;
        case 13:
            *out = g_CharAttrs[i].run;
            return 1;
        }
    }
    return 0;
}

// 0x419010
int SetCharValue(char id, char attr, float value)
{
    char i = CHARINDEX(id);

    if (g_CharAttrs[i].used && !g_AttrOff[attr]) {
        switch (attr) {
        case 0:
            g_CharAttrs[i].flags = (int)value;
            return 1;
        case 2:
            g_CharAttrs[i].stealth = value;
            return 1;
        case 3:
            g_CharAttrs[i].hpbonus = value;
            return 1;
        case 4:
            g_CharAttrs[i].manabonus = value;
            return 1;
        case 5:
            g_CharAttrs[i].recoil = value;
            return 1;
        case 6:
            g_CharAttrs[i].xhair = value;
            return 1;
        case 8:
            g_CharAttrs[i].xhairdx = value;
            return 1;
        case 7:
            g_CharAttrs[i].scope = value;
            return 1;
        case 9:
            g_CharAttrs[i].reload = value;
            return 1;
        }
    }
    return 0;
}

// 0x419130: the checksum of the class id, xor crc (0: the same class).
int CharAttrCheck(char id, int crc)
{
    char i = CHARINDEX(id);

    if (!g_CharAttrs[i].used)
        return 0;
    if (g_CharAttrs[i].id != id)
        return 0;
    return Crc32(&g_CharAttrs[i], sizeof(CHARATTR)) ^ crc;
}

// 0x419180
// near: the order of the loads and stores of unknown10 and unknown14
// around the inline strcpy (retail loads unknown14 before the first
// rep movsb and stores it before the second rep movsl). Tried without
// result: the other order of the two stores, the stores before the first
// strcpy, volatile stores. Wave 6: a copy of the two values as one
// structure of two ints gives the same code as the two assignments.
void ReadPlayerRec(char *name)
{
    PLAYERREC rec;

    g_CmdReplay = fopen(name, "rb");
    if (g_CmdReplay) {
        fread(&rec, sizeof(rec), 1, g_CmdReplay);
        fread(&g_ReplayRec, 0x14, 1, g_CmdReplay);
        strcpy(g_PlayerName, rec.name);
        g_Player9f1f38 = rec.unknown10;
        g_Player9f1f3c = rec.unknown14;
        strcpy(g_9f1f62, rec.name2);
        g_Player9f2468 = rec.unknown3c;
        g_Player9f2148 = rec.unknown40;
        g_PlayerRec872368 = 0;
    }
}

// 0x419250
void WritePlayerRec(void)
{
    PLAYERREC rec;

    strcpy(rec.name, g_PlayerName);
    rec.unknown10 = g_Player9f1f38;
    rec.unknown14 = g_Player9f1f3c;
    strcpy(rec.name2, g_9f1f62);
    rec.unknown3c = g_Player9f2468;
    rec.unknown40 = g_Player9f2148;
    fwrite(&rec, sizeof(rec), 1, g_CmdRecord);
}

// 0x4192f0: is the point p inside the triangle idx of verts, in the plane
// of the two axes (1: x and y, 2: x and z, 4: y and z)?
int PointInTriangle(int *p, short *idx, short *verts, unsigned char axes)
{
    int px;
    int py;
    int u[4];
    int w[4];
    int i;
    int n;
    int a;
    int b;
    int c;

    px = p[0];
    py = p[1];
    if (axes & 1) {
        px = p[0];
        py = p[1];
        for (i = 0; i < 3; i++) {
            u[i] = verts[idx[i] * 4] << 8;
            w[i] = verts[idx[i] * 4 + 1] << 8;
        }
    } else if (axes & 2) {
        px = p[0];
        py = p[2];
        for (i = 0; i < 3; i++) {
            u[i] = verts[idx[i] * 4] << 8;
            w[i] = verts[idx[i] * 4 + 2] << 8;
        }
    } else if (axes & 4) {
        px = p[1];
        py = p[2];
        for (i = 0; i < 3; i++) {
            u[i] = verts[idx[i] * 4 + 1] << 8;
            w[i] = verts[idx[i] * 4 + 2] << 8;
        }
    }
    u[3] = u[0];
    w[3] = w[0];
    n = 0;
    a = w[0] >= py;
    for (i = 0; i < 3 && n < 2; i++) {
        b = w[i + 1] >= py;
        if (a != b) {
            c = (u[i] < px) | (u[i + 1] >= px ? 0 : 2);
            if (c != 3) {
                if (c == 0)
                    n++;
                else if (u[i] + FixedMul(py - w[i], FixedDiv(u[i + 1] - u[i], w[i + 1] - w[i])) >= px)
                    n++;
            }
        }
        a = b;
    }
    return n == 1;
}
