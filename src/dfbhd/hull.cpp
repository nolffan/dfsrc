// hull.cpp -- the hull types of the models ("HULL", ...), the sounds that
// the objects play again and again, and the hulls. Reconstructed for
// dfsrc from dfbhd.exe (0x4f37f0..0x4f43e0). The name of the file is ours.

#include <stdlib.h>
#include <string.h>
#include "object.h"
#include "render1.h"

extern "C" {
void PlaySoundDelayed(SOUNDFILE *sound, VECTOR *pos, OBJECT *src); // 0x4be660 (dbf.cpp)
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
int ClipSphere(void *view, VECTOR *p, int r);                // 0x4187e0 (chardefs.cpp)
void TranslationMatrix(MATRIX *m, int x, int y, int z);      // 0x55ea30 (fixmath.cpp)
void PlaceMatrixEx(MATRIX *m, PLACE *place, int scale);      // 0x55f260
void MulMatrix(MATRIX *a, MATRIX *b, MATRIX *out);           // 0x55ea70
void FMatrixFrom(struct FMATRIX *m, MATRIX *from);           // 0x55d400 (fixmath.cpp)
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
}

struct FMATRIX {
    float m[16];
};
// The model of the renderer (world.h's GMODEL).
struct GMODEL {
    char unknown00[0x10];
    int numparts;                               // +0x10
    char unknown14[0x50 - 0x14];
    int flags;                                  // +0x50
};
extern FMATRIX g_DrawMatrices[50];                           // 0x96d208 (effects.cpp)

// The camera of the renderer (client.h's VIEW, 0x715930).
struct HULLVIEW {
    int unknown00;
    VECTOR pos;                                 // +0x04
    char unknown10[0xbc - 0x10];
    MATRIX matrix;                              // +0xbc
    char unknownfc[0x190 - 0xfc];
    int scale;                                  // +0x190
};
extern "C" HULLVIEW g_Camera;                                // 0x715930

// The initialiser 0x4f37f0 is only `ret` (a class with an empty
// constructor; not known yet).
struct HULLUNKNOWN {
    int unknown00;
    HULLUNKNOWN() {}
};
HULLUNKNOWN g_HullUnknown;                                   // (0x4f37f0)

extern int g_Snd_IMP_DEBSML_WATER;                           // 0xa02070 (dbf.cpp)
extern int g_Snd_IMP_DEBSML_LAND;                            // 0xa02074 (dbf.cpp)
extern int g_Snd_IMP_DEBMED_WATER;                           // 0xa02078 (dbf.cpp)
extern int g_Snd_IMP_DEBMED_LAND;                            // 0xa0207c (dbf.cpp)
extern void *g_a02080;                                       // 0xa02080, IMP_DEBLRG_WATER (dbf.cpp)
extern int g_Snd_IMP_DEBLRG_LAND;                            // 0xa02084 (dbf.cpp)
extern int g_e91e2c;                                         // 0xe91e2c (ptlfiles.cpp)
extern int g_Effect_LargeSplash;                             // 0xe91e30 (ptlfiles.cpp)
extern int g_Effect_SmlSplash;                               // 0xe91e4c (ptlfiles.cpp)
extern int g_Effect_VexpS;                                   // 0xe91e50 (ptlfiles.cpp)
extern int g_Effect_VexpM;                                   // 0xe91e54 (ptlfiles.cpp)
extern int g_Effect_VexpL;                                   // 0xe91e58 (ptlfiles.cpp)
extern int g_Effect_VexpSL;                                  // 0xe91e5c (ptlfiles.cpp)
extern int g_Effect_BurnScar;                                // 0xe91e60 (ptlfiles.cpp)
extern int g_Effect_DustBounce;                              // 0xe91e64 (ptlfiles.cpp)
extern int g_Effect_DustBounceS;                             // 0xe91e68 (ptlfiles.cpp)
extern int g_Effect_DustBounceF;                             // 0xe91e6c (ptlfiles.cpp)
extern int g_Effect_PDust_S;                                 // 0xe91e84 (ptlfiles.cpp)
extern int g_Effect_PDust_M;                                 // 0xe91e88 (ptlfiles.cpp)

// The types of the hulls (the debris of the destroyed objects), by their
// names in the .def files; the last one is empty.
HULLTYPE g_HullTypes[13] = {                                 // 0x64ae78
    { "HULL", 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1, 0.0f, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { "WHEEL", 0.3f, 0.0f, 3.5f, 14.0f, 0.5f, 0x30, 0.45f, &g_Effect_VexpM, 0, &g_Effect_DustBounceF, &g_Snd_IMP_DEBMED_LAND, &g_Effect_SmlSplash, &g_Snd_IMP_DEBMED_WATER, &g_Effect_BurnScar, 0, 1 },
    { "CHUNK_S", 0.5f, 0.75f, 2.5f, 16.0f, 1.0f, 0xc, 0.35f, &g_Effect_VexpS, 0, &g_Effect_DustBounceS, &g_Snd_IMP_DEBSML_LAND, &g_Effect_SmlSplash, &g_Snd_IMP_DEBSML_WATER, 0, 0, 0 },
    { "CHUNK_M", 0.4f, 0.5f, 1.5f, 4.0f, 1.0f, 6, 0.25f, &g_Effect_VexpM, 0, &g_Effect_DustBounceS, &g_Snd_IMP_DEBMED_LAND, &g_e91e2c, &g_Snd_IMP_DEBMED_WATER, 0, 0, 0 },
    { "CHUNK_L", 0.15f, 0.25f, 0.5f, 1.5f, 1.0f, 1, 0.1f, &g_Effect_VexpL, 0, &g_Effect_DustBounceF, &g_Snd_IMP_DEBLRG_LAND, &g_Effect_LargeSplash, (int *)&g_a02080, 0, 0, 1 },
    { "ROCK_S", 0.2f, 0.5f, 1.5f, 4.0f, 1.0f, 0xc, 0.2f, &g_Effect_PDust_S, 0, &g_Effect_DustBounce, &g_Snd_IMP_DEBSML_LAND, &g_Effect_SmlSplash, &g_Snd_IMP_DEBSML_WATER, 0, 0, 0 },
    { "ROCK_M", 0.1f, 0.25f, 1.5f, 3.0f, 1.0f, 6, 0.15f, &g_Effect_PDust_M, 0, &g_Effect_DustBounce, &g_Snd_IMP_DEBMED_LAND, &g_e91e2c, &g_Snd_IMP_DEBMED_WATER, 0, 0, 0 },
    { "ROCK_L", 0.05f, 0.1f, 0.5f, 1.5f, 1.0f, 2, 0.1f, 0, 0, &g_Effect_DustBounce, &g_Snd_IMP_DEBLRG_LAND, &g_Effect_LargeSplash, (int *)&g_a02080, 0, 0, 1 },
    { "CHUNKNP_S", 0.5f, 0.75f, 2.5f, 16.0f, 1.0f, 0xc, 0.35f, 0, 0, &g_Effect_DustBounceS, &g_Snd_IMP_DEBSML_LAND, &g_Effect_SmlSplash, &g_Snd_IMP_DEBSML_WATER, 0, 0, 0 },
    { "CHUNKNP_M", 0.4f, 0.5f, 1.5f, 4.0f, 1.0f, 6, 0.25f, 0, 0, &g_Effect_DustBounceS, &g_Snd_IMP_DEBMED_LAND, &g_e91e2c, &g_Snd_IMP_DEBMED_WATER, 0, 0, 0 },
    { "CHUNKNP_L", 0.15f, 0.25f, 0.5f, 1.5f, 1.0f, 1, 0.1f, 0, 0, &g_Effect_DustBounceS, &g_Snd_IMP_DEBLRG_LAND, &g_Effect_LargeSplash, (int *)&g_a02080, 0, 0, 1 },
    { "CHUNKSF_M", 0.4f, 0.5f, 1.5f, 4.0f, 1.0f, 6, 0.25f, &g_Effect_VexpSL, 0, &g_Effect_DustBounceS, &g_Snd_IMP_DEBMED_LAND, &g_e91e2c, &g_Snd_IMP_DEBMED_WATER, 0, 0, 0 },
    { "", 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0.0f, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};
HULLSOUND g_HullSounds[128];                                 // 0xb5bf00
int g_NextHull;                                              // 0xb5c900
HULL g_Hulls[128];                                           // 0xb5c908

// 0x4f3800
int FindHullType(char *name)
{
    HULLTYPE *t = g_HullTypes;
    int i;

    for (i = 0; t->name[0]; i++, t++) {
        if (!_stricmp(name, t->name))
            return i;
    }
    return 0;
}

// 0x4f3840
HULLTYPE *GetHullType(int i)
{
    return &g_HullTypes[i];
}

// 0x4f3860
void AddHullSound(int min, int max, SOUNDFILE *sound, OBJECT *owner)
{
    HULLSOUND *s = g_HullSounds;
    int i;

    for (i = 0; i < 128; s++, i++) {
        if (!s->owner) {
            s->owner = owner;
            s->sound = sound;
            s->min = min;
            s->time = rand() % 62;
            if (max <= 0)
                max = 1;
            s->max = max;
            return;
        }
    }
}

// 0x4f38c0
void RemoveHullSounds(OBJECT *owner)
{
    HULLSOUND *s = g_HullSounds;
    int i;

    for (i = 0; i < 128; i++, s++) {
        if (s->owner == owner)
            s->Clear();
    }
}

// 0x4f3900
void RemoveHullSound(OBJECT *owner, SOUNDFILE *sound)
{
    HULLSOUND *s = g_HullSounds;
    int i;

    for (i = 0; i < 128; i++, s++) {
        if (s->owner == owner && s->sound == sound)
            s->Clear();
    }
}

// 0x4f3940 (not inlined into UpdateHulls).
#pragma auto_inline(off)
void UpdateHullSounds(void)
{
    HULLSOUND *s = g_HullSounds;
    int i;

    for (i = 0; i < 128; i++, s++) {
        if (s->owner && s->sound && --s->time <= 0) {
            int n, t;
            PlaySoundDelayed(s->sound, &s->owner->pos, s->owner);
            t = s->min;
            n = s->max - t;
            if (n > 0)
                t = rand() % n + s->min;
            s->time = t * 62;
        }
    }
}

#pragma auto_inline(on)

// 0x4f39b0
void ResetHulls(void)
{
    g_NextHull = 0;
    memset(g_Hulls, 0, sizeof(g_Hulls));
    memset(g_HullSounds, 0, sizeof(g_HullSounds));
}

// 0x4f39e0
HULL *NewHull(void)
{
    HULL *h = &g_Hulls[g_NextHull];

    if (++g_NextHull >= 128)
        g_NextHull = 0;
    memset(h, 0, sizeof(*h));
    h->unknown88 = 1.0f;
    return h;
}

// A hull in the view (0x18 bytes).
struct HULLDRAW {
    HULL *hull;                                 // +0x00
    int scale;                                  // +0x04, of the view
    int clip;                                   // +0x08
    short x;                                    // +0x0c
    short y;                                    // +0x0e
    int z;                                      // +0x10
    int unknown14;
};
int g_NumHullDraws;                                          // 0xb5bef8
HULLDRAW g_HullDraws[128];                                   // 0xb62308

// 0x4f3a30: the hulls that are near the camera and in the view.
void FindHulls(void)
{
    VECTOR cam = g_Camera.pos;
    int margin = g_Sky.fogdist;
    VECTOR p;
    HULL *h = g_Hulls;
    int i, clip;

    g_NumHullDraws = 0;
    for (i = 0; i < 128; i++, h++) {
        if (!h->model)
            continue;
        if (abs(h->place.pos.x - cam.x) > h->radius + margin)
            continue;
        if (abs(h->place.pos.y - cam.y) > h->radius + margin)
            continue;
        TransformPoint(&g_Camera.matrix, &h->place.pos, &p);
        if (abs(p.x) >= h->radius + margin)
            continue;
        clip = ClipSphere(&g_Camera, &p, h->radius);
        if (clip == 1)
            continue;
        g_HullDraws[g_NumHullDraws].hull = h;
        g_HullDraws[g_NumHullDraws].scale = g_Camera.scale;
        g_HullDraws[g_NumHullDraws].clip = clip;
        g_HullDraws[g_NumHullDraws].x = p.x >> 16;
        g_HullDraws[g_NumHullDraws].y = p.y >> 16;
        g_HullDraws[g_NumHullDraws].z = p.z;
        g_NumHullDraws++;
    }
}

// 0x4f3b60: a hull with the model of its level; the hidden parts get a
// matrix of zero scale. With hidden parts the place is that of the first
// part that is drawn.
void DrawHull(HULLDRAW *d, int lod)
{
    HULL *h = d->hull;
    GMODEL *g;
    MESHPART *p;
    MATRIX trans, place, m;
    FMATRIX fm;
    int i, part;

    if (!h || !h->model)
        return;
    g = h->model->lods[lod];
    if (!g)
        return;
    if (h->hidden) {
        part = 0;
        for (i = 0; i < g->numparts; i++) {
            if (!(h->hidden & (1 << i))) {
                part = i;
                break;
            }
        }
        p = &h->model->mesh->parts[part];
        TranslationMatrix(&trans, -p->center.x, -p->center.y, -p->center.z);
        PlaceMatrixEx(&place, &h->place, (int)(h->unknown88 * 65536.0f));
        MulMatrix(&place, &trans, &m);
        FMatrixFrom(&fm, &m);
    } else {
        PlaceMatrixEx(&place, &h->place, (int)(h->unknown88 * 65536.0f));
        FMatrixFrom(&fm, &place);
    }
    for (i = 0; i < g->numparts; i++)
        g_DrawMatrices[i] = fm;
    for (i = 0; i < g->numparts; i++) {
        if (h->hidden & (1 << i))
            *(int *)&g_DrawMatrices[i].m[15] = 0;
    }
    if (g->flags & 1)
        DrawModels2((int)g, (int)g_DrawMatrices);
    else
        DrawModels((int)g, (int)g_DrawMatrices);
}

extern int g_Unknown9f20b8;                                  // 0x9f20b8, a detail setting

// The level of detail of a model at a distance.
static inline int HullLod(HULLMODEL *m, int dist)
{
    if (dist > m->lod[0] || m->numlods == 1)
        return 0;
    if (dist > m->lod[1] && m->numlods >= 2)
        return 1;
    if (dist > m->lod[2] && m->numlods >= 3)
        return 2;
    return 3;
}

// 0x4f3cf0: the hulls of the view, each with its own draw function or
// DrawHull.
void DrawHulls(void)
{
    float scale = g_Unknown9f20b8 * 0.33f + 0.34f;
    HULLDRAW *d = g_HullDraws;
    HULL *h;
    HULLMODEL *m;
    int i, dist, lod;

    ClearCtrlRegs();
    for (i = 0; i < g_NumHullDraws; i++, d++) {
        h = d->hull;
        if (!h)
            continue;
        m = h->model;
        if (!m)
            continue;
        dist = (int)(d->scale * scale);
        if (dist <= 0xc000)
            continue;
        lod = HullLod(m, dist);
        if (lod > m->numlods)
            lod = m->numlods > 0 ? m->numlods - 1 : 0;
        if (h->draw)
            h->draw(d, lod);
        else
            DrawHull(d, lod);
    }
}

// 0x4f3dd0
void UpdateHulls(void)
{
    HULL *h = g_Hulls;
    int i;

    for (i = 0; i < 128; i++, h++) {
        if (h->model && h->update)
            h->update(h);
    }
    UpdateHullSounds();
}

// 0x4f3e10: a random value between min and max (in degrees? 11930464 is
// 2^32 / 360).
int RandomRange(float min, float max)
{
    int lo = (int)(min * 11930464.0f);
    int v = (int)((int)(max * 11930464.0f) * ((rand() % 100) * 0.01f));

    if (v < lo)
        v = lo;
    return v;
}

// 0x4f3e60: a new hull that flies and turns (a part that a blast throws
// away?).
void AddHull(HULLMODEL *model, int kind, VECTOR *vel, PLACE *place)
{
    HULL *h = NewHull();

    h->model = model;
    h->radius = model->radius;
    h->kind = kind;
    h->update = HullUpdate;
    h->draw = HullDraw;
    h->place = *place;
    PlaceMatrix(&h->matrix, &h->place);
    h->unknown88 = 1.0f;
    h->unknown75 = 0;
    h->vel.x = vel->x;
    h->vel.y = vel->y;
    h->vel.z = vel->z;
    h->spin[0] = RandomRange(1.5f, 3.0f);
    h->spin[1] = RandomRange(1.5f, 3.0f);
    h->spin[2] = RandomRange(1.5f, 3.0f);
}

extern "C" {
void RotateMatrix(MATRIX *m, int yaw, int pitch, int roll);   // 0x55fe00
int GroundHeight(int x, int y);                              // 0x5409a0
void SpawnEffect(int a, int b, VECTOR *pos, int effect);     // 0x55c0e0
void MapCrater(int x, int y, int n);                         // 0x5432e0
}
extern int g_Frame;                                          // 0x9f374c

// 0x4f3fb0: the hull falls and turns; it bounces on the ground until it
// has no bounces, then it stops (or is removed); in the water it sinks
// and is removed. A retail bug: the height of the ground is that at
// (x, x), not at (x, y). near: registers only (the size is retail's
// with m[7] changed before vel.z): eax and ecx swapped in the first add,
// and the registers of the loads before MapCrater and at the end. Tried
// in wave 2: pos for the place in the copies, pos->y and pos->z at the
// end and in the MapCrater call.
void HullUpdate(HULL *h)
{
    VECTOR *pos;
    int ground;

    h->matrix.m[3] += h->vel.x;
    h->matrix.m[7] += h->vel.y;
    h->vel.z -= 0x14e;
    h->matrix.m[11] += h->vel.z;
    h->place.angle.x += h->spin[0];
    h->place.angle.y += h->spin[1];
    h->place.pos.x = h->matrix.m[3];
    h->place.pos.z = h->matrix.m[11];
    h->place.pos.y = h->matrix.m[7];
    pos = &h->place.pos;
    RotateMatrix(&h->matrix, h->spin[0], h->spin[1], h->spin[2]);
    ground = GroundHeight(h->matrix.m[3], h->matrix.m[3]) + 0x666;
    if (h->place.pos.z < g_Sky.water) {
        if (h->place.pos.z - h->vel.z > g_Sky.water && h->waterEffect)
            SpawnEffect(0, 0, pos, h->waterEffect);
        if (h->matrix.m[11] < ground) {
            h->place.pos.z = ground;
            memset(h, 0, sizeof(*h));
        }
    } else {
        if (h->place.pos.z < ground) {
            if (h->unknown75) {
                if ((h->bounceEffect | h->bounceEffect2)
                    && (float)h->unknown75 / h->unknown76 > 0.85f) {
                    if (h->bounceEffect)
                        SpawnEffect(0, 0, pos, h->bounceEffect);
                    if (h->bounceEffect2)
                        SpawnEffect(0, 0, pos, h->bounceEffect2);
                }
                h->spin[0] = (unsigned int)h->spin[0] >> 1;
                h->unknown75--;
                h->spin[1] = (unsigned int)h->spin[1] >> 1;
                h->vel.x = (int)(h->vel.x * 0.95f);
                h->vel.y = (int)(h->vel.y * 0.95f);
                h->vel.z += -0x9cccc;
                h->place.pos.z = ground;
            } else {
                h->place.pos.z = ground + 0x8000;
                MapCrater(pos->x, h->place.pos.y, 7);
                if (h->groundEffect)
                    SpawnEffect(0, 0, pos, h->groundEffect);
                if (!(h->unknown77 & 1)) {
                    memset(h, 0, sizeof(*h));
                } else {
                    h->spin[0] = 0;
                    h->spin[1] = 0;
                    h->vel.x = 0;
                    h->vel.y = 0;
                    h->vel.z = 0;
                    h->place.pos.z = ground;
                    h->update = 0;
                }
            }
        } else if (h->airEffect) {
            SpawnEffect(0, 0, pos, h->airEffect);
        }
        if ((g_Frame & 1) && h->trailEffect)
            SpawnEffect(0, 0, pos, h->trailEffect);
    }
    h->matrix.m[3] = pos->x;
    h->matrix.m[7] = h->place.pos.y;
    h->matrix.m[11] = h->place.pos.z;
}

// 0x4f41e0: the draw of a hull of AddHull: only the part `kind` is
// drawn, at its own centre.
void HullDraw(HULLDRAW *d, int lod)
{
    HULL *h = d->hull;
    GMODEL *g;
    MESHPART *p;
    MATRIX trans, m;
    FMATRIX fm;
    int i;

    if (!h || !h->model)
        return;
    g = h->model->lods[lod];
    if (!g)
        return;
    if (h->kind) {
        p = &h->model->mesh->parts[h->kind];
        TranslationMatrix(&trans, -p->center.x, -p->center.y, -p->center.z);
        MulMatrix(&h->matrix, &trans, &m);
        FMatrixFrom(&fm, &m);
    } else {
        FMatrixFrom(&fm, &h->matrix);
    }
    for (i = 0; i < g->numparts; i++) {
        g_DrawMatrices[i] = fm;
        if (i != h->kind)
            *(int *)&g_DrawMatrices[i].m[15] = 0;
    }
    if (g->flags & 1)
        DrawModels2((int)g, (int)g_DrawMatrices);
    else
        DrawModels((int)g, (int)g_DrawMatrices);
}

#define OBJMATRIX(obj) ((MATRIX *)((char *)(obj) + 0x88))

// 0x4f42f0: the point of the model (the one numbered n of those with
// the name) in the world, from the matrix of the object (made again
// unless the flag 0x80000 is set); 0 when there is none.
int ModelPoint(OBJECT *obj, MODEL *model, char *name, VECTOR *out, int n)
{
    USERPOINT *p = model->points;
    int i;

    for (i = 0; i < model->numpoints; i++, p++) {
        if (!_stricmp(p->name, name)) {
            if (!n) {
                if (!(obj->flags & 0x80000)) {
                    if (obj->unknown12c)
                        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
                    else if (obj->def && obj->def->unknown184)
                        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
                    else
                        PlaceMatrix(OBJMATRIX(obj), &obj->place);
                }
                out->x = p->pos.x;
                out->y = p->pos.y;
                out->z = p->pos.z;
                TransformPoint(OBJMATRIX(obj), out, out);
                return 1;
            }
            n--;
        }
    }
    return 0;
}
