// chardefs.cpp -- the character classes of the multiplayer game: the
// "charattr.def" file (the bonuses and penalties of each class, its
// camouflage and its special attributes), the switches that disable each
// attribute, the record of the current player that is saved with the
// game, and the test of the view and a point in a triangle.
// Reconstructed for dfsrc from dfbhd.exe (0x418190..0x4194b0); the
// thirteenth object of the link. The name of the file is ours.

#include <stdio.h>
#include <string.h>
#include "object.h"
#include "client.h"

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
int Checksum(void *p, int size);                             // 0x4c6010
int CfgOpen(char *name, CFGFILE *f);                         // 0x566200
void CfgClose(CFGFILE *f);                                   // 0x566300
int CfgFindSection(char *section, CFGFILE *f);               // 0x5663e0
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

extern int g_FarClip;                                        // 0xb63584
extern int g_PlayerRec872368;                                // 0x872368
extern "C" FILE *g_CmdRecord;                                // 0x87239c (pilot.cpp)
extern "C" FILE *g_CmdReplay;                                // 0x8723a0 (pilot.cpp)
extern struct CMDREC g_ReplayRec;                            // 0x8723a4 (overlay.cpp)
extern char g_PlayerName[];                                  // 0x9f1f28
extern int g_Player9f1f38;                                   // 0x9f1f38
extern int g_Player9f1f3c;                                   // 0x9f1f3c
extern char g_PlayerName2[];                                 // 0x9f1f62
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

// 0x4187e0: the clip flags of a sphere against the planes of the view (1:
// outside); a sphere that is not outside is projected to the screen.
// near: stack slots (retail keeps x in the slot of p and clip at -4).
int ClipSphere(VIEW *v, VECTOR *p, int r)
{
    int y;
    int z;
    int clip;
    int d;
    int n;
    int s;
    int x;

    x = p->x;
    y = p->y;
    z = p->z;
    clip = 0;
    v->clip = 1;
    d = FixedMul22(x, v->planes[0].x) - v->planes[0].d;
    if (d < -r)
        return 1;
    if (d - r > g_FarClip)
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
    v->clip = clip;
    v->scale = FixedMul(s, r);
    p->x = v->cx - FixedMul(y, s);
    p->y = v->cy - FixedMul(z, s);
    p->z = x;
    return clip;
}

// The bit of an attribute name; 0 for an unknown name.
static inline int AttrBit(char *name)
{
    ATTRNAME *a;

    if (name) {
        for (a = g_AttrNames; a->name[0]; a++) {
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

    memset(g_CharAttrs, 0, sizeof(g_CharAttrs));
    i = 0;
    if (CfgOpen("charattr.def", &f)) {
        for (; i < 14; i++) {
            sprintf(g_CharSection, "CHARACTER%d", i + 1);
            if (!CfgFindSection(g_CharSection, &f))
                break;
            c = &g_CharAttrs[i];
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
// options). near: retail repeats the "and 0xff" of the byte for each bit.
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
    CHARATTR *c;

    if (!g_CharAttrs[i].used)
        return 0;
    c = &g_CharAttrs[i];
    if (c->id != id)
        return 0;
    return Checksum(c, sizeof(CHARATTR)) ^ crc;
}

// 0x419180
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
        strcpy(g_PlayerName2, rec.name2);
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
    strcpy(rec.name2, g_PlayerName2);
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
