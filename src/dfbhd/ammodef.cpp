// ammodef.cpp -- the ammunition definitions: the "ammo" records of the
// ammo file (read in two passes: count, then parse), their defaults, and
// the effects (particles, sounds, lights) that an ammunition makes on each
// kind of impact.
// Reconstructed for dfsrc from dfbhd.exe (0x40f280..0x4114b0); the
// eighth object of the link. The file name is in its error messages
// ("D:\NC\df4\code\ammodef.cpp").

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "object.h"
#include "action.h"
#include "ammodef.h"

typedef int (*PARSEFN)(TOKENS *tokens, int line);

extern "C" {
void Error(char *message);                                   // 0x4c5ee0
void ParseFile(char *file, PARSEFN fn, int magic);           // 0x4c6230
void *fmem_AllocAlign(int size, int unused1, int unused2, char *name, int align); // 0x563930
void *fmem_Free(void *p);                                     // 0x563a20
void LoadItem(int id);                                       // 0x43d6a0 (dlgitems.cpp)
void PrecacheSoundSet(PARTDEF *p, void *cache);              // 0x563140
void PlaySoundDelayed(void *sound, VECTOR *pos, OBJECT *src); // 0x4be660 (dbf.cpp)
void SpawnEffect(int a, int b, VECTOR *pos, int sound);      // 0x55c0e0
void ImpactMark(int a, int b, int x, int y, int z, int kind); // 0x5283d0
int AddLight(VECTOR *pos, int radius, int color, int a, int b); // 0x50ca40
void SetLightFlags(int light, int a, int b);                     // 0x50cc40
void AddTimedMark(VECTOR *pos, int kind, int a, int flags, int b, int c, int d); // 0x43d290
int ParseAmmoDef(TOKENS *tokens, int line);
AMMODEF *NewAmmoDef(char *name);
void AmmoDefaults(AMMODEF *a);
void SetAmmoEffects(AMMODEF *a);
int CountAmmoDef(TOKENS *tokens, int line);
}

extern char g_SoundBank[];                               // 0x9fb900

int g_UsedAmmoDefs;                                          // 0x683bc0
int g_Parse683bc8;                                           // 0x683bc8
int g_Parse683bcc;                                           // 0x683bcc
char *g_AmmoFile;                                            // 0x683bd0
int g_Parse683bd4;                                           // 0x683bd4
int g_AmmoLine;                                              // 0x683bd8
int g_Parse683bdc;                                           // 0x683bdc
int g_NumParsedEffects;                                      // 0x683be0
AMMOEFFECT g_ParsedEffects[24];                              // 0x683be4
AMMOEFFECT g_DefaultEffects[24];                             // 0x683d68
AMMODEF *g_AmmoDefs;                                         // 0x683ee8
int g_NumAmmoDefs;                                           // 0x683eec
// 0x683ef0: a global that is not known.
int g_AmmoType;                                              // 0x683ef4, the ammunition of a new round (rounds.cpp)

// 0x40f280: the particle of the effect of kind 5 of the ammunition id.
PARTDEF *AmmoParticle(int id)
{
    AMMODEF *a;
    PARTDEF *p;
    AMMOEFFECT *e;
    int i;

    if (id < 0 || id >= g_NumAmmoDefs)
        return 0;
    p = g_DefaultEffects[5].particle;
    a = &g_AmmoDefs[id];
    if (a->numeffects)
        for (i = 0, e = a->effects; i < a->numeffects; i++, e++)
            if (e->type == 5)
                p = e->particle;
    return p;
}

// near: the loop that clears g_ParsedEffects addresses the fields from
// another base (4 bytes differ).
// 0x40f2e0: reads the ammo file: the first pass counts the "ammo"
// records, the second one parses them.
// Retail bug: with more than 256 records it allocates 256 but clears and
// parses all of them (docs/RETAIL_BUGS.md).
void LoadAmmoDefs(char *file)
{
    int i;
    int n;
    AMMODEF *a;

    g_Parse683bc8 = 0;
    g_Parse683bcc = 0;
    g_AmmoFile = file;
    g_Parse683bd4 = 1;
    g_AmmoLine = 0;
    g_Parse683bdc = 0;
    g_NumParsedEffects = 0;
    for (i = 0; i < 24; i++) {
        g_ParsedEffects[i].type = 0;
        g_ParsedEffects[i].sound = 0;
        g_ParsedEffects[i].unknown0c = 0;
        g_ParsedEffects[i].particle = 0;
    }
    g_UsedAmmoDefs = 0;
    if (!g_NumAmmoDefs) {
        ParseFile(file, CountAmmoDef, 0x2a5a8ead);
        n = g_NumAmmoDefs;
        if (!g_AmmoDefs) {
            if (n > 256) {
                n = 256;
                Error("D:\\NC\\df4\\code\\ammodef.cpp Attempted to allocate too many AMMODEFS");
            }
            g_AmmoDefs = (AMMODEF *)fmem_AllocAlign(n * sizeof(AMMODEF), 0x10, 0, "Ammo Defs", 0x4000);
            if (!g_AmmoDefs) {
                Error("D:\\NC\\df4\\code\\ammodef.cpp Could not allocate memory for Ammo Defs");
                g_NumAmmoDefs = 0;
            }
        }
    }
    memset(g_AmmoDefs, 0, g_NumAmmoDefs * sizeof(AMMODEF));
    ParseFile(file, ParseAmmoDef, 0x2a5a8ead);
    if (g_AmmoDefs)
        for (i = 0, a = g_AmmoDefs; i < g_NumAmmoDefs; i++, a++) {
            if (a->sound1)
                LoadItem(a->sound1);
            if (a->sound2)
                LoadItem(a->sound2);
        }
}

// 0x40f460: the effects of the first definition are g_DefaultEffects.
void FreeAmmoDefs(void)
{
    int i;

    if (g_AmmoDefs) {
        for (i = 1; i < g_NumAmmoDefs; i++)
            if (g_AmmoDefs[i].numeffects) {
                fmem_Free(g_AmmoDefs[i].effects);
                g_AmmoDefs[i].effects = 0;
            }
        fmem_Free(g_AmmoDefs);
        g_AmmoDefs = 0;
    }
    g_UsedAmmoDefs = 0;
    g_NumAmmoDefs = 0;
}

// 0x40f4f0: the definition id (the first one if id is out of range).
AMMODEF *GetAmmoDef(int id)
{
    if (id < 0 || id >= g_NumAmmoDefs)
        return g_AmmoDefs;
    return &g_AmmoDefs[id];
}

// 0x40f520: the id of the definition of this name (0 if there is none).
int FindAmmoDef(char *name)
{
    int i;

    for (i = 0; i < g_NumAmmoDefs; i++)
        if (!_stricmp(name, g_AmmoDefs[i].name))
            return i;
    return 0;
}

// 0x40f570
void PrecacheAmmoDefs(void)
{
    int i;
    int j;
    AMMOEFFECT *e;

    if (g_AmmoDefs)
        for (i = 0; i < g_NumAmmoDefs; i++)
            if (g_AmmoDefs[i].numeffects)
                for (j = 0, e = g_AmmoDefs[i].effects; j < g_AmmoDefs[i].numeffects; j++, e++)
                    if (e->particle)
                        PrecacheSoundSet(e->particle, g_SoundBank);
}

// The colour of the light is a local: retail pushes unknown98 before it
// loads unknown90.
// 0x40f5f0: the effects of an impact of the kind type (the default
// effect if the ammunition has none of that kind).
void AmmoEffect(AMMODEF *a, int type, IMPACT *p)
{
    AMMOEFFECT *e;
    int i;
    VECTOR pos;
    int light;
    int color;

    if (type >= 24)
        type = 4;
    e = &g_DefaultEffects[type];
    if (a->numeffects > 0)
        for (i = 0; i < a->numeffects; i++)
            if (a->effects[i].type == type) {
                e = &a->effects[i];
                break;
            }
    if (e->particle && (p->flags & 0x80000000))
        PlaySoundDelayed(e->particle, &p->pos, (OBJECT *)p->unknown18);
    if (e->sound && (p->flags & 0x40000000))
        SpawnEffect(p->unknown04, p->unknown00, &p->pos, e->sound);
    if (p->unknown00)
        ImpactMark(p->unknown04, p->unknown00, p->pos.x, p->pos.y, p->pos.z, a->unknown86);
    if (a->unknown94 && (p->flags & 0x40000000)) {
        pos = p->pos;
        pos.z += a->unknown94 >> 1;
        color = a->unknown90;
        light = AddLight(&pos, a->unknown94, color, 2, a->unknown98);
        SetLightFlags(light, 0x100, 0);
    }
    if (e->unknown0c)
        AddTimedMark(&p->pos, e->unknown0c, 0, p->flags, 0, 0, 0xba);
}

// Copies at most n - 1 characters of src to dst, with the end 0.
inline void CopyName(char *dst, char *src, int n)
{
    if (dst) {
        if (src)
            while (n > 1 && *src) {
                *dst++ = *src++;
                n--;
            }
        *dst = 0;
    }
}

// near: retail saves ebx with esi and edi at the start; ours saves it at
// the name copy (shrink-wrapping).
// 0x40f750: the next free definition, cleared, with the name.
AMMODEF *NewAmmoDef(char *name)
{
    AMMODEF *a;

    if (g_UsedAmmoDefs >= g_NumAmmoDefs) {
        Error("Used up ammo def slots");
        return 0;
    }
    a = &g_AmmoDefs[g_UsedAmmoDefs++];
    a->unknown00 = 0;
    a->unknown04 = -1;
    a->unknown24 = 0;
    a->unknown08 = -1;
    a->unknown20 = -1;
    a->unknown28 = 0;
    a->unknown2c = 0;
    a->sound2 = 0;
    a->sound1 = 0;
    a->unknown18 = 0;
    a->unknown1c = 0x10000;
    a->unknown0c = 0;
    a->unknown38 = 0;
    a->unknown3a = 0;
    a->unknown3c = 0;
    a->unknown44 = 0;
    a->unknown48 = 0;
    a->unknown4c = 0x7fffffff;
    a->unknown50 = 0;
    a->unknown54 = 0;
    a->unknown5c = 0;
    a->unknownc8 = 0;
    a->unknownc9 = 0;
    a->unknowncb = 0x18;
    a->unknown60 = -1;
    a->unknown64 = -1;
    a->unknown68 = -1;
    a->unknown6c = 0;
    a->unknown70 = 0;
    a->unknown74 = 0;
    a->unknown76 = 0;
    a->effects = 0;
    a->numeffects = 0;
    a->unknown80 = 0;
    a->unknown84 = 0;
    a->unknown86 = 0;
    CopyName(a->name, name, sizeof(a->name));
    return a;
}

// 0x40f860: ParseAmmoDef, the parser of the records (todo).

// 0x411290: counts the "ammo" records (the first pass).
int CountAmmoDef(TOKENS *tokens, int line)
{
    char *w;

    if (tokens) {
        w = tokens->token[0];
        g_AmmoLine = line;
        if (!_stricmp(w, "ammo"))
            g_NumAmmoDefs++;
    }
    return 0;
}

// 0x4112d0: the fields that the record did not give (-1) come from the
// first definition.
void AmmoDefaults(AMMODEF *a)
{
    if (a == g_AmmoDefs)
        return;
    if (a->unknown04 == -1)
        a->unknown04 = g_AmmoDefs->unknown04;
    if (a->unknown08 == -1)
        a->unknown08 = g_AmmoDefs->unknown08;
    if (a->unknown20 == -1)
        a->unknown20 = g_AmmoDefs->unknown20;
    if (a->sound1 == -1)
        a->sound1 = g_AmmoDefs->sound1;
    if (a->sound2 == -1)
        a->sound2 = a->sound1;
    if (a->unknown1c == -1)
        a->unknown1c = g_AmmoDefs->unknown1c;
}

// near: the registers: retail keeps n in a stack slot and the table
// pointer in eax.
// 0x411350: copies the parsed effects to the definition (the first
// definition uses g_DefaultEffects).
void SetAmmoEffects(AMMODEF *a)
{
    int n = g_NumParsedEffects;
    int i;
    AMMOEFFECT *e;
    char buf[128];

    if (a->effects || a->numeffects)
        return;
    if (a == g_AmmoDefs)
        a->effects = g_DefaultEffects;
    else
        a->effects = (AMMOEFFECT *)fmem_AllocAlign(n * sizeof(AMMOEFFECT), 0x10, 0, "AmmoEffects", 0x4000);
    if (g_ParsedEffects[1].type)
        a->unknown80 = g_ParsedEffects[1].sound;
    for (i = 0; i < 24; i++) {
        if (!g_ParsedEffects[i].type && i > 0)
            continue;
        a->effects[a->numeffects].type = g_ParsedEffects[i].type;
        a->effects[a->numeffects].sound = g_ParsedEffects[i].sound;
        a->effects[a->numeffects].particle = g_ParsedEffects[i].particle;
        a->effects[a->numeffects].unknown0c = g_ParsedEffects[i].unknown0c;
        e = &a->effects[a->numeffects];
        if (e->particle && e->type == 3) {
            a->unknown9c = *(int *)((char *)e->particle + 0x48) << 16;
            if (a->unknown9c > 0x320000)
                a->unknown9c = 0x320000;
        }
        a->numeffects++;
    }
    if (a->numeffects != n) {
        sprintf(buf, "ammodef: error, effects transfer ammo num: %d, nume: %d", a->numeffects, n);
        Error(buf);
    }
}
