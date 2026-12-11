// hud.cpp -- the HUD: its positions (hudpos.def) and effects (hudfx.def),
// its textures (compring.tga, ...), the MFD pages, the scope, the mission
// text, the target camera. Reconstructed for dfsrc from dfbhd.exe
// (0x5009c0..0x506730). The name of the file is ours.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "render1.h"
#include "hud.h"
#include "tokfile.h"
#include "object.h"
#include "world.h"
#include "render.h"
#include "weapon.h"

extern "C" {
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750 (fixmath.cpp)
USERPOINT *FindUserPoint(MODEL *model, char *name);          // 0x518ab0
void VecToD3D(D3DVECTOR *out, VECTOR *v);                    // 0x55d5d0 (fixmath.cpp)
}

// The initialisers 0x5009c0..0x5009f0 are only `ret`: four globals of
// classes with empty constructors (not known yet).
struct HUDUNKNOWN {
    int unknown00;
    HUDUNKNOWN() {}
};
HUDUNKNOWN g_HudUnknown1;                                    // (0x5009c0)
HUDUNKNOWN g_HudUnknown2;                                    // (0x5009d0)
HUDUNKNOWN g_HudUnknown3;                                    // (0x5009e0)
HUDUNKNOWN g_HudUnknown4;                                    // (0x5009f0)

extern int g_Unknown9f2124;                                  // 0x9f2124, a bit number

int g_HudOn;                                                 // 0xbf6b50
HUDTARGET g_HudTargets[64];                                  // 0xbeab48
unsigned short g_HitSides[4];                                // 0xbeaf48, frames to show a hit on each side
int g_Unknownbf5d20[0x300];                                  // 0xbf5d20
int g_HudItemOn[23];                                         // 0xbf6ddc
unsigned char g_HudItemMask[23];                             // 0xbf6e38
int g_Unknownbf6eec;                                         // 0xbf6eec
int g_Unknownbf6ef0;                                         // 0xbf6ef0
extern int g_AmmoFadeStart;                                  // 0xbf6ea0 (hudmisc.cpp)
int g_Unknownbf6e90;                                         // 0xbf6e90
int g_Unknownbf6eb0;                                         // 0xbf6eb0

// The names of the HUD pictures: 3DIHud and 3DIPower1..8.
char g_HudPictures[9][16];                                   // 0xbeaab8

// 0x500a00: a line of the file of the HUD pictures; 1 when it is known.
int ParseHudPicture(TOKENS *tokens, int line)
{
    if (!tokens)
        return 0;
    if (!_stricmp(tokens->token[0], "3DIHud")) {
        strcpy(g_HudPictures[0], tokens->token[1]);
        return 1;
    }
    if (!_stricmp(tokens->token[0], "3DIPower1")) {
        strcpy(g_HudPictures[1], tokens->token[1]);
        return 1;
    }
    if (!_stricmp(tokens->token[0], "3DIPower2")) {
        strcpy(g_HudPictures[2], tokens->token[1]);
        return 1;
    }
    if (!_stricmp(tokens->token[0], "3DIPower3")) {
        strcpy(g_HudPictures[3], tokens->token[1]);
        return 1;
    }
    if (!_stricmp(tokens->token[0], "3DIPower4")) {
        strcpy(g_HudPictures[4], tokens->token[1]);
        return 1;
    }
    if (!_stricmp(tokens->token[0], "3DIPower5")) {
        strcpy(g_HudPictures[5], tokens->token[1]);
        return 1;
    }
    if (!_stricmp(tokens->token[0], "3DIPower6")) {
        strcpy(g_HudPictures[6], tokens->token[1]);
        return 1;
    }
    if (!_stricmp(tokens->token[0], "3DIPower7")) {
        strcpy(g_HudPictures[7], tokens->token[1]);
        return 1;
    }
    if (!_stricmp(tokens->token[0], "3DIPower8")) {
        strcpy(g_HudPictures[8], tokens->token[1]);
        return 1;
    }
    return 0;
}

struct SNDSET;
struct SNDBANK;
extern "C" {
int ParseFile(char *file, PARSEFN fn, int magic);            // 0x4c6230
SNDSET *FindSoundSet(char *name, SNDBANK *bank);             // 0x562a40 (sndtrig.c)
CModel *LoadGpmModel(char *name, int *size);                 // 0x5187a0 (gpm.cpp)
}
int ParseHudPos(TOKENS *tokens, int line);                   // 0x504230
void ResetHud(void);                                         // 0x500f90
extern char g_SoundBank[];                                   // 0x9fb900
extern OBJECT *g_PathObjects;                                // 0x71590c, 768
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698 (items.cpp)
#define g_Unknown715720 (*(int *)((char *)&g_MapHeader + 0x88)) // 0x715720
extern OBJECT *g_GridObj;                                    // 0xbf6ef8 (hudmisc.cpp)
extern int g_CompassNorth;                                   // 0xbf6ef4
extern int g_MsTextX;                                        // 0xbf6a3c
extern int g_MsTextY;                                        // 0xbf6a40
extern int g_MsTextCentred;                                  // 0xbf6a44
extern int g_Unknownbf6b28[8];                               // 0xbf6b28
extern int g_Unknownbf6b24;                                  // 0xbf6b24
extern int g_Unknownbf6b48;                                  // 0xbf6b48
extern int g_Unknownbf6b4c;                                  // 0xbf6b4c
extern char g_bf0058[];                                      // 0xbf0058
SNDSET *g_LockOnSound;                                       // 0xbf6b20

// 0x500bd0 (near: the north of the compass is a shl, retail neg, sbb):
// the start of the HUD: the default and the hudfx.def names of
// the HUD models and their load, the lock-on sound, the place of the
// mission text, hudpos.def, the reset of the HUD, the object of the grid
// (kind 0x7fb) and the north of the compass. Retail clears 0xbf0058..
// 0xbf0284 as one block (the globals of hud.cpp and hudmisc.cpp there are
// one structure in retail).
void InitHud(void)
{
    int size;
    OBJECT *o;
    int i;

    strcpy(g_HudPictures[0], "hud");
    strcpy(g_HudPictures[1], "invul");
    strcpy(g_HudPictures[2], "invul");
    strcpy(g_HudPictures[3], "invul");
    strcpy(g_HudPictures[4], "invul");
    strcpy(g_HudPictures[5], "invul");
    strcpy(g_HudPictures[6], "invul");
    strcpy(g_HudPictures[7], "invul");
    strcpy(g_HudPictures[8], "invul");
    ParseFile("hudfx.def", ParseHudPicture, 0x2a5a8ead);
    if (!g_Unknownbf6b24)
        g_Unknownbf6b24 = (int)LoadGpmModel(g_HudPictures[0], &size);
    if (!g_Unknownbf6b28[0])
        g_Unknownbf6b28[0] = (int)LoadGpmModel(g_HudPictures[1], &size);
    if (!g_Unknownbf6b28[1])
        g_Unknownbf6b28[1] = (int)LoadGpmModel(g_HudPictures[2], &size);
    if (!g_Unknownbf6b28[2])
        g_Unknownbf6b28[2] = (int)LoadGpmModel(g_HudPictures[3], &size);
    if (!g_Unknownbf6b28[3])
        g_Unknownbf6b28[3] = (int)LoadGpmModel(g_HudPictures[4], &size);
    if (!g_Unknownbf6b28[4])
        g_Unknownbf6b28[4] = (int)LoadGpmModel(g_HudPictures[5], &size);
    if (!g_Unknownbf6b28[5])
        g_Unknownbf6b28[5] = (int)LoadGpmModel(g_HudPictures[6], &size);
    if (!g_Unknownbf6b28[6])
        g_Unknownbf6b28[6] = (int)LoadGpmModel(g_HudPictures[7], &size);
    if (!g_Unknownbf6b28[7])
        g_Unknownbf6b28[7] = (int)LoadGpmModel(g_HudPictures[8], &size);
    g_Unknownbf6b48 = 0;
    g_Unknownbf6b4c = 0;
    g_LockOnSound = FindSoundSet("LPLOCKONME", (SNDBANK *)g_SoundBank);
    g_MsTextX = 10;
    g_MsTextY = 10;
    g_MsTextCentred = 0;
    ParseFile("hudpos.def", ParseHudPos, 0x2a5a8ead);
    memset(g_bf0058, 0, 0x22c);
    ResetHud();
    for (i = 0, o = g_PathObjects; i < 0x300; i++, o++) {
        if (o->def && o->def->kind == 0x7fb) {
            g_GridObj = o;
            break;
        }
    }
    if ((g_Unknown715720 & 0x20) != 0)
        g_CompassNorth = 0x80000000;
    else
        g_CompassNorth = 0;
}

// 0x500f70
void SetHudOn(int on)
{
    g_HudOn = on;
}

// 0x500f80
int HudOn(void)
{
    return g_HudOn;
}

// 0x500f90
void ResetHud(void)
{
    int i;

    memset(g_HudTargets, 0, sizeof(g_HudTargets));
    memset(g_Unknownbf5d20, 0, sizeof(g_Unknownbf5d20));
    memset(g_HitSides, 0, sizeof(g_HitSides));
    for (i = 0; i < 23; i++)
        g_HudItemOn[i] = (g_HudItemMask[i] & (1 << g_Unknown9f2124)) != 0;
    g_Unknownbf6eec = 0;
    g_Unknownbf6ef0 = 0;
    g_AmmoFadeStart = 0;
    g_Unknownbf6e90 = 0;
    g_Unknownbf6eb0 = 0;
    g_HudOn = 1;
}

GImage *g_HudImage1;                                         // 0xbeb050
GImage *g_HudImage2;                                         // 0xbf5d10
GAMEFONT g_HudFont;                                          // 0xbf6dd0
GMaterial *g_MfdMat;                                         // 0xbf57bc

HUDTEX g_Unknownbf6b54;                                      // 0xbf6b54, comacent.tga
HUDTEX g_TargetTex;                                          // 0xbf6b60, the mark of the target (comalck2.tga)
HUDTEX g_TargetTex2;                                         // 0xbf6b6c, of a target of the side of the player (comlck2x.tga)
HUDTEX g_CompassTex;                                         // 0xbf6b78, compring.tga
HUDTEX g_DamageTex;                                          // 0xbf6b84, dmgslice.tga
extern HUDTEX g_CarryTex;                                    // 0xbf6b90, H_docmnt.tga
extern HUDTEX g_CarryFlagTex;                                // 0xbf6b9c, H_flag.tga
extern HUDTEX g_HelpKeyTex;                                  // 0xbf6ba8 (hudmisc.cpp), H_roomtd.tga
extern HUDTEX g_StanceTex[5];                                // 0xbf6bb4 (hudmisc.cpp)
HUDTEX g_HudTexs[8];                                         // 0xbf6bf0
HUDTEX g_HudTex9;                                            // 0xbf6c50
HUDTEX g_HudTex10;                                           // 0xbf6c5c, 128 x 128
char g_HudTexName9[12];                                      // 0xbf6d0c
char g_HudTexName10[12];                                     // 0xbf6d18
char g_StanceNames[5][13];                                   // 0xbf6d24
char g_HudTexNames[8][13];                                   // 0xbf6d65
GTexture *g_HudNoise;                                        // 0xbf6cfc
GTexture *g_HudScan;                                         // 0xbf6d00
GMaterial *g_HudNoiseMat;                                    // 0xbf6d04
GMaterial *g_HudScanMat;                                     // 0xbf6d08
GMaterial *g_Unknownbea820;                                  // 0xbea820
GMaterial *g_Unknownbf5d14;                                  // 0xbf5d14

// 0x501020: the textures, the pictures and the font of the HUD; the
// noise (HudNz) and the scan lines (HudScn) are made here. The scan lines
// are written with the index (pixels[y * 0x20 + x]): this gives retail's
// registers (x in ebx, y & 1 in edi). The ternary for the pixel gives
// retail's single store.
void LoadHudTextures(void)
{
    DWORD pixels[0x400];
    GTexture *t;
    int i, x, y, c;
    DWORD *p;

    LoadHudTex("comacent.tga", &g_Unknownbf6b54);
    LoadHudTex("comlck2x.tga", &g_TargetTex2);
    LoadHudTex("comalck2.tga", &g_TargetTex);
    LoadHudTex("compring.tga", &g_CompassTex);
    LoadHudTex("dmgslice.tga", &g_DamageTex);
    LoadHudTex("H_flag.tga", &g_CarryFlagTex);
    LoadHudTex("H_docmnt.tga", &g_CarryTex);
    LoadHudTex("H_roomtd.tga", &g_HelpKeyTex);
    LoadMfdTexture();
    for (i = 0; i < 5; i++) {
        if (strlen(g_StanceNames[i]))
            LoadHudTex(g_StanceNames[i], &g_StanceTex[i]);
    }
    for (i = 0; i < 8; i++) {
        if (strlen(g_HudTexNames[i]))
            LoadHudTex(g_HudTexNames[i], &g_HudTexs[i]);
    }
    if (strlen(g_HudTexName9))
        LoadHudTex(g_HudTexName9, &g_HudTex9);
    t = LoadTexture(g_HudTexName10, 0, 0x40001);
    if (t) {
        g_HudTex10.mat = Ghw_CreateMaterial(t, 0x400400);
        g_HudTex10.width = 0x80;
        g_HudTex10.height = 0x80;
    }
    g_HudImage1 = LoadHudImage("TSDicon.tga", 0x631, 0x100000);
    g_HudImage2 = LoadHudImage("WPIndctr.tga", 0x300631, 0x140000);
    g_Unknownbea820 = Ghw_CreateMaterial(0, 0x600);
    g_Unknownbf5d14 = Ghw_CreateMaterial(0, 0x621);
    p = pixels;
    for (i = 0x400; i; i--) {
        c = rand() & 0xff;
        c = (c * c * c) >> 16;
        *p++ = c * 0x1010101;
    }
    g_HudNoise = Ghw_CreateTexture("HudNz", pixels, 0x20, 0x20, 0, 0x40000);
    g_HudNoiseMat = Ghw_CreateMaterial(g_HudNoise, 0x602);
    for (y = 0; y < 0x20; y++) {
        for (x = 0; x < 0x20; x++) {
            pixels[y * 0x20 + x] = (y & 1) ? (rand() & 0x3f) * 0x10101 - 0x3f3f40 : 0xff000000;
        }
    }
    g_HudScan = Ghw_CreateTexture("HudScn", pixels, 0x20, 0x20, 0, 0x40000);
    g_HudScanMat = Ghw_CreateMaterial(g_HudScan, 0x608);
    LoadFont("arial12.fnt", &g_HudFont, 0x10000);
}

// 0x501550
void FreeHudImages(void)
{
    if (g_HudImage1) {
        GImage_Delete(g_HudImage1);
        g_HudImage1 = 0;
    }
    if (g_HudImage2) {
        GImage_Delete(g_HudImage2);
        g_HudImage2 = 0;
    }
    if (g_HudFont.font)
        FreeFont(&g_HudFont);
}

int g_Unknownbf6b28[8];                                      // 0xbf6b28
int g_Unknownbf6b24;                                         // 0xbf6b24
int g_Unknownbf6b48;                                         // 0xbf6b48
int g_Unknownbf6b4c;                                         // 0xbf6b4c

// A corner of an MFD screen of the cockpit (0x24 bytes).
struct MFDVERTEX {
    D3DVECTOR pos;                              // +0x00
    DWORD color;                                // +0x0c
    DWORD specular;                             // +0x10
    float u;                                    // +0x14
    float v;                                    // +0x18
    char unknown1c[0x24 - 0x1c];
};
MFDVERTEX g_MfdVerts[4][4];                                  // 0xbea828

// The colours of the marks of the map (ocean.cpp; the .data before
// g_MfdColors: its place is that of this file's .data, not proven).
DWORD g_MarkColors[14] = {                                   // 0x64b588
    0xff707070, 0xff204080, 0xff204080, 0xff204080,
    0xff802020, 0xff802020, 0xff808000, 0xff008000,
    0xff907000, 0xff802020, 0xff304080, 0xff208020,
    0xff208020, 0x7fffffff
};
DWORD g_MarkColors2[10] = {                                  // 0x64b5c0 (the last one is 0; the size: the next global)
    0xffffffff, 0xff000000, 0xff208020, 0xff304080,
    0xffffff00, 0xff802020, 0xffff027f, 0xff7f4000,
    0xff3f3f3f, 0
};
DWORD g_MfdColors[4] = {                                     // 0x64b5e8
    0xff0f7f1f, 0xff7f7f7f, 0xff7f7f7f, 0xff7f7f7f
};

// 0x5015a0: the corners of the four MFD screens, from the user points
// MFD_<screen>_<corner> of the model of the player. The v of the screens
// 2 and 3 keeps the values of screen 1.
// The locals are members of two local structures: this is the form that
// gives retail's code. VC6 keeps the members in memory (it reads them
// into a register for one block only), does not make the screen index
// into a stepped pointer, and puts the structures in the frame in the
// sequence of their sizes. The original names of the structures are not
// known. The address of t.p goes to VecToD3D, thus VC6 reads t.model and
// t.n again after each call.
void InitMfdVerts(void)
{
    VECTOR *pt;
    struct { float v1, v0; int i; } s;
    struct { D3DVECTOR p; MODEL *model; int n; } t;
    int j;
    char name[32];

    if (!g_PlayerState.player || !g_PlayerState.player->def)
        return;
    t.model = *(MODEL **)((char *)g_PlayerState.player->def + 0x100);
    if (!t.model)
        return;
    for (s.i = 0; s.i < 4; s.i = t.n) {
        if (s.i == 0 || s.i == 1) {
            s.v0 = 0.09375f;
            s.v1 = 0.90625f;
        }
        t.n = s.i + 1;
        for (j = 0; j < 4; j++) {
            t.p.x = 0;
            t.p.y = 0;
            t.p.z = 0;
            sprintf(name, "MFD_%1ld_%1ld", t.n, j + 1);
            pt = (VECTOR *)FindUserPoint(t.model, name);
            if (pt)
                VecToD3D(&t.p, pt);
            g_MfdVerts[s.i][j].pos.x = t.p.x;
            g_MfdVerts[s.i][j].pos.y = t.p.y;
            g_MfdVerts[s.i][j].pos.z = t.p.z;
            g_MfdVerts[s.i][j].color = g_MfdColors[s.i];
            g_MfdVerts[s.i][j].specular = 0xff000000;
            g_MfdVerts[s.i][j].u = (j == 1 || j == 2) ? 1.0f : 0.0f;
            g_MfdVerts[s.i][j].v = (j == 2 || j == 3) ? s.v1 : s.v0;
        }
    }
}

// 0x5016d0
void ResetHudState(void)
{
    memset(g_Unknownbf6b28, 0, sizeof(g_Unknownbf6b28));
    g_Unknownbf6b24 = 0;
    g_Unknownbf6b48 = 0;
    g_Unknownbf6b4c = 0;
    g_Unknownbf6b54.mat = 0;
    g_TargetTex.mat = 0;
    g_TargetTex2.mat = 0;
}

int g_HudMode = 3;                                           // 0x64b5f8
DWORD g_HudColor = 0xff800f00;                               // 0x64b5fc

// 0x501700: a picture of the HUD (.TGA, else .PCX; with the flag
// 0x200000 the PCX pixels become an alpha mask).
GImage *LoadHudImage(char *name, int format, unsigned long flags)
{
    GImage *img = 0;
    IMAGEFILE pic;
    char path[32];
    int err, i;

    InitImage(&pic);
    strcpy(path, name);
    _strupr(path);
    if (strstr(path, ".TGA")) {
        err = LoadTGA(&pic, name);
    } else {
        err = LoadPicture(&pic, name);
        if (!err && (flags & 0x200000)) {
            for (i = 0; i < pic.width * pic.height; i++)
                ((DWORD *)pic.data)[i] = (((DWORD *)pic.data)[i] << 24) | 0xffffff;
        }
    }
    if (!err) {
        img = GImage_New();
        GImage_CreateFrames(img, pic.data, pic.width, pic.height, pic.width, format, flags);
        GImage_SetName(img, name);
    }
    FreeImage(&pic);
    return img;
}

extern "C" char g_Camera[];                                  // 0x715930 (render.cpp)
#define g_ViewMatrix (*(MATRIX *)(g_Camera + 0xbc))          // 0x7159ec
extern "C" {
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160 (fixmath.cpp)
void DrawViewLineD(struct VIEWPORT *view, int x1, int y1, int x2, int y2, int color, int a); // 0x52daa0
}
int g_HudCenterX;                                            // 0xbf6ee0
int g_HudCenterY;                                            // 0xbf6ee4
int g_HudFocal;                                              // 0xbf6ee8

// 0x501840: a line of the world (a to b) on the HUD, clipped at the near
// plane (x is the depth); n > 0 gives its alpha (n * 255). 1 when it is
// drawn. near: retail keeps az in the home slot of a and bz in a slot of
// its own; ours the reverse (also x1). Tried: the swaps in the order x,
// y, z (6 bytes more) and z, y, x (no better); in wave 2: four orders of
// the declarations, an other temporary for the swap of z, the operands of
// the sum of bz swapped.
int DrawHudLine(VECTOR *a, VECTOR *b, int color, int n)
{
    VECTOR pa, pb;
    float ax, ay, az, bx, by, bz;
    float t, u, d, sa, sb;
    float x1, y1, x2, y2;

    if (n >= 256)
        return 0;
    TransformPoint(&g_ViewMatrix, a, &pa);
    TransformPoint(&g_ViewMatrix, b, &pb);
    if (pa.x <= 0x8000 && pb.x <= 0x8000)
        return 0;
    ay = pa.y * (1.0f / 65536);
    az = pa.z * (1.0f / 65536);
    ax = pa.x * (1.0f / 65536);
    by = pb.y * (1.0f / 65536);
    bz = pb.z * (1.0f / 65536);
    bx = pb.x * (1.0f / 65536);
    if (ax >= 0.5f) {
        if (bx >= 0.5f)
            goto project;
    } else {
        t = ay;
        ay = by;
        by = t;
        t = az;
        az = bz;
        bz = t;
        t = ax;
        ax = bx;
        bx = t;
    }
    t = (ax - 0.5f) / (ax - bx);
    u = 1.0f - t;
    by = by * t + u * ay;
    bz = bz * t + u * az;
    bx = bx * t + u * ax;
project:
    d = (float)-g_HudFocal;
    sa = d / ax;
    x1 = (ay * sa + g_HudCenterX) * (1.0f / 65536);
    y1 = (az * sa + g_HudCenterY) * (1.0f / 65536);
    sb = d / bx;
    x2 = (by * sb + g_HudCenterX) * (1.0f / 65536);
    y2 = (bz * sb + g_HudCenterY) * (1.0f / 65536);
    if (n <= 0)
        DrawViewLine(&g_Viewport, (int)x1, (int)y1, (int)ax, (int)x2, (int)y2, (int)bx, color);
    else
        DrawViewLineD(&g_Viewport, (int)x1, (int)y1, (int)x2, (int)y2, color, n * 255);
    return 1;
}

extern "C" {
void Cross(VECTOR *out, VECTOR *a, VECTOR *b);               // 0x55e8b0 (fixmath.cpp)
int Distance(int adx, int ady, int adz);                     // 0x55e6a0 (fixmath.cpp)
}

// 0x501a60: an arrow of the world from a to b on the HUD (aitask.cpp
// calls it DrawHudArrow): the line and a head of three lines.
int DrawHudArrow(VECTOR *a, VECTOR *b, int color, int n)
{
    VECTOR d, up, r1, r2, q, p;
    float f;
    int x, y, z;

    up.x = 0;
    up.y = 0;
    up.z = 0x10000;
    if (!DrawHudLine(a, b, color, n))
        return 0;
    d.x = b->x - a->x;
    d.y = b->y - a->y;
    d.z = b->z - a->z;
    Cross(&p, &d, &up);
    p.z = 0;
    f = Distance(abs(p.x), abs(p.y), abs(p.z)) * (1.0f / 16384);
    if (f == 0.0f) {
        p.x = 0x10000;
        p.y = 0x10000;
        f = Distance(abs(p.x), abs(p.y), abs(p.z)) * (1.0f / 16384);
    }
    p.x = (int)(p.x / f);
    p.y = (int)(p.y / f);
    x = (int)((b->x * 5.0f + a->x) * (1.0f / 6));
    y = (int)((b->y * 5.0f + a->y) * (1.0f / 6));
    z = (int)((b->z * 5.0f + a->z) * (1.0f / 6));
    q.x = (int)((b->x * 12.0f + a->x) * (1.0f / 13));
    q.y = (int)((b->y * 12.0f + a->y) * (1.0f / 13));
    q.z = (int)((b->z * 12.0f + a->z) * (1.0f / 13));
    r1.x = x + p.x;
    r1.y = y + p.y;
    r1.z = z;
    DrawHudLine(&q, &r1, color, n);
    r2.x = x - p.x;
    r2.y = y - p.y;
    r2.z = z;
    DrawHudLine(&q, &r2, color, n);
    DrawHudLine(&r1, &r2, color, n);
    return 1;
}

// 0x501c80: a circle of eight lines around c (in the plane x, y).
int DrawHudCircle(VECTOR *c, int r, int color, int n)
{
    int co, si;
    int total = 0;
    int angle = 0;
    VECTOR b, a;
    int i;

    if (n >= 256)
        return 0;
    SinCos(angle, &si, &co);
    b.x = c->x + FixedMul22(r, co);
    b.y = c->y - FixedMul22(r, si);
    b.z = c->z;
    for (i = 0; i < 8; i++) {
        a = b;
        angle += 0x20000000;
        SinCos(angle, &si, &co);
        b.x = c->x + FixedMul22(r, co);
        b.y = c->y - FixedMul22(r, si);
        b.z = c->z;
        total += DrawHudLine(&a, &b, color, n);
    }
    return total;
}

// 0x501810
void ToggleHudMode(void)
{
    g_HudMode = g_HudMode ? 0 : 3;
}

// 0x501830
void SetHudMode(int mode)
{
    g_HudMode = mode;
}

extern "C" {
char *GameText(char *section, char *key);                    // 0x4b4dc0 (gameloop.cpp)
char *MenuText(char *section, char *key);                    // 0x4b4e50 (gameloop.cpp)
}
extern int g_Multiplayer;                                    // 0x9f2188

extern DWORD g_HudColor;                                     // 0x64b5fc
extern GAMEFONT g_GameFonts[4];                              // 0x95b9b0 (main.cpp)
#define g_SmallFont (g_GameFonts[1])                         // 0x95b9bc
int g_AmmoTextX;                                             // 0xbf69a4
int g_AmmoTextY;                                             // 0xbf69a8
int g_WeaponNameX;                                           // 0xbf699c
int g_WeaponNameY;                                           // 0xbf69a0

#ifndef OBJ_FIELD
#define OBJ_FIELD(o, type, off) (*(type *)((char *)(o) + (off)))
#endif

// A place of a text of the HUD.
struct HUDPOINT {
    int x, y;
};
extern "C" int WeaponMode1(void);                            // 0x488d90 (player.cpp)
extern GAMEFONT g_GameFonts[4];                              // 0x95b9b0 (main.cpp)
#define g_SmallFont (g_GameFonts[1])                         // 0x95b9bc
#ifdef DFSRC_MODERN
char g_bf0058[HUDBLOCK_SIZE];                                // 0xbf0058, the HUD block (hudblock.h)
#else
char g_bf0058[0x14];                                         // 0xbf0058 (waypoint.cpp), the size is not known (the space to 0xbf006c)
#endif
#ifndef DFSRC_MODERN  /* hudblock.h */
OBJECT *g_MapObj;                                            // 0xbf01b0 (hudmisc.cpp)
#endif
#ifndef DFSRC_MODERN  /* hudblock.h */
OBJECT *g_bf01bc;                                            // 0xbf01bc (dlgitems.cpp)
#endif
#ifndef DFSRC_MODERN  /* hudblock.h */
int g_ScopeDist;                                             // 0xbf01c0, 16.16
#endif
#ifndef DFSRC_MODERN  /* hudblock.h */
char g_HudTeam;                                              // 0xbf01ca (hudmisc.cpp)
#endif
#ifndef DFSRC_MODERN  /* hudblock.h */
unsigned char g_HudRoundsPer;                                // 0xbf01cb (hudmisc.cpp), rounds to one picture
#endif
HUDPOINT g_ScopeDistPos;                                     // 0xbf6eb8
HUDPOINT g_ScopeZeroPos;                                     // 0xbf6ec0
HUDPOINT g_ScopeMagPos;                                      // 0xbf6ec8

// 0x501d60: the texts of the scope: the distance to the target, the zero
// of the sight and the magnification.
void DrawScopeText(void)
{
    HUDPOINT p = g_ScopeDistPos;
    char text[0x20];
    WEAPON *wpn;

    if (!g_PlayerState.player || !OBJ_FIELD(g_PlayerState.player, WEAPON *, 0xdc) || !IsThirdPerson())
        return;
    if (!WeaponMode1() && !(OBJ_FIELD(g_PlayerState.player, WEAPON *, 0xdc)->def->flags & 8))
        return;
    if (g_ScopeDist > 0x3e80000)
        sprintf(text, MenuText("Overlays", "STROVER_DIST1KM"));
    else if (g_ScopeDist < 0x10000)
        sprintf(text, MenuText("Overlays", "STROVER_DIST"), 1);
    else
        sprintf(text, MenuText("Overlays", "STROVER_DIST"), g_ScopeDist / 0x10000);
    ViewPoint(&g_Viewport, &p.x, &p.y);
    DrawFontText(&g_SmallFont, p.x, p.y, text, g_HudColor, 1);
    if (!OBJ_FIELD(g_PlayerState.player, WEAPON *, 0xdc))
        return;
    p = g_ScopeZeroPos;
    wpn = OBJ_FIELD(g_PlayerState.player, WEAPON *, 0xdc);
    if (wpn->clips >= 0)
        sprintf(text, MenuText("hud", "hud_scope_zero"), wpn->def->clipsize * wpn->clips);
    else if (wpn->clips == -1)
        sprintf(text, MenuText("hud", "hud_scope_zero_auto"));
    else
        sprintf(text, MenuText("hud", "hud_scope_zero_none"));
    ViewPoint(&g_Viewport, &p.x, &p.y);
    DrawFontText(&g_SmallFont, p.x, p.y, text, g_HudColor, 1);
    if (WeaponMode1()) {
        p = g_ScopeMagPos;
        sprintf(text, MenuText("hud", "hud_scope_mag"), OBJ_FIELD(g_PlayerState.player, WEAPON *, 0xdc)->unknown10);
        ViewPoint(&g_Viewport, &p.x, &p.y);
        DrawFontText(&g_SmallFont, p.x, p.y, text, g_HudColor, 1);
    }
}

#include "game.h"
#include "session.h"

extern OBJECT *g_Objects;                                    // 0x715900, 256
extern int g_GameType;                                       // 0x9f21a4
extern int g_9f2194;                                         // 0x9f2194
extern int g_ReportColor;                                    // 0x9f3660
extern int g_ReportColor2;                                   // 0x9f3674 (clientmsg.cpp)
extern int g_Unknown9f3680;                                  // 0x9f3680
#include "camera.h"                                     // g_CamMode .. g_CamHeight
extern "C" {
int GetPlace(VECTOR *out, OBJECT *obj);                      // 0x441500 (dlgitems.cpp)
VECTOR *Hook467950(OBJECT *obj, int a, int b);               // 0x467950 (main.cpp)
}
int g_HudTargetSize;                                            // 0xbf6998
#define g_bf0058_on (*(int *)(g_bf0058 + 0))                 // 0xbf0058
#define g_bf0060 (*(int *)(g_bf0058 + 8))                    // 0xbf0060
#define g_bf0064 (*(int *)(g_bf0058 + 0xc))                  // 0xbf0064

// 0x503880: the marks of the
// target (g_bf01bc) and of the aim of the player in the HUD: the target
// in the colour of its side, a square around a target of kind 3.
void DrawTargetMarks(OBJECT *player)
{
    int friendly, show, color, c;
    unsigned int flags;
    int sx, sy, x, y;
    int x1, y1, x2, y2, x3, y3;
    HUDTEX *icon, *tex;
    int side;
    PLACE pl;
    VECTOR v;

    flags = g_GameFlags;
    friendly = 0;
    show = 0;
    if (g_bf01bc && (unsigned)((char *)g_bf01bc - (char *)g_Objects) / sizeof(OBJECT) < 256) {
        side = g_bf01bc->side;
        if (side == player->side || (side != 1 && side != 2))
            friendly = 1;
        else
            friendly = 0;
        if (g_Multiplayer && (g_GameType == 0 || g_GameType == 4 || g_GameType == 9))
            friendly = 0;
        if (g_9f2194)
            show = (~flags >> 3) & 1;
        else
            show = (~flags >> 8) & 1;
    }
    sx = g_HudTargetSize;
    y = g_HudTargetSize;
    ViewPointInv(&g_Viewport, &sx, &y);
    tex = &g_TargetTex;
    icon = (HUDTEX *)((char *)g_HudIcon + 0xd4);
    if (!g_HudIcon || !g_HudItemOn[14] || g_PlayerState.unknown220)
        return;
    if (g_TargetTex.mat && g_bf01bc && g_bf0060) {
        if (g_bf0058_on)
            c = g_HudColor;
        else
            c = g_Unknown9f3680;
        if (g_bf01bc->side == player->side) {
            c = g_ReportColor2;
            if (g_TargetTex2.mat)
                tex = &g_TargetTex2;
        }
        pl = g_bf01bc->place;
        GetPlace(&pl.pos, g_bf01bc);
        TransformPoint(&g_ViewMatrix, &pl.pos, &v);
        color = HudProject(&v) ? g_ReportColor2 : c;
        x = v.x;
        y = v.y;
        ViewPointInv(&g_Viewport, &x, &y);
        DrawHudQuadAt(x, y, tex->width, tex->height, tex->mat, color);
    }
    tex = icon;
    if (g_MapObj == g_PlayerState.player && !g_CamMode) {
        v.x = g_Viewport.width / 2;
        v.y = g_Viewport.height / 2;
        color = g_ReportColor;
    } else {
        VECTOR *aim = Hook467950(g_PlayerState.player, 1, 1);

        TransformPoint(&g_ViewMatrix, aim, &v);
        color = g_ReportColor;
        if (HudProject(&v))
            color = g_ReportColor2;
        if (g_bf0064)
            color = g_Unknown9f3680;
    }
    x = v.x;
    y = v.y;
    if (g_bf01bc && !g_bf0060 && g_bf01bc->side == player->side && friendly && show)
        color = g_ReportColor2;
    ViewPointInv(&g_Viewport, &x, &y);
    if (!IsThirdPerson() && (!g_MapObj || !(g_MapObj->flags & 0x2000) || OBJ_FIELD(g_MapObj, int, 0x74) <= 0))
        DrawHudQuadAt(x, y, tex->width, tex->height, tex->mat, color);
    if (g_bf01bc && g_bf01bc->def && g_bf01bc->def->category == 3 && show && friendly) {
        x = v.x;
        y = v.y;
        ViewPointInv(&g_Viewport, &x, &y);
        color = g_ReportColor2;
        x3 = x + 13;
        y3 = y + 13;
        x1 = x + 3;
        y1 = y + 3;
        x2 = x - 3;
        y2 = y - 3;
        x = x - 13;
        y = y - 13;
        DrawViewLineB(&g_Viewport, x, y, 0, x2, y2, 0, color);
        DrawViewLineB(&g_Viewport, x, y3, 0, x2, y1, 0, color);
        DrawViewLineB(&g_Viewport, x3, y3, 0, x1, y1, 0, color);
        DrawViewLineB(&g_Viewport, x3, y, 0, x1, y2, 0, color);
    }
}

// 0x503c80: the rounds (and the clips) of the weapon as text, and the
// name of the weapon. The name in a local gives retail's call before the
// pushes. `none` gets its zero in an else branch: this gives the zero
// register for the whole function.
void DrawAmmoText(void)
{
    int y, x, w, h;
    char text[0x10];
    int rounds = g_HudRounds;
    int none;
    int clips = g_HudClips;
    int single, mode;
    char *name;

    if (!g_HudIcon)
        return;
    x = g_AmmoTextX;
    y = g_AmmoTextY;
    h = 0;
    w = 0;
    ViewPoint(&g_Viewport, &x, &y);
    mode = g_HudIcon->mode;
    single = mode == 0 || mode == 1;
    if (rounds == -1 || mode == -1)
        none = 1;
    else
        none = 0;
    if (clips != -1 && !single)
        sprintf(text, "%d/%d", clips, rounds);
    else if (!none)
        sprintf(text, "%d", rounds);
    if (!none) {
        TextSize(text, &g_SmallFont, &w, &h);
        DrawFontText3(&g_SmallFont, w + x - 3, y + 2, text, g_HudColor, 1);
    }
    x = g_WeaponNameX;
    y = g_WeaponNameY;
    ViewPoint(&g_Viewport, &x, &y);
    name = MenuText("WepDes", g_HudIcon->name);
    DrawFontText(&g_SmallFont, x, y, name, g_HudColor, 1);
}

extern "C" char *MenuTextDefault(char *section, char *key, char *def); // 0x4b4e10 (gameloop.cpp)
extern int g_MsCount;                                        // 0x7c723c
int g_MsTextX;                                               // 0xbf6a3c
int g_MsTextY;                                               // 0xbf6a40
int g_MsTextCentred;                                         // 0xbf6a44

extern PLAYERSTATE g_PlayerState;                            // 0x96c290 (player.cpp)
extern "C" int Distance(int adx, int ady, int adz);          // 0x55e6a0 (fixmath.cpp)
int g_WaypointTextX;                                         // 0xbf6a2c
int g_WaypointTextY;                                         // 0xbf6a30

// 0x503f10: the name of the waypoint of the player and its distance in a
// frame, when it is one of the objects of the map. near: the registers of
// y + h - 1 (lea) are swapped: retail lea -1(ecx=y,edx=h), ours
// lea -1(edx,ecx). Tried (no change): h + y - 1, y + (h - 1), y - 1 + h,
// h - 1 + y, y - 2 + h + 1, y + h + -1, h + (y - 1), y - (1 - h),
// y + h + ~0, (h + y) - 1, y - -h - 1.
void DrawWaypointDist(void)
{
    int x, y, w;
    char *name;
    int h;
    char num[0x10];
    char text[0x80];
    OBJECT *wp;
    int d, i;

    x = g_WaypointTextX;
    y = g_WaypointTextY;
    if (!g_PlayerState.unknown23c)
        return;
    wp = (OBJECT *)g_PlayerState.unknown240;
    if (!wp)
        return;
    d = Distance(abs(wp->pos.x - g_MapObj->pos.x), abs(wp->pos.y - g_MapObj->pos.y), 0) / 65536;
    for (i = 0; i < g_PlayerState.unknown23c; i++) {
        if (wp == g_PlayerState.objects[i])
            goto found;
    }
    return;
found:
    name = 0;
    WaypointName(wp, &name);
    ViewPoint(&g_Viewport, &x, &y);
    if (name) {
        sprintf(text, "%s %s", MenuText("hud", "mto"), name);
        DrawFontText3(&g_SmallFont, x, y, text, g_HudColor, 1);
        TextSize(text, &g_SmallFont, &w, &h);
        x += -2 - w;
    }
    sprintf(num, "%5d", d);
    TextSize(num, &g_SmallFont, &w, &h);
    DrawFrame(&g_Viewport, x - w, y - 2, x, y + h - 1, 0, g_HudColor);
    DrawFontText3(&g_SmallFont, x - 4, y, num, g_HudColor, 1);
}

// 0x5040d0: the count of "MS" (with a second text that is always empty).
void DrawMsText(void)
{
    int y, x;
    char text[0x200];
    char a[0x200];
    char b[0x200];

    x = g_MsTextX;
    text[0] = 0;
    a[0] = 0;
    b[0] = 0;
    y = g_MsTextY;
    if (!g_MsCount)
        return;
    sprintf(a, "%ld %s", g_MsCount, MenuTextDefault("Overlays", "MS", "!MS"));
    if (a[0]) {
        if (b[0])
            sprintf(text, "%s, %s", a, b);
        else
            strcpy(text, a);
    } else if (b[0])
        strcpy(text, b);
    if (!text[0])
        return;
    ViewPoint(&g_Viewport, &x, &y);
    if (g_MsTextCentred)
        DrawFontText3(&g_SmallFont, x, y, text, g_HudColor, 1);
    else
        DrawFontText(&g_SmallFont, x, y, text, g_HudColor, 1);
}

extern "C" {
extern "C++" void DrawTargetMarks(OBJECT *player);                                   // 0x503880
}
extern int g_ReplayTime;                                     // 0x9f3740 (clientmsg.cpp), frames
extern int g_FlagColor;                                      // 0x9f368c
HUDTEX g_CarryTex;                                           // 0xbf6b90, what the player carries
HUDTEX g_CarryFlagTex;                                       // 0xbf6b9c, a flag
int g_CarryX;                                                // 0xbf6cbc
int g_CarryY;                                                // 0xbf6cc0
int g_ReplayTextX;                                           // 0xbf69d0
int g_ReplayTextY;                                           // 0xbf69d4

// 0x503230: the items of the HUD that are on.
void DrawHudItems(int a)
{
    int x;
    char text[0x40];
    HUDTEX *tex;
    OBJECT *held;
    int k, s, m;

    DrawTargetMarks((OBJECT *)a);
    if (g_HudItemOn[8]) {
        DrawAmmoText();
        DrawAmmoIcons();
        DrawStanceIcon();
        DrawWeaponIcon();
    }
    held = g_MapObj->holder;
    if (held && held->def) {
        k = held->def->kind;
        tex = (k == 0xffb || k == 0xffd || k == 0xfff) ? &g_CarryFlagTex : &g_CarryTex;
        if (tex)
            DrawHudQuad(g_CarryX, g_CarryY, tex->width, tex->height, tex->width, tex->height, tex->mat, g_FlagColor);
    }
    DrawHelpKey();
    if (g_HudItemOn[22] && g_Multiplayer && g_ReplayTime >= 0) {
        s = g_ReplayTime / 62;
        m = s / 60;
        sprintf(text, "%s %i:%02i:%02i", MenuText("Overlays", "STROVER50"), m / 60, m % 60, s % 60);
        x = g_ReplayTextX;
        a = g_ReplayTextY;
        ViewPoint(&g_Viewport, &x, &a);
        DrawFontText(&g_SmallFont, x, a, text, g_HudColor, 1);
    }
    if (!IsThirdPerson())
        DrawUserPointLabels();
    if (g_HudOn && g_HudItemOn[2])
        DrawWaypointDist();
    if (g_HudItemOn[7])
        DrawHealthBar();
    if (g_HudItemOn[21])
        DrawChargeBar();
    if (g_HudItemOn[20])
        DrawTeamText();
}

// 0x503de0: the name of a waypoint: of its kind in the multiplayer games
// (an armory, a target, a flag, a flag bay), else STRWPNAME and its number.
void WaypointName(OBJECT *obj, char **name)
{
    char key[0x20];
    int n;

    if (!obj)
        return;
    n = obj->unknown164;
    *name = 0;
    key[0] = 0;
    if (g_Multiplayer) {
        n++;
        if (obj->def) {
            if (obj->def->flags & 0x80000)
                sprintf(key, "STRWPNAMEARMORY");
            else if (obj->def->flags & 0x8000)
                sprintf(key, "STRWPNAMETARGET");
            else {
                int k = obj->def->kind;
                if (k == 0xffb || k == 0xffd || k == 0xfff || k == 0x1000 || k == 0x1001)
                    sprintf(key, "STRWPNAMEFLAG");
                else if (k == 0x1002 || k == 0x1004 || k == 0x1005 || k == 0x1006 || k == 0x1007)
                    sprintf(key, "STRWPNAMEFLAGBAY");
            }
            *name = MenuText("WPNames", key);
        }
    }
    if (*name && **name)
        return;
    sprintf(key, "STRWPNAME%03i", n);
    *name = GameText("WPNames", key);
    if (*name && **name)
        return;
    *name = MenuText("WPNames", key);
}

extern int g_Color9f367c;                                    // 0x9f367c (gameloop.cpp)

extern "C++" int g_9f3710;                                   // 0x9f3710 (gameloop.cpp)
extern int g_9f212c;                                         // 0x9f212c, 1: the camera of the player, 2: the HUD
extern "C++" int g_Unknown9f3730;                            // (its file)
#define g_9f3730 (*(int *)((char *)&g_Unknown9f3730))        // 0x9f3730
extern int g_Unknown9f36c0;                                  // 0x9f36c0
extern int g_Unknown9f36c8;                                  // 0x9f36c8: 1: names, 2: marks
extern int g_FlagColor;                                      // 0x9f368c
extern int g_Frame;                                          // 0x9f374c
#ifndef DFSRC_MODERN  /* hudblock.h */
extern int g_NumHudBlips;                                    // 0xbf00a0 (hudmisc.cpp)
#endif
extern int g_NumHudTargets;                                  // 0xbea81c (hudmisc.cpp)
extern int g_HudValue[23];                                   // 0xbf6e50 (hudmisc.cpp)
extern "C" char g_Score[];                                   // 0xa033c8 (score.cpp, CSCORE)
extern "C++" struct CLIENTCLOCK g_Clock;                       // 0x7c72b8
extern VECTOR g_HudEye;                                      // 0xbf57b0
extern int g_HitBox[4];                                      // 0xbf6978
int g_HudTitleX;                                             // 0xbf6a34
int g_HudTitleY;                                             // 0xbf6a38
int g_GridRefX;                                              // 0xbf6a80
int g_GridRefY;                                              // 0xbf6a84
int g_DistTextY;                                             // 0xbf6ed0
int g_DistTextX;                                             // 0xbf6ed4
DWORD g_HeightColor;                                         // 0xbf6ed8, the colour of the height of the target
int g_HeightState;                                           // 0xbf6edc: 0 above, 1 below, 2 level
extern "C" {
extern "C++" int FarpDrawMenu(void);                                     // 0x446fc0
void Hook467970(int a, int b);                               // 0x467970 (startup.h)
void UpdateHudHits(int frame);                               // 0x50a9d0 (hudmisc.cpp)
void PlayDialogSound(OBJECT *obj, int sound, VECTOR *pos, int a, int b, int c, int d, int *handle); // 0x4bd9b0
float SetFloat64b4f0(float v);                               // 0x4fbca0 (texcache.cpp)
void SetViewMatrix(D3DXMATRIX *m, float fov);                // 0x4fbcc0 (texcache.cpp)
void SetViewportNear(DWORD x, DWORD y, DWORD w, DWORD h);    // 0x4fb4b0 (texcache.cpp)
void SetViewport3D(DWORD x, DWORD y, DWORD w, DWORD h);      // 0x4fb450 (texcache.cpp)
float *FMatrixInvert(float *m);                              // 0x55d920 (fixmath.cpp)
void MatrixRow2(MATRIX *m, VECTOR *v);                       // 0x55e2d0 (fixmath.cpp)
void UpdateHealthBars(void);                                 // 0x467780
void ObjectLight(OBJECT *obj);                               // 0x4679b0
void SetObjectLights(OBJECT *obj);                           // 0x523b50
void DrawModels(int a, int b);                               // 0x4ffb20 (mdtcache.cpp)
void FlushObjects(void);                                     // 0x4f9e40 (gsys.cpp)
int GetAmmo(int cls, OBJECT *obj);                           // 0x4cd070 (weapon.cpp)
void DrawHudItems(int a);                                    // 0x503230
char *GameTypeName(int type);                                // 0x51b020
char *MenuTextDefault(char *section, char *key, char *def);  // 0x4b4e10 (gameloop.cpp)
void DrawMsText(void);                                       // 0x5040d0
void DrawFadeLines(void);                                    // 0x50ace0 (hudmisc.cpp)
void FMatrixFrom(float *m, MATRIX *from);                    // 0x55d400 (fixmath.cpp)
void SetWorldMatrix(D3DMATRIX *m);                           // 0x4fc0e0 (texcache.cpp)
void DrawSpinMap(int x1, int y1, int x2, int y2, int back);  // 0x5093e0 (hudmisc.cpp)
void DrawHitSectors(void);                                   // 0x5035f0
void DrawCompassRose(int x1, int y1, int x2, int y2);        // 0x503400
void DrawViewBox(int x1, int y1, int x2, int y2);            // 0x5091e0 (hudmisc.cpp)
void DrawGridRef(int x, int y, int color);                   // 0x5092d0 (hudmisc.cpp)
extern "C++" void DrawPlayerNames(void);                                  // 0x50b970 (logfile.cpp)
void DrawTakeOver(void);                                     // 0x50b5c0 (hudmisc.cpp)
}
#define HUDB(off, type) (*(type *)(g_bf0058 + (off)))        // the HUD block 0xbf0058..0xbf0284
#define HUD_CAM(off) (*(int *)(g_Camera + (off)))            // render.cpp's camera, 0x715930

// The title of the HUD: the game type (multiplayer), else the name of the
// mission.
static inline void DrawHudTitle(void)
{
    int x, y;
    char *name;

    if (g_Multiplayer) {
        char text[0x80];

        x = g_HudTitleX;
        y = g_HudTitleY;
        if (*(int *)g_Score) {
            sprintf(text, "%s%s", MenuTextDefault("Overlays", "STROVER_GAMETYPE", "!Gametype:"), GameTypeName(*(int *)(g_Score + 0x64)));
            ViewPoint(&g_Viewport, &x, &y);
            DrawFontText3(&g_SmallFont, x, y, text, g_HudColor, 1);
        }
        DrawMsText();
    } else {
        char text[0x80];

        x = g_HudTitleX;
        y = g_HudTitleY;
        name = GameText("info", "title");
        sprintf(text, "%s: %s", MenuText("hud", "hud_mission"), name);
        if (strlen(name)) {
            ViewPoint(&g_Viewport, &x, &y);
            DrawFontText3(&g_SmallFont, x, y, text, g_HudColor, 1);
        }
    }
}

// 0x501fc0: the HUD of a frame (0: none): the timers of the values, the
// centre of the view, the height of the target, the hits, the lock-on
// sound; with the HUD on (mode 2) the model of the HUD and the pictures
// of the weapons in their boxes, the items, the title, the lines, the
// distance or the scope, the hit box, the compass and the grid.
// near: the registers of the loop of the weapon pictures.
int Unknown501fc0(void)
{
    OBJECT *player = g_PlayerState.player;
    OBJECT *obj;
    int *p;
    int d, i, n, w, h, x, y, k;
    float v[3];
    float m[16];
    char text[0x80];
    float mats[22][16];

    memset(g_bf0058, 0, 0x22c);
    if (g_9f3710)
        return 0;
    if (FarpDrawMenu())
        return 0;
    if (FIELD(&g_PlayerState, 0x198, int))
        return 0;
    if (!player)
        return 0;
    if (g_Unknownbf6eec != g_Frame) {
        d = g_Frame - g_Unknownbf6eec;
        g_Unknownbf6eec = g_Frame;
        for (i = 0; i < 16; i++) {
            if (g_HudValue[i]) {
                if (g_HudValue[i] > d)
                    g_HudValue[i] -= d;
                else
                    g_HudValue[i] = 0;
            }
        }
    }
    g_HudColor = g_FlagColor;
    g_HudCenterX = HUD_CAM(0x44) << 16;
    g_HudCenterY = HUD_CAM(0x48) << 16;
    g_HudFocal = HUD_CAM(0x40) << 16;
    TransformPoint(&g_ViewMatrix, &player->place.pos, &g_HudEye);
    Hook467970((int)g_bf0058, (int)player);
    if (HUDB(0x171, char)) {
        d = HUDB(0x194, int) - g_PlayerState.player->place.pos.z;
        if (d < -0x20000) {
            g_HeightColor = 0xff20407f;
            g_HeightState = 1;
        } else if (d > 0x20000) {
            g_HeightColor = 0xff7f5000;
            g_HeightState = 0;
        } else {
            g_HeightColor = 0xff007000;
            g_HeightState = 2;
        }
    }
    UpdateHudHits(g_Frame);
    if (g_NumHudBlips && !FIELD(&g_Clock, 0x04, int) && !FIELD(&g_PlayerState, 0x1a0, int))
        PlayDialogSound(player, (int)g_LockOnSound, &player->place.pos, 0xff, 0x78, 0x10000, 0xffff, 0);
    if (!(g_HudMode & 2))
        return 0;
    obj = (OBJECT *)g_Unknownbf6b24;
    if (obj && (g_9f212c & 1) && HUDB(0x228, int)) {
        SetFloat64b4f0(0.05f);
        SetViewportNear(HUD_CAM(0x24), HUD_CAM(0x28), HUD_CAM(0x2c) - HUD_CAM(0x24) + 1, HUD_CAM(0x30) - HUD_CAM(0x28) + 1);
        SetViewMatrix((D3DXMATRIX *)(g_Camera + 0xfc), 45.0f);
        memcpy(m, FMatrixInvert((float *)(g_Camera + 0xfc)), sizeof(m));
        MatrixRow2((MATRIX *)m, (VECTOR *)v);
        m[12] += v[0] * 2.4142151f;
        m[13] += v[1] * 2.4142151f;
        m[14] += v[2] * 2.4142151f;
        m[0] = -m[0];
        m[1] = -m[1];
        m[2] = -m[2];
        m[8] = -m[8];
        m[9] = -m[9];
        m[10] = -m[10];
        for (i = 0; i < OBJ_FIELD(OBJ_FIELD(obj, int, 0x90), int, 0x10); i++)
            memcpy(mats[i], m, sizeof(m));
        UpdateHealthBars();
        ObjectLight(player);
        SetObjectLights(g_PlayerState.player);
        DrawModels(OBJ_FIELD(obj, int, 0x90), (int)mats);
        FlushObjects();
        w = (HUD_CAM(0x2c) - HUD_CAM(0x24) + 1) / 10;
        h = (HUD_CAM(0x30) - HUD_CAM(0x28) + 1) / 10;
        x = HUD_CAM(0x24);
        y = HUD_CAM(0x28) + h * 4;
        n = 0;
        for (i = 0, p = g_Unknownbf6b28; p < &g_Unknownbf6b28[8]; i++, p++) {
            k = GetAmmo(i + 0x16, player);
            if (k && (k >= 0x28 || (g_9f3730 & 0x18))) {
                SetViewportNear(x, y, w, h);
                DrawModels(OBJ_FIELD(*p, int, 0x90), (int)mats);
                FlushObjects();
                n++;
                y += h;
                if (!(n & 3)) {
                    y = HUD_CAM(0x28) + h * 4;
                    x += w;
                }
            }
        }
        SetViewport3D(HUD_CAM(0x24), HUD_CAM(0x28), HUD_CAM(0x2c) - HUD_CAM(0x24) + 1, HUD_CAM(0x30) - HUD_CAM(0x28) + 1);
    }
    DrawHudItems((int)player);
    if (g_HudItemOn[0])
        DrawHudTitle();
    DrawFadeLines();
    if (g_PlayerState.unknown220) {
        x = g_DistTextX;
        y = g_DistTextY;
        if (g_ScopeDist > 0x3e80000)
            sprintf(text, MenuText("Overlays", "STROVER_DIST1KM"));
        else if (g_ScopeDist < 0x10000)
            sprintf(text, MenuText("Overlays", "STROVER_DIST"), 1);
        else
            sprintf(text, MenuText("Overlays", "STROVER_DIST"), g_ScopeDist / 0x10000);
        ViewPoint(&g_Viewport, &x, &y);
        DrawFontText(&g_SmallFont, x, y, text, g_HudColor, 1);
    } else
        DrawScopeText();
    if (g_9f212c & 2) {
        if ((g_9f212c & 1) && g_CamMode != 1) {
            FMatrixFrom(m, (MATRIX *)((char *)g_PlayerState.player + 0x88));
            SetWorldMatrix((D3DMATRIX *)m);
        }
        if ((!g_HudValue[7] || (g_HudValue[7] & 0x10)) && g_HudItemOn[18] && !g_Unknown9f36c0) {
            DrawSpinMap(g_HitBox[0], g_HitBox[1], g_HitBox[2], g_HitBox[3], 1);
            DrawHitSectors();
            DrawCompassRose(g_HitBox[0], g_HitBox[1], g_HitBox[2], g_HitBox[3]);
            DrawViewBox(g_HitBox[0], g_HitBox[1], g_HitBox[2], g_HitBox[3]);
            DrawGridRef(g_GridRefX, g_GridRefY, g_HudColor);
        }
        DrawHudItems((int)player);
    }
    if (g_Unknown9f36c8)
        DrawPlayerNames();
    if (g_HudItemOn[0])
        DrawHudTitle();
    DrawFadeLines();
    DrawTakeOver();
    g_NumHudTargets = 0;
    return 1;
}

// 0x502840: a picture of the HUD as a quad of w x h centred on x, y
// (screen units of the HUD view), kept on the screen; a quad that is
// moved gets the colour g_Color9f367c.
void DrawHudQuadAt(int x, int y, int w, int h, GMaterial *mat, DWORD color)
{
    int x0, y0, x1, y1;
    float fy0, fy1, fu, fv;
    HUDVERT v[4];

    x0 = x - w / 2;
    y0 = y - h / 2;
    x1 = x + w / 2;
    y1 = y + h / 2;
    if (x0 < 0) {
        color = g_Color9f367c;
        x1 += abs(x0) + 1;
        x0 = 1;
    }
    if (x1 > 0x400) {
        color = g_Color9f367c;
        x0 += 0x3ff - x1;
        x1 = 0x3ff;
    }
    if (y0 < 0) {
        color = g_Color9f367c;
        y1 += abs(y0) + 1;
        y0 = 1;
    }
    if (y1 > 0x300) {
        color = g_Color9f367c;
        y0 += 0x2ff - y1;
        y1 = 0x2ff;
    }
    if (mat) {
        Ghw_SelectMaterial(mat, 0x300000);
        ViewPoint(&g_Viewport, &x0, &y0);
        ViewPoint(&g_Viewport, &x1, &y1);
        v[0].z = v[1].z = v[2].z = v[3].z = 0.9f;
        v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1.0f;
        v[0].specular = v[1].specular = v[2].specular = v[3].specular = 0;
        v[1].diffuse = v[2].diffuse = v[3].diffuse = color;
        v[0].x = v[2].x = (float)x0;
        v[1].x = v[3].x = (float)x1;
        v[0].y = v[1].y = fy0 = (float)y0;
        v[2].y = v[3].y = fy1 = (float)y1;
        fu = 0.05f / w;
        fv = 0.05f / h;
        v[0].u0 = v[2].u0 = fu;
        v[0].v0 = v[1].v0 = fv;
        v[1].u0 = v[3].u0 = 1.0f / ((float)x1 - (float)x0) + (1.0f - fu);
        v[2].v0 = v[3].v0 = 1.0f / (fy1 - fy0) + (1.0f - fv);
        v[0].diffuse = color;
        Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)v, 4);
    }
}

extern HUDTEX g_CompassTex;                                  // 0xbf6b78, compring.tga
#define g_CompassMat (g_CompassTex.mat)
int g_CompassNorth;                                          // 0xbf6ef4

// The scale of the texture coordinates of the compass and of the hit
// marks. Retail has the float 0x3ee66667 (one step above 0.45f): the
// expression of the source is not known.
#define ROSE_SCALE 0.45000002f

// 0x503400: the picture of the compass in the box x1, y1 .. x2, y2 (1.25
// times larger), turned by the heading of the map object.
// near: the instructions are retail's but for three stack slots and the
// order of some instructions at the end. Retail: cx -0x10, cy -0xc, t
// -0x14, the 64-bit temporary of the angle at -0xc (on cy and on the sine
// at -0x8). Ours: cx -0xc, cy -0x4 (with q.s), t -0x10, the temporary at
// -0x14. What gave retail's instructions (wave 6):
// - the box is a structure of four floats that goes to an inline function
//   through its address; the half size goes into f.y1 (retail's slot of
//   y1). This gives the four fildl, the store of y2 only and the
//   subtraction before the call of Ghw_SelectMaterial;
// - the sine and its product are the members of a structure of two
//   floats. This gives the sine first and in memory, and the cosine on
//   the x87 stack (two float locals give the opposite);
// - a dead use of the address of t gives retail's frame size (0xc4).
// Tried for the slots: the order of the declarations (no effect); a dead
// use of the address of q (cx -0x14, t with cy at -0xc), of cx and cy, of
// f; a structure for t, cx and cy (all slots change); a separate local
// for 0.5 - s; an array of two floats for q; `c + q.sn` for the last sum
// (retail loads the sine and adds the cosine from the stack; ours loads
// the cosine again and adds the sine from memory, in the two orders).
struct FBOX { float x1, y1, x2, y2; };
static inline void BoxCenter(FBOX *f, float *cx, float *cy)
{
    *cx = (f->x2 + f->x1) * 0.5f;
    *cy = (f->y2 + f->y1) * 0.5f;
    f->y1 = *cx - f->x1;
}

void RoseTrace(void *p);                  // not defined: no call is emitted
#define ROSETRACE(p) { int rosetrace = 0; if (rosetrace) RoseTrace(p); }

void DrawCompassRose(int x1, int y1, int x2, int y2)
{
    FBOX f;
    float cx, cy, r, a, c, t;
    struct { float sn, s; } q;
    HUDVERT v[4];

    if (!g_CompassMat)
        return;
    ViewPoint(&g_Viewport, &x1, &y1);
    ViewPoint(&g_Viewport, &x2, &y2);
    f.x1 = (float)x1;
    f.y1 = (float)y1;
    f.x2 = (float)x2;
    f.y2 = (float)y2;
    BoxCenter(&f, &cx, &cy);
    Ghw_SelectMaterial(g_CompassMat, 0x1300000);
    r = f.y1 * 1.25f;
    v[0].x = v[2].x = cx - r;
    v[1].x = v[3].x = r + cx;
    v[0].y = v[1].y = cy - r;
    v[2].y = v[3].y = r + cy;
    a = (float)((unsigned)(g_CompassNorth - g_MapObj->angle.x + 0x3fffffc0) >> 16) * 9.58738019107841e-05f;
    q.sn = (float)sin(a);
    c = (float)cos(a) * ROSE_SCALE;
    ROSETRACE(&t);
    t = 0.5f - c;
    q.s = q.sn * ROSE_SCALE;
    v[0].u0 = q.s + t;
    q.sn = 0.5f - q.s;
    v[0].v0 = q.sn - c;
    v[1].u0 = q.s + c + 0.5f;
    v[1].v0 = q.s + 0.5f - c;
    v[2].u0 = t - q.s;
    v[2].v0 = q.sn + c;
    v[3].u0 = c + 0.5f - q.s;
    v[3].v0 = q.s + c + 0.5f;
    v[0].diffuse = v[1].diffuse = v[2].diffuse = v[3].diffuse = 0xffffffff;
    v[0].z = v[1].z = v[2].z = v[3].z = 0.9f;
    v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1.0f;
    v[0].specular = v[1].specular = v[2].specular = v[3].specular = 0;
    Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)v, 4);
}

#include "session.h"
extern char g_HitSectors[2][12];                             // 0xbf6920 (hudmisc.cpp)
extern int g_Frame;                                          // 0x9f374c
GMaterial *g_HitMat;                                         // 0xbf6b84
int g_HitBox[4];                                             // 0xbf6978: x1, x2, y1, y2

// 0x5035f0: the marks of the hits in the 12 sectors around the box of the
// hits (they blink): red for the hits of kind 0, yellow for kind 1. Not
// in some game modes (flag 1).
// near: the forms of DrawCompassRose (the structure of the box, the
// structure of the sine) give retail's x87 instructions. What is left:
// retail keeps the angle `a` in a stack slot (-0x14) and in %edi; it adds
// 0xc0000040 to %edi and shifts %edi in the loop body, and loads `a`
// again at the end of each pass (mov -0x14(%ebp),%edi; add
// $0x15555540,%edi). Ours keeps `a` in %edi for the full loop and makes
// the shifted value in %eax (lea; shr). Retail's frame is 0xe8 (ours
// 0xe0): the slot of `a` and one slot (-0x28) that no instruction uses.
// Retail's slots: s -0x4, sine -0x8, i -0xc, y1 -0x10, a -0x14, y2 -0x18,
// x2 -0x1c, t -0x20, x1 -0x24, cy -0x2c, cx -0x30, the 64-bit temporary
// -0x38, the box -0x48. Tried for `a`: a dead use of its address (VC6
// then loads it after the call, with no %edi); an inline function that
// changes its parameter; a local for the shifted value.
void DrawHitSectors(void)
{
    int x1;
    int x2;
    int y2;
    int y1;
    int i;
    unsigned int a;
    FBOX f;
    float cx, cy, r, g, c, t;
    struct { float sn, s; } q;
    DWORD color;
    HUDVERT v[4];

    if (!g_HitMat || (g_GameFlags & 1))
        return;
    x1 = g_HitBox[0];
    y1 = g_HitBox[2];
    x2 = g_HitBox[1];
    y2 = g_HitBox[3];
    ViewPoint(&g_Viewport, &x1, &y1);
    ViewPoint(&g_Viewport, &x2, &y2);
    f.x1 = (float)x1;
    f.y1 = (float)y1;
    f.x2 = (float)x2;
    f.y2 = (float)y2;
    BoxCenter(&f, &cx, &cy);
    for (i = 0, a = 0x15555540; i < 12; i++, a += 0x15555540) {
        if ((!g_HitSectors[0][i] && !g_HitSectors[1][i]) || !(g_Frame & 8))
            continue;
        color = g_HitSectors[0][i] ? 0xffff2020 : 0xff808020;
        Ghw_SelectMaterial(g_HitMat, 0x1300000);
        r = f.y1 * 1.25f;
        v[0].x = v[2].x = cx - r;
        v[1].x = v[3].x = r + cx;
        v[0].y = v[1].y = cy - r;
        v[2].y = v[3].y = r + cy;
        v[0].z = v[1].z = v[2].z = v[3].z = 0.9f;
        v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1.0f;
        v[0].specular = v[1].specular = v[2].specular = v[3].specular = 0;
        g = (float)((a + 0xc0000040) >> 16) * 9.58738019107841e-05f;
        q.sn = (float)sin(g);
        c = (float)cos(g) * ROSE_SCALE;
        t = 0.5f - c;
        q.s = q.sn * ROSE_SCALE;
        v[0].u0 = q.s + t;
        q.sn = 0.5f - q.s;
        v[0].v0 = q.sn - c;
        v[1].u0 = q.s + c + 0.5f;
        v[1].v0 = q.s + 0.5f - c;
        v[2].u0 = t - q.s;
        v[2].v0 = q.sn + c;
        v[3].u0 = c + 0.5f - q.s;
        v[3].v0 = q.s + c + 0.5f;
        v[0].diffuse = v[1].diffuse = v[2].diffuse = v[3].diffuse = color;
        Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)v, 4);
    }
}

// 0x502a60: a picture of the HUD as a quad of the size tw x th at x, y
// (screen units of the HUD view). The four diffuse colours are set in one
// statement at the end: then fv gets the slot of w, as in retail.
void DrawHudQuad(int x, int y, int w, int h, int tw, int th, GMaterial *mat, DWORD color)
{
    int x0, y0, x1, y1;
    float fy0, fy1, fu, fv;
    HUDVERT v[4];

    x0 = x;
    y0 = y;
    x1 = x + tw;
    y1 = y + th;
    if (mat) {
        Ghw_SelectMaterial(mat, 0x300000);
        ViewPoint(&g_Viewport, &x0, &y0);
        ViewPoint(&g_Viewport, &x1, &y1);
        v[0].z = v[1].z = v[2].z = v[3].z = 0.9f;
        v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1.0f;
        v[0].specular = v[1].specular = v[2].specular = v[3].specular = 0;
        v[0].x = v[2].x = (float)x0;
        v[1].x = v[3].x = (float)x1;
        v[0].y = v[1].y = fy0 = (float)y0;
        v[2].y = v[3].y = fy1 = (float)y1;
        fu = 0.05f / w;
        fv = 0.05f / h;
        v[0].u0 = v[2].u0 = fu;
        v[0].v0 = v[1].v0 = fv;
        v[1].u0 = v[3].u0 = 1.0f / ((float)x1 - (float)x0) + (1.0f - fu);
        v[2].v0 = v[3].v0 = 1.0f / (fy1 - fy0) + (1.0f - fv);
        v[0].diffuse = v[1].diffuse = v[2].diffuse = v[3].diffuse = color;
        Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)v, 4);
    }
}

// 0x502be0: a texture of the HUD from a .TGA or a .PCX file (the PCX
// pixels become the alpha of white) and its size; 0 when it does not load.
GTexture *LoadHudTexture(char *name, int *width, int *height)
{
    char up[0x100];
    IMAGEFILE img;
    GTexture *tex;
    int i, err;

    strcpy(up, name);
    _strupr(up);
    InitImage(&img);
    if (strstr(up, ".TGA"))
        err = LoadTGA(&img, name);
    else if (strstr(up, ".PCX"))
        err = LoadPicture(&img, name);
    else
        err = 1;
    if (err)
        return 0;
    if (strstr(up, ".PCX")) {
        for (i = 0; i < img.width * img.height; i++)
            ((DWORD *)img.data)[i] = (((DWORD *)img.data)[i] << 24) | 0xffffff;
    }
    tex = Ghw_CreateTexture(name, img.data, img.width, img.height, 0, 0x140000);
    *width = img.width;
    *height = img.height;
    FreeImage(&img);
    return tex;
}

// 0x502d10. A texture of the HUD and its size;
// nothing if there is no file.
void LoadHudTex(char *name, HUDTEX *tex)
{
    if (file_ExistsEx(name)) {
        int width, height;
        GTexture *t = LoadHudTexture(name, &width, &height);
        GMaterial *mat = Ghw_CreateMaterial(t, 0x651);
        if (mat) {
            tex->mat = mat;
            tex->width = width;
            tex->height = height;
        }
    }
}

VECTOR g_HudEye;                                             // 0xbf57b0, the eye of the view

// The dot product of the plane p and the point v in 22-bit fixed point
// (rounded), with a 64-bit sum.
#pragma warning(disable: 4035)
inline int PlaneDot22(int *p, VECTOR *v)
{
    __asm {
        mov esi, p
        mov edi, v
        mov eax, [esi]
        imul dword ptr [edi]
        mov ebx, eax
        mov eax, [esi + 4]
        mov ecx, edx
        imul dword ptr [edi + 4]
        add ebx, eax
        mov eax, [esi + 8]
        adc ecx, edx
        imul dword ptr [edi + 8]
        add eax, ebx
        adc edx, ecx
        add eax, 0x200000
        adc edx, 0
        shrd eax, edx, 22
    }
}

// a * b / c with a 64-bit product.
inline int HudMulDiv(int a, int b, int c)
{
    __asm {
        mov eax, a
        imul b
        idiv c
    }
}
#pragma warning(default: 4035)

// v moves to the plane p of the view when the eye is in front of the plane
// and v is behind it. 1 when it moves.
inline int ClipToPlane(int *p, VECTOR *v)
{
    int a, b, s;
    VECTOR d;

    a = PlaneDot22(p, &g_HudEye) + p[3];
    b = PlaneDot22(p, v) + p[3];
    if (a > 0 && b < 0) {
        a = abs(a);
        s = abs(b) + a;
        d.x = v->x - g_HudEye.x;
        d.y = v->y - g_HudEye.y;
        d.z = v->z - g_HudEye.z;
        v->x = g_HudEye.x + HudMulDiv(d.x, a, s);
        v->y = g_HudEye.y + HudMulDiv(d.y, a, s);
        v->z = g_HudEye.z + HudMulDiv(d.z, a, s);
        return 1;
    }
    return 0;
}

// 0x502d60: the point v of the view (x is the depth) in pixels of the HUD
// (x, y), clipped to the four side planes of the view. 1 when it was
// clipped or when it is nearer than the near plane. near: retail loads the
// planes as immediates (a global of their own at 0x7159ac, not a part of
// render.cpp's g_Camera); ours keeps g_Camera + 0x7c in a stack slot.
int HudProject(VECTOR *v)
{
    int clipped = 0;
    int s;

    if (ClipToPlane((int *)(g_Camera + 0x7c), v))
        clipped = 1;
    if (ClipToPlane((int *)(g_Camera + 0x8c), v))
        clipped = 1;
    if (ClipToPlane((int *)(g_Camera + 0x9c), v))
        clipped = 1;
    if (ClipToPlane((int *)(g_Camera + 0xac), v))
        clipped = 1;
    if (v->x < *(int *)(g_Camera + 0x78))
        return 1;
    if (v->x > g_HudFocal >> 15)
        s = FixedDiv(g_HudFocal, v->x);
    else
        s = 0x7fffffff;
    v->x = (g_HudCenterX - FixedMul(v->y, s)) >> 16;
    v->y = (g_HudCenterY - FixedMul(v->z, s)) >> 16;
    return clipped;
}

// The places of the items of the HUD (hudpos.def) that no other function
// of the HUD reads yet; the names come from the keys of the file.
struct HUDLDO {
    int x;                                      // +0x00
    int y;                                      // +0x04
    int w;                                      // +0x08
};
int g_TargetCamBox[4];                                       // 0xbf6988: x1, x2, y1, y2
int g_LModeX;                                                // 0xbf69b8
int g_LModeY;                                                // 0xbf69bc
int g_FarpInfoX;                                             // 0xbf69c0
int g_FarpInfoY;                                             // 0xbf69c4
int g_TModeX;                                                // 0xbf69c8
int g_TModeY;                                                // 0xbf69cc
int g_BayX;                                                  // 0xbf69d8
int g_BayY;                                                  // 0xbf69dc
int g_GearX;                                                 // 0xbf69e0
int g_GearY;                                                 // 0xbf69e4
int g_TargetsX;                                              // 0xbf69e8
int g_TargetsY;                                              // 0xbf69ec
int g_AglRadius;                                             // 0xbf69f8
int g_AglTLX;                                                // 0xbf69fc
int g_AglBRX;                                                // 0xbf6a00
int g_AglY;                                                  // 0xbf6a04
int g_AglLen;                                                // 0xbf6a08
int g_RocLen;                                                // 0xbf6a0c
int g_VvR;                                                   // 0xbf6a10
int g_VvX;                                                   // 0xbf6a14
int g_VvY;                                                   // 0xbf6a18
int g_VvLen;                                                 // 0xbf6a1c
int g_LandX;                                                 // 0xbf6a20
int g_LandY;                                                 // 0xbf6a24
int g_LandWidth;                                             // 0xbf6a28
int g_FlagCarrierX;                                          // 0xbf6a48
int g_FlagCarrierY;                                          // 0xbf6a4c
int g_HudCtr;                                                // 0xbf6a50
int g_HdtY1;                                                 // 0xbf6a54
int g_HdtY2;                                                 // 0xbf6a58
int g_HudWpc;                                                // 0xbf6a5c
int g_HdtFov;                                                // 0xbf6a60
int g_HudTi;                                                 // 0xbf6a64
int g_HudTiTY;                                               // 0xbf6a68
int g_HudTiBY;                                               // 0xbf6a6c
int g_GsXPos;                                                // 0xbf6a70
int g_GsYPos;                                                // 0xbf6a74
int g_TargetNameX;                                           // 0xbf6a78
int g_TargetNameY;                                           // 0xbf6a7c
int g_StateDX;                                               // 0xbf6a98
int g_StateDY;                                               // 0xbf6a9c
HUDLDO g_Ldo[6];                                             // 0xbf6ac8: ldo_cannon, _hydra, _stinger, _hellfire, _artillery, _flares
int g_LdoEfamsEmptyX;                                        // 0xbf6b10
int g_LdoEfamsEmptyY;                                        // 0xbf6b14
int g_StatePlateX[8];                                        // 0xbf6c68
int g_StatePlateY[8];                                        // 0xbf6c88
extern int g_IconAlphaMin;                                   // 0xbf69ac (hudmisc.cpp)
extern int g_IconAlphaMax;                                   // 0xbf69b0 (hudmisc.cpp)
extern int g_IconFade;                                       // 0xbf69b4 (hudmisc.cpp)
extern int g_FadeLines1X;                                    // 0xbf6a88 (hudmisc.cpp)
extern int g_FadeLines1Y;                                    // 0xbf6a8c (hudmisc.cpp)
extern int g_FadeLines2X;                                    // 0xbf6a90 (hudmisc.cpp)
extern int g_FadeLines2Y;                                    // 0xbf6a94 (hudmisc.cpp)
extern int g_HudBaseX;                                       // 0xbf6aa0 (hudmisc.cpp)
extern int g_HudBaseY;                                       // 0xbf6aa4 (hudmisc.cpp)
extern RECT g_HealthBar;                                     // 0xbf6aa8 (hudmisc.cpp)
extern RECT g_ChargeBar;                                     // 0xbf6ab8 (hudmisc.cpp)
extern int g_TeamTextX;                                      // 0xbf6b18 (hudmisc.cpp)
extern int g_TeamTextY;                                      // 0xbf6b1c (hudmisc.cpp)
extern DWORD g_StanceColors[3];                              // 0xbf6ca8 (hudmisc.cpp)
extern int g_StanceX;                                        // 0xbf6cb4 (hudmisc.cpp)
extern int g_StanceY;                                        // 0xbf6cb8 (hudmisc.cpp)
extern int g_HelpKeyTexX;                                    // 0xbf6cc4 (hudmisc.cpp)
extern int g_HelpKeyTexY;                                    // 0xbf6cc8 (hudmisc.cpp)
extern int g_HelpKeyX;                                       // 0xbf6ccc (hudmisc.cpp)
extern int g_HelpKeyY;                                       // 0xbf6cd0 (hudmisc.cpp)
extern int g_StanceDX[5];                                    // 0xbf6cd4 (hudmisc.cpp)
extern int g_StanceDY[5];                                    // 0xbf6ce8 (hudmisc.cpp)
extern int g_IconX;                                          // 0xbf6ea8 (hudmisc.cpp)
extern int g_IconY;                                          // 0xbf6eac (hudmisc.cpp)

// 0x504230: a line of hudpos.def: the places of the items of the HUD, the
// pictures of the stances and of the state plates, the colours of the
// stances, and (HUDDECLUT_*) the masks of the game types that show an item.
// The return value is always 0 (the parse does not stop).
int ParseHudPos(TOKENS *tokens, int line)
{
    int i;
    int m;

    if (!tokens)
        return 0;
    if (!_stricmp(tokens->token[0], "HUDSPINMAPX1"))
        g_HitBox[0] = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDSPINMAPX2"))
        g_HitBox[1] = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDSPINMAPY1"))
        g_HitBox[2] = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDSPINMAPY2"))
        g_HitBox[3] = (int)atof(tokens->token[1]);

    if (!_stricmp(tokens->token[0], "HUDTARGETCAMX1"))
        g_TargetCamBox[0] = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDTARGETCAMX2"))
        g_TargetCamBox[1] = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDTARGETCAMY1"))
        g_TargetCamBox[2] = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDTARGETCAMY2"))
        g_TargetCamBox[3] = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDCHLINE"))
        g_HudTargetSize = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDWIPX")) {
        g_WeaponNameX = (int)atof(tokens->token[1]);
        g_WeaponNameY = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "AMMOCOUNTX"))
        g_AmmoTextX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "AMMOCOUNTY"))
        g_AmmoTextY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDTMODEX"))
        g_TModeX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDTMODEY"))
        g_TModeY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDLMODEX"))
        g_LModeX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDLMODEY"))
        g_LModeY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDTIMECLOCK")) {
        g_ReplayTextX = (int)atof(tokens->token[1]);
        g_ReplayTextY = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "HUDBayX"))
        g_BayX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDBayY"))
        g_BayY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDGearX"))
        g_GearX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDGearY"))
        g_GearY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDTargetsX"))
        g_TargetsX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDTargetsY"))
        g_TargetsY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDAGLRADIUS"))
        g_AglRadius = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDAGLTLX"))
        g_AglTLX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDAGLBRX"))
        g_AglBRX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDAGLY"))
        g_AglY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDAGLLEN"))
        g_AglLen = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDROCLEN"))
        g_RocLen = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDVVR"))
        g_VvR = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDVVX"))
        g_VvX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDVVY"))
        g_VvY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDVVLEN"))
        g_VvLen = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDLANDWIDTH"))
        g_LandWidth = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDLANDX"))
        g_LandX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDLANDY"))
        g_LandY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDWPDX"))
        g_WaypointTextX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDWPDY"))
        g_WaypointTextY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDFARPINFOX"))
        g_FarpInfoX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDFARPINFOY"))
        g_FarpInfoY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "1STPTARGETNAMEX"))
        g_TargetNameX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "1STPTARGETNAMEY"))
        g_TargetNameY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDTITLEX"))
        g_HudTitleX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDTITLEY"))
        g_HudTitleY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDPINGX"))
        g_MsTextX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDPINGY"))
        g_MsTextY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDPINGRIGHT"))
        g_MsTextCentred = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDFLAGCARRIER")) {
        g_FlagCarrierX = (int)atof(tokens->token[1]);
        g_FlagCarrierY = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "HUDCTR"))
        g_HudCtr = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDHDTY1"))
        g_HdtY1 = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDHDTY2"))
        g_HdtY2 = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDHDTFOV"))
        g_HdtFov = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDWPC"))
        g_HudWpc = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDTI"))
        g_HudTi = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDTITY"))
        g_HudTiTY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDTIBY"))
        g_HudTiBY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDGSXPOS"))
        g_GsXPos = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDGSYPOS"))
        g_GsYPos = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "basealphavalue"))
        g_IconAlphaMin = (int)(atof(tokens->token[1]) * 0.01 * 255);
    else if (!_stricmp(tokens->token[0], "highalphavalue"))
        g_IconAlphaMax = (int)(atof(tokens->token[1]) * 0.01 * 255);
    else if (!_stricmp(tokens->token[0], "alphafadetime"))
        g_IconFade = (int)(atof(tokens->token[1]) * 62);
    else if (!_stricmp(tokens->token[0], "mapcoords")) {
        g_GridRefX = (int)atof(tokens->token[1]);
        g_GridRefY = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "HUDCLIPDX"))
        g_HudBaseX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDCLIPDY"))
        g_HudBaseY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDWPNICON")) {
        g_IconX = (int)atof(tokens->token[1]);
        g_IconY = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "HUDCHATTEXT")) {
        g_FadeLines1X = (int)atof(tokens->token[1]);
        g_FadeLines1Y = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "HUDSYSTEXT")) {
        g_FadeLines2X = (int)atof(tokens->token[1]);
        g_FadeLines2Y = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "HUDSTANCE")) {
        i = (int)atof(tokens->token[1]);
        g_StanceDX[i] = (int)atof(tokens->token[2]);
        g_StanceDY[i] = (int)atof(tokens->token[3]);
        strcpy(g_StanceNames[i], tokens->token[4]);
    } else if (!_stricmp(tokens->token[0], "HUDSTANCEPOS")) {
        g_StanceX = (int)atof(tokens->token[1]);
        g_StanceY = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "cargopos")) {
        g_CarryX = (int)atof(tokens->token[1]);
        g_CarryY = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "roomtktxtpos")) {
        g_HelpKeyX = (int)atof(tokens->token[1]);
        g_HelpKeyY = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "roomtkpos")) {
        g_HelpKeyTexX = (int)atof(tokens->token[1]);
        g_HelpKeyTexY = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "stancecolor_good")) {
        g_StanceColors[0] = (int)atof(tokens->token[1]) << 16;
        g_StanceColors[0] |= (int)atof(tokens->token[2]) << 8;
        g_StanceColors[0] |= (int)atof(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "stancecolor_middle")) {
        g_StanceColors[1] = (int)atof(tokens->token[1]) << 16;
        g_StanceColors[1] |= (int)atof(tokens->token[2]) << 8;
        g_StanceColors[1] |= (int)atof(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "stancecolor_bad")) {
        g_StanceColors[2] = (int)atof(tokens->token[1]) << 16;
        g_StanceColors[2] |= (int)atof(tokens->token[2]) << 8;
        g_StanceColors[2] |= (int)atof(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "AHZFRONT"))
        strcpy(g_HudTexName9, tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "AHZBACK"))
        strcpy(g_HudTexName10, tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDSCOPERANGEXY")) {
        g_ScopeDistPos.x = (int)atof(tokens->token[1]);
        g_ScopeDistPos.y = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "HUDBINOCSRANGEXY")) {
        g_DistTextX = (int)atof(tokens->token[1]);
        g_DistTextY = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "HUDSCOPEZEROXY")) {
        g_ScopeZeroPos.x = (int)atof(tokens->token[1]);
        g_ScopeZeroPos.y = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "HUDSCOPEMAGXY")) {
        g_ScopeMagPos.x = (int)atof(tokens->token[1]);
        g_ScopeMagPos.y = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "HUDTEAMXY")) {
        g_TeamTextX = (int)atof(tokens->token[1]);
        g_TeamTextY = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "HUDHLTHX"))
        g_HealthBar.left = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDHLTHY"))
        g_HealthBar.top = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDHLTHXS"))
        g_HealthBar.right = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDHLTHYS"))
        g_HealthBar.bottom = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDPWRX"))
        g_ChargeBar.left = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDPWRY"))
        g_ChargeBar.top = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDPWRXS"))
        g_ChargeBar.right = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDPWRYS"))
        g_ChargeBar.bottom = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDSTATEDX"))
        g_StateDX = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "HUDSTATEDY"))
        g_StateDY = (int)atof(tokens->token[1]);
    else if (!_stricmp(tokens->token[0], "Stateplate")) {
        i = (int)atof(tokens->token[1]);
        g_StatePlateX[i] = (int)atof(tokens->token[2]);
        g_StatePlateY[i] = (int)atof(tokens->token[3]);
        strcpy(g_HudTexNames[i], tokens->token[4]);
    } else if (!_stricmp(tokens->token[0], "ldo_cannon")) {
        g_Ldo[0].x = (int)atof(tokens->token[1]);
        g_Ldo[0].w = (int)atof(tokens->token[2]);
        g_Ldo[0].y = (int)atof(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "ldo_hydra")) {
        g_Ldo[1].x = (int)atof(tokens->token[1]);
        g_Ldo[1].w = (int)atof(tokens->token[2]);
        g_Ldo[1].y = (int)atof(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "ldo_stinger")) {
        g_Ldo[2].x = (int)atof(tokens->token[1]);
        g_Ldo[2].w = (int)atof(tokens->token[2]);
        g_Ldo[2].y = (int)atof(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "ldo_hellfire")) {
        g_Ldo[3].x = (int)atof(tokens->token[1]);
        g_Ldo[3].w = (int)atof(tokens->token[2]);
        g_Ldo[3].y = (int)atof(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "ldo_artillery")) {
        g_Ldo[4].x = (int)atof(tokens->token[1]);
        g_Ldo[4].w = (int)atof(tokens->token[2]);
        g_Ldo[4].y = (int)atof(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "ldo_flares")) {
        g_Ldo[5].x = (int)atof(tokens->token[1]);
        g_Ldo[5].w = (int)atof(tokens->token[2]);
        g_Ldo[5].y = (int)atof(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "ldo_efamsempty")) {
        g_LdoEfamsEmptyX = (int)atof(tokens->token[1]);
        g_LdoEfamsEmptyY = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_MSNTITLE")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[0] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_FARPINFO")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[1] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_WAYPOINT")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[2] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_ALTGRP")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[3] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_SPEED")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[4] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_TMODE")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[5] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_CKPTCOND")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[6] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_DMGBAR")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[7] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_PWRBAR")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[21] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_CLOCK")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[22] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_WPNGRP")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[8] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_CFGDISP")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[9] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_TRQIND")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[10] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_CTAPE")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[11] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_LOLLIS")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[12] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_HOLEINGRND")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[13] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_XHAIRS")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[14] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_VELVECT")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[15] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_FARPIND")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[16] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_TARGDMGDISP")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[17] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_SPINMAP")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[18] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_TRGTCNT")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[19] = m;
    } else if (!_stricmp(tokens->token[0], "HUDDECLUT_TEAMID")) {
        m = 0;
        if (atof(tokens->token[1]) != 0.0)
            m = 1;
        if (atof(tokens->token[2]) != 0.0)
            m |= 2;
        if (atof(tokens->token[3]) != 0.0)
            m |= 4;
        if (atof(tokens->token[4]) != 0.0)
            m |= 8;
        g_HudItemMask[20] = m;
    }
    return 0;
}
