// ammodef.cpp -- the ammunition definitions: the "ammo" records of the
// ammo file (read in two passes: count, then parse), their defaults, and
// the effects (particles, sounds, lights) that an ammunition makes on each
// kind of impact.
// Reconstructed for dfsrc from dfbhd.exe (0x40f280..0x4114b0); the
// eighth object of the link. The file name is in its error messages
// ("D:\NC\df4\code\ammodef.cpp").

#include "dfint.h"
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
void SpawnEffect(DFINT a, DFINT b, VECTOR *pos, int sound);      // 0x55c0e0
void ImpactMark(DFINT a, DFINT b, int x, int y, int z, int kind); // 0x5283d0
int AddLight(VECTOR *pos, int radius, int color, int a, int b); // 0x50ca40
void SetLightFlags(int light, int a, int b);                     // 0x50cc40
void AddTimedMark(VECTOR *pos, int kind, int a, int flags, int b, DFINT c, int d); // 0x43d290
int ParseAmmoDef(TOKENS *tokens, int line);
AMMODEF *NewAmmoDef(char *name);
void AmmoDefaults(AMMODEF *a);
void SetAmmoEffects(AMMODEF *a);
int CountAmmoDef(TOKENS *tokens, int line);
int FindObjDef(int id);                                      // 0x466cc0
int FindObjDefName(char *name);                              // 0x466c70
int FindParticle(char *name);                                // 0x55cb30
void *FindSoundSet(char *name, void *bank);                  // 0x562a40 (sndtrig.c)
}

extern char g_SoundBank[];                               // 0x9fb900

int g_UsedAmmoDefs;                                          // 0x683bc0
DFINT g_Parse683bc8;                                           // 0x683bc8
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

// near: the loop that clears g_ParsedEffects: retail stores type,
// unknown0c, sound, particle with the base register at sound (+4). Our
// build always takes the field of the SECOND statement as the base and
// keeps the source order of the stores (all 24 orders of the four
// statements give that rule). Also tried: a pointer loop (4 bytes
// longer), "sound = unknown0c = 0". Thus the source of this loop is not
// four plain stores; not found yet.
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
#ifdef DFSRC_MODERN
                g_NumAmmoDefs = n;      // the count of the allocation
#endif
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
    if (!dst)
        return;
    if (!src) {
        *dst = 0;
        return;
    }
    while (n > 1 && *src) {
        *dst++ = *src++;
        n--;
    }
    *dst = 0;
}

// The inline CopyName has two exits that each store the end 0: this
// gives retail's save of ebx with esi and edi. With one store in an
// `if (dst)` block, VC6 saves ebx at the name copy.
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

// A name and its value (the tables of the ammo file).
struct AMMONAME {
    char *name;
    int value;
};
struct AMMOKIND {
    char *name;
    unsigned short kind;
};

// 0x61f940: the kill zone types ("kztype"; the index is the type).
AMMONAME g_KillZoneTypes[8] = {
    { "rounds_kz_null", 0 }, { "rounds_kz_Knife", 1 }, { "rounds_kz_Standard", 2 },
    { "rounds_kz_Medic", 3 }, { "rounds_kz_RadiusBlast", 4 }, { "rounds_kz_C4", 5 },
    { "rounds_kz_Bullets", 6 }, { "rounds_kz_Slash", 7 },
};
// 0x61f980: the kinds of impact of the effects table.
AMMOKIND g_ImpactKinds[24] = {
    { "null", 0 }, { "move", 1 }, { "player", 2 }, { "zip", 3 }, { "obj", 4 },
    { "dirt", 5 }, { "grass", 6 }, { "snow", 7 }, { "cement", 8 }, { "sand", 9 },
    { "packeddirt", 10 }, { "water", 11 }, { "railroad", 12 }, { "mud", 13 },
    { "ice", 14 }, { "quicksand", 15 }, { "stone", 16 }, { "wood", 17 },
    { "metal", 18 }, { "glass", 19 }, { "cloth", 20 }, { "foliage", 21 },
    { "hmetal", 22 }, { "flesh", 23 },
};
// 0x61fa40: the flags of a definition ("flag").
AMMONAME g_AmmoFlags[27] = {
    { "ignoredmg", 0x1 }, { "ignore", 0x2 }, { "muzzle1", 0x4 }, { "muzzle2", 0x8 },
    { "shrapnel", 0x10 }, { "silenced", 0x20 }, { "water", 0x40 },
    { "forcetracer", 0x20000 }, { "nosmoke", 0x100 }, { "nocollide", 0x200 },
    { "nogravity", 0x400 }, { "hasitem", 0x800 }, { "instantkillzone", 0x1000 },
    { "ownerimmune", 0x2000 }, { "useownmove", 0x8000 }, { "noage", 0x10000 },
    { "shotgun", 0x200000 }, { "Detonatesatchels", 0x80 }, { "claymore", 0x400000 },
    { "NoOItems", 0x1000000 }, { "NoMItems", 0x2000000 }, { "NoDItems", 0x4000000 },
    { "IgnorFoilage", 0x8000000 }, { "Priority", 0x10000000 }, { "lawr", 0x40000 },
    { "fgrenade", 0x80000 }, { "tgrenade", 0x100000 },
};

// An error of the ammo file (when g_Parse683bd4, the level of the
// messages, is not 0): the file, the line and name, the token where it is,
// its parameter and the text.
inline void AmmoError(char *name, char *where, char *param, char *text)
{
    char buf[256];

    if (!g_Parse683bd4)
        return;
    sprintf(buf, "%s(%i): %s", g_AmmoFile, g_AmmoLine, name);
    if (where) {
        strcat(buf, " at ");
        strcat(buf, where);
    }
    if (param) {
        strcat(buf, " with param ");
        strcat(buf, param);
    }
    if (text) {
        strcat(buf, ": ");
        strcat(buf, text);
    }
    Error(buf);
}

#define CURAMMO ((AMMODEF *)g_Parse683bc8)

// near: the registers and the order of the blocks.
// The values of atof are in the units of the game: 16.16 fixed point
// (* 65536.0), ticks of 1/62 s (* 62.0), angles (* 11930464.0f, 0xb60b60
// for each degree), angles for each tick (* 192426.84375f).
// 0x40f860: ParseAmmoDef, the second pass over the ammo file: "debug"
// (more messages), "ammo" <name> starts a definition, "end" ends it (or
// its effects table), the fields of the definition, "effects_table" and
// its rows (<kind> <particle> <sound> <n>). Retail bug: the message
// "loaded" uses the name of the definition after it is cleared.
int ParseAmmoDef(TOKENS *tokens, int line)
{
    char *word;
    int i;
    DFINT id;
    int a;
    int b;
    int c;

    if (!tokens)
        return 0;
    word = tokens->token[0];
    g_AmmoLine = line;
    if (!_stricmp(word, "debug")) {
        g_Parse683bd4 = 2;
    } else if (!_stricmp(word, "ammo")) {
        if (CURAMMO) {
            AmmoError(CURAMMO->name, "end", 0, "definition missing end");
            return 1;
        }
        g_Parse683bc8 = (DFINT)NewAmmoDef(tokens->token[1]);
        if (CURAMMO)
            return 0;
        AmmoError(word, tokens->token[1], tokens->token[2], "no more space, increase alloc");
        return 0;
    } else if (!_stricmp(word, "end")) {
        if (!CURAMMO)
            return 0;
        if (g_Parse683bdc) {
            g_Parse683bdc = 0;
            SetAmmoEffects(CURAMMO);
            if (g_Parse683bd4 >= 2)
                AmmoError(CURAMMO->name, 0, 0, "fx table loaded");
            return 0;
        }
        AmmoDefaults(CURAMMO);
#ifdef DFSRC_MODERN
        if (g_Parse683bd4 >= 2)     // before the clear (RETAIL_BUGS.md)
            AmmoError(CURAMMO->name, 0, 0, "loaded");
#endif
        g_Parse683bc8 = 0;
        g_Parse683bcc = 0;
        g_AmmoLine = 0;
        g_Parse683bdc = 0;
        g_NumParsedEffects = 0;
        for (i = 0; i < 24; i++) {
            g_ParsedEffects[i].type = 0;
            g_ParsedEffects[i].unknown0c = 0;
            g_ParsedEffects[i].sound = 0;
            g_ParsedEffects[i].particle = 0;
        }
#ifndef DFSRC_MODERN
        if (g_Parse683bd4 >= 2)
            AmmoError(CURAMMO->name, 0, 0, "loaded");
#endif
        return 0;
    }
    if (!CURAMMO)
        return 0;
    if (!g_Parse683bdc) {
        if (!_stricmp(word, "effects_table")) {
            g_Parse683bdc = 1;
            return 0;
        }
        if (!_stricmp(word, "frndlyTrcrID")) {
            id = FindObjDef(atoi(tokens->token[1]));
            if (id || (id = FindObjDefName(CURAMMO->name)) != -1) {
                CURAMMO->sound1 = id;
                return 0;
            }
            AmmoError(word, tokens->token[1], 0, "couldn't find ammodef frndlyTrcrID");
            return 0;
        }
        if (!_stricmp(word, "foeTrcrID")) {
            id = FindObjDef(atoi(tokens->token[1]));
            if (id || (id = FindObjDefName(CURAMMO->name)) != -1) {
                CURAMMO->sound2 = id;
                return 0;
            }
            AmmoError(word, tokens->token[1], 0, "couldn't find ammodef type_id");
            return 0;
        }
        if (!_stricmp(word, "velocity")) {
            CURAMMO->unknown04 = atoi(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(word, "tracerRate")) {
            CURAMMO->unknownca = atoi(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(word, "MF_Light")) {
            CURAMMO->unknown30 = 1;
            CURAMMO->unknown34 = atoi(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(word, "bullet_radius")) {
            CURAMMO->unknown24 = (int)(atof(tokens->token[1]) * 65536.0);
            return 0;
        }
        if (!_stricmp(word, "max_age")) {
            CURAMMO->unknown08 = (int)(atof(tokens->token[1]) * 62.0);
            return 0;
        }
        if (!_stricmp(word, "arm_age")) {
            CURAMMO->unknown0c = (int)(atof(tokens->token[1]) * 62.0);
            return 0;
        }
        if (!_stricmp(word, "bullet_mass")) {
            CURAMMO->unknown20 = (int)(atof(tokens->token[1]) * 65536.0);
            return 0;
        }
        if (!_stricmp(word, "ai_launch")) {
            CURAMMO->unknown50 = (DFINT)FindSoundSet(tokens->token[1], g_SoundBank);
            return 0;
        }
        if (!_stricmp(word, "ai_launcheffect")) {
            CURAMMO->unknown54 = FindParticle(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(word, "kz_sound")) {
            CURAMMO->unknown5c = (DFINT)FindSoundSet(tokens->token[1], g_SoundBank);
            return 0;
        }
        if (!_stricmp(word, "secondary_anim")) {
            CURAMMO->unknownc8 = atoi(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(word, "kz_physics")) {
            CURAMMO->unknownc9 = atoi(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(word, "recoil")) {
            CURAMMO->unknowncb = atoi(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(word, "secondary_effect")) {
            CURAMMO->unknown58 = FindParticle(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(word, "impact_damage")) {
            CURAMMO->unknown28 = atoi(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(word, "impact_AI_damage")) {
            CURAMMO->unknown2c = atoi(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(word, "heat_det_range")) {
            CURAMMO->unknown74 = (short)((int)(atof(tokens->token[1]) * 65536.0) >> 16);
            return 0;
        }
        if (!_stricmp(word, "radar_det_range")) {
            CURAMMO->unknown76 = (short)((int)(atof(tokens->token[1]) * 65536.0) >> 16);
            return 0;
        }
        if (!_stricmp(word, "drag")) {
            CURAMMO->unknown1c = (int)(atof(tokens->token[1]) * 65536.0);
            return 0;
        }
        if (!_stricmp(word, "error")) {
            CURAMMO->unknown18 = (int)(atof(tokens->token[1]) * 65536.0);
            return 0;
        }
        if (!_stricmp(word, "kztype")) {
            for (i = 0; i < 8; i++)
                if (!_stricmp(tokens->token[1], g_KillZoneTypes[i].name))
                    break;
            if (i > 0 && i < 8) {
                CURAMMO->unknown38 = i;
                return 0;
            }
            AmmoError(CURAMMO->name, word, tokens->token[1], "bad kill zone type");
            return 0;
        }
        if (!_stricmp(word, "kz_minradius")) {
            CURAMMO->unknown44 = (int)(atof(tokens->token[1]) * 65536.0);
            return 0;
        }
        if (!_stricmp(word, "kz_maxradius")) {
            CURAMMO->unknown48 = (int)(atof(tokens->token[1]) * 65536.0);
            return 0;
        }
        if (!_stricmp(word, "kz_pieslice")) {
            CURAMMO->unknown4c = atoi(tokens->token[1]) / 2 * 0xb60b60;
            return 0;
        }
        if (!_stricmp(word, "kz_damage")) {
            CURAMMO->unknown3a = atoi(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(word, "kz_AI_damage")) {
            CURAMMO->unknown3c = atoi(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(word, "spread_count")) {
            CURAMMO->unknown40 = atoi(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(word, "turnrate_maxpit")) {
            CURAMMO->unknown60 = (int)((float)atof(tokens->token[1]) * 192426.84375f);
            return 0;
        }
        if (!_stricmp(word, "turnrate_maxyaw")) {
            CURAMMO->unknown64 = (int)((float)atof(tokens->token[1]) * 192426.84375f);
            return 0;
        }
        if (!_stricmp(word, "boresight_maxang")) {
            CURAMMO->unknown68 = (int)((float)atof(tokens->token[1]) * 11930464.0f);
            return 0;
        }
        if (!_stricmp(word, "climb_angle")) {
            CURAMMO->unknown6c = (int)((float)atof(tokens->token[1]) * 11930464.0f);
            return 0;
        }
        if (!_stricmp(word, "climb_time")) {
            CURAMMO->unknown70 = (int)((float)atof(tokens->token[1]) * 62.0f);
            return 0;
        }
        if (!_stricmp(word, "scorch_id")) {
            CURAMMO->unknown84 = atoi(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(word, "scar_type")) {
            CURAMMO->unknown86 = atoi(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(word, "light_move")) {
            CURAMMO->unknown88 = (int)(atof(tokens->token[1]) * 65536.0);
            a = atoi(tokens->token[2]);
            b = atoi(tokens->token[3]);
            c = atoi(tokens->token[4]);
            CURAMMO->unknown8c = (a * 0x100 + b) * 0x100 + c;
            return 0;
        }
        if (!_stricmp(word, "light_impact")) {
            CURAMMO->unknown94 = (int)(atof(tokens->token[1]) * 65536.0);
            a = atoi(tokens->token[2]);
            b = atoi(tokens->token[3]);
            c = atoi(tokens->token[4]);
            CURAMMO->unknown90 = (a * 0x100 + b) * 0x100 + c;
            CURAMMO->unknown98 = (int)(atof(tokens->token[5]) * 62.0);
            if (!CURAMMO->unknown98)
                CURAMMO->unknown98 = 10;
            return 0;
        }
        if (!_stricmp(word, "flag")) {
            for (i = 0; i < 27; i++)
                if (!_stricmp(tokens->token[1], g_AmmoFlags[i].name)) {
                    CURAMMO->unknown00 |= g_AmmoFlags[i].value;
                    if (i < 27)
                        return 0;
                    break;
                }
            AmmoError(CURAMMO->name, word, tokens->token[1], "unrecognized flag");
            return 0;
        }
        AmmoError(CURAMMO->name, word, 0, "unrecognized token");
        return 0;
    }
    if (tokens->count < 4) {
        AmmoError("effects_table", 0, 0, "wrong number of columns");
        return 0;
    }
    for (i = 1; i < 24; i++) {
        if (!_stricmp(g_ImpactKinds[i].name, tokens->token[0])) {
            if (g_ParsedEffects[i].type) {
                AmmoError("effects_table", tokens->token[0], 0, "redefining the effect");
                return 0;
            }
            g_NumParsedEffects++;
            g_ParsedEffects[i].type = g_ImpactKinds[i].kind;
            break;
        }
    }
    if (i >= 24) {
        AmmoError("effects_table", tokens->token[0], 0, "unknown effect tag");
        return 0;
    }
    id = 0;
    if (_stricmp(tokens->token[1], "none")) {
        id = FindParticle(tokens->token[1]);
        if (!id)
            AmmoError("effects_table", tokens->token[1], 0, "unknown particle id");
    }
    g_ParsedEffects[i].sound = id;
    id = 0;
    if (_stricmp(tokens->token[2], "none"))
        id = (DFINT)FindSoundSet(tokens->token[2], g_SoundBank);
    g_ParsedEffects[i].particle = (PARTDEF *)id;
    atoi(tokens->token[3]);
    g_ParsedEffects[i].unknown0c = 0;
    return 0;
}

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
