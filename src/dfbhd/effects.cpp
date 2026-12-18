// effects.cpp -- the matrices of the parts of the models of the objects
// and the functions that draw them: a table of the object types (by the
// 4-letter tag of the map, the table of itemdefs.cpp first) with the draw
// function, a function before it and the matrix function of each type.
// Reconstructed for dfsrc from dfbhd.exe (0x48ca40..0x48e1c0). The name of
// the file is ours (the map's "effects.cpp" row); its first three rows
// (0x48c6b0..0x48ca40) use the powerups and are in powerup.cpp.

#include <string.h>
#include "game.h"
#include "objtype.h"
#include "world.h"
#include "trace.h"

extern "C" {
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void PlaceMatrixEx(MATRIX *m, PLACE *place, int a);          // 0x55f260
void PlaceMatrix2(MATRIX *m, PLACE *place);                  // 0x55f600
void MulMatrix(MATRIX *a, MATRIX *b, MATRIX *out);           // 0x55ea70
void TranslationMatrix(MATRIX *m, int x, int y, int z);        // 0x55ea30
void FPlaceMatrix(FMATRIX *m, PLACE *place);                 // 0x55db60
void FPlaceMatrixEx(FMATRIX *m, PLACE *place, int a);        // 0x55dcd0
void FPlaceMatrix2(FMATRIX *m, PLACE *place);                // 0x55de40
void FMatrixFrom(FMATRIX *m, MATRIX *from);                  // 0x55d400
void DrawModels(GMODEL *model, FMATRIX *m);              // 0x4ffb20
void DrawModels2(GMODEL *model, FMATRIX *m);             // 0x4ffba0
FMATRIX *AnimateParts(GMODEL *model, FMATRIX *m, int a);     // 0x4fd850
void ObjectLight(OBJECT *obj);                               // 0x4679b0
int BoneAnim(int anim, FMATRIX *m, GMODEL *model);           // 0x413a40 (animmap.c)
void FIdentity(FMATRIX *m);                                  // 0x55d650
FMATRIX *FMulMatrix(FMATRIX *a, FMATRIX *b);                 // 0x55d780
int BoneAnim2(int anim, FMATRIX *m, MODEL *model);           // 0x413ca0 (animmap.c)
void MatrixFromF(MATRIX *m, FMATRIX *from);                  // 0x55d4e0
void BoneMatrices(FMATRIX *m, OBJECT *obj, int a, int b, int c); // 0x484150 (bms.cpp)
void Nop5382e0(void);                                        // 0x5382e0
int Nop44dbe0(void);                                         // 0x44dbe0

void DrawGeneric(GMODEL *model, int unused, OBJECT *obj);      // 0x48d060
MATRIX *GenericMatrices(MODEL *model, OBJECT *obj);          // 0x48cef0
void DrawBuilding(GMODEL *model, int unused, OBJECT *obj);     // 0x48caf0
void DrawWeapon(GMODEL *model, int unused, OBJECT *obj);       // 0x48cd90
void DrawOrg(GMODEL *model, int unused, OBJECT *obj, int lod);
int CinemaCameraOn(void);                                    // 0x4ef0b0 (cinema.cpp)
void SelectInstTargets(int index);                           // 0x4f6a80 (grm.cpp)
void ClearModelTargets(void);                                // 0x4f6ae0 (grm.cpp)
void BeforeOrg(OBJECT *obj);                                 // 0x48de10
MATRIX *OrgMatrices(MODEL *model, OBJECT *obj);              // 0x48dc90
void DrawPlain(GMODEL *model, int unused, OBJECT *obj);        // 0x48d190
void DrawDoor(GMODEL *model, int unused, OBJECT *obj);         // 0x48d7d0
MATRIX *DoorMatrices(MODEL *model, OBJECT *obj);             // 0x48d920
void DrawTree(GMODEL *model, int unused, OBJECT *obj);         // 0x48d2b0
MATRIX *TreeMatrices(MODEL *model, OBJECT *obj);             // 0x48d210
void DrawBfst(GMODEL *model, int unused, OBJECT *obj);         // 0x48dd00
MATRIX *BfstMatrices(MODEL *model, OBJECT *obj);             // 0x48dbb0
void DrawEwep(GMODEL *model, int unused, OBJECT *obj);         // 0x4d3dd0
void BeforeEwep(GMODEL *model, int unused, OBJECT *obj);       // 0x4d4550
void TracerSound(GMODEL *model, int unused, OBJECT *obj);       // 0x494290
void DrawLndm(GMODEL *model, int unused, OBJECT *obj);         // 0x4d4cd0

MATRIX *PartMatrices(MODEL *model, OBJECT *obj);
MATRIX *TurretMatrices(MODEL *model, OBJECT *obj);
void GetModelFns(int tag, MODELDRAWFN *draw, MODELDRAWFN *before);
MODELMATRIXFN2 GetMatrixFn(int tag);
void InitBfstMatrix(void);
void InitOrgMatrix(void);
int FindRenderItemAxis(VECTOR *p, int *strength, VECTOR *dir); // 0x526550 (render.cpp)
void VecToD3D(struct FVEC3 *out, VECTOR *v);                 // 0x55d5d0 (fixmath.cpp: a D3DVECTOR)
void FTranslation(FMATRIX *m, float x, float y, float z);    // 0x55d680 (fixmath.cpp)
void FRotationX(FMATRIX *m, float a);                        // 0x55d6c0 (fixmath.cpp)
void FRotationY(FMATRIX *m, float a);                        // 0x55d700 (fixmath.cpp)
void FRotationZ(FMATRIX *m, float a);                        // 0x55d740 (fixmath.cpp)
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0
}
extern int g_Frame;                                          // 0x9f374c

extern OBJECT *g_SpeechObj2;                                 // 0x9dadd0 (script.cpp)
#define g_9dadd0 g_SpeechObj2
extern "C" unsigned int g_Ticks60a924;                       // 0x60a924 (_text, mixer.asm)
extern int g_CtrlRegs[256];                                  // 0xb5baf4 (lod.cpp)
#define g_b5bb24 (g_CtrlRegs[12])                            // 0xb5bb24
#define g_b5bb28 (g_CtrlRegs[13])                            // 0xb5bb28
#define g_b5bb2c (*(unsigned int *)&g_CtrlRegs[14])          // 0xb5bb2c
// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_Time7c72d0 (*(unsigned int *)((char *)&g_Clock + 0x18)) // 0x7c72d0
extern DOOR g_Doors[];                                       // 0x87a7d8
#define g_DoorAnim (&g_CtrlRegs[15])                         // 0xb5bb30
#include "camera.h"                                     // g_CamMode .. g_CamHeight
extern int g_Multiplayer;                                    // 0x9f2188
extern PLAYERSTATE g_PlayerState;                            // 0x96c290 (player.cpp)
extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8
extern int g_7f569c;                                         // 0x7f569c (dlgitems.cpp)
#define g_be8b74 (*(int *)((char *)&g_AnimRegs + 0x4))       // 0xbe8b74
#define g_b5bb20 (g_CtrlRegs[11])                            // 0xb5bb20
extern "C" struct MAPHEADER g_MapHeader;                     // 0x715698
#define g_Unknown715720 (*(int *)((char *)&g_MapHeader + 0x88)) // 0x715720
extern MODELFNS g_ItemModelFns[];                            // 0x63b190 (itemdefs.cpp)
extern int g_NumItemModelFns;                                // 0x63b4e4

// 0x63cf88: the functions of the models of the object types.
MODELFNS g_ModelFns[] = {
    { 'gnrc', DrawGeneric, (MODELDRAWFN)Nop5382e0, GenericMatrices },
    { 'bldg', DrawBuilding, (MODELDRAWFN)Nop5382e0, PartMatrices },
    { 'ewpn', DrawWeapon, (MODELDRAWFN)Nop5382e0, TurretMatrices },
    { 'gnrc', DrawGeneric, (MODELDRAWFN)Nop5382e0, GenericMatrices },
    { 'org0', (MODELDRAWFN)DrawOrg, (MODELDRAWFN)BeforeOrg, OrgMatrices },
    { 'pwp0', DrawPlain, (MODELDRAWFN)Nop5382e0, (MODELMATRIXFN2)Nop44dbe0 },
    { 'door', DrawDoor, (MODELDRAWFN)Nop5382e0, DoorMatrices },
    { 'tree', DrawTree, (MODELDRAWFN)Nop5382e0, TreeMatrices },
    { 'bone', (MODELDRAWFN)DrawOrg, (MODELDRAWFN)BeforeOrg, OrgMatrices },
    { 'bfst', DrawBfst, (MODELDRAWFN)BeforeOrg, BfstMatrices },
    { 'ewep', DrawEwep, BeforeEwep, GenericMatrices },
    { 'trcr', DrawGeneric, TracerSound, GenericMatrices },
    { 'lndm', DrawLndm, (MODELDRAWFN)Nop5382e0, GenericMatrices },
};
int g_NumModelFns = 13;                                      // 0x63d058

int g_HiddenParts;                                           // 0x96d1c0
MATRIX g_BfstMatrix;                                         // 0x96d1c8
FMATRIX g_DrawMatrices[50];                                  // 0x96d208
int g_MuzzleFrame;                                           // 0x96eb48
MATRIX g_OrgMatrix;                                          // 0x96de88
MATRIX g_PartMatrices[50];                                   // 0x96dec8

// 0x48ca40 ("bldg"): the matrices of the parts of a building: a part that
// is gone (OBJECT+0x108) is marked by m[15], the others are the matrix of
// the object.
MATRIX *PartMatrices(MODEL *model, OBJECT *obj)
{
    int i;

    if (!(obj->flags & 0x80000))
        PlaceMatrix(OBJMATRIX(obj), &obj->place);
    g_PartMatrices[0] = *OBJMATRIX(obj);
    g_PartMatrices[0].m[15] = 0;
    for (i = 1; i < FIELD(model, 0x48, int); i++) {
        g_PartMatrices[i] = *OBJMATRIX(obj);
        if (obj->partmask & (1 << i))
            g_PartMatrices[i].m[15] = 1;
        else
            g_PartMatrices[i] = g_PartMatrices[0];
    }
    return g_PartMatrices;
}

// 0x48caf0 ("bldg"): the draw of a building; the object can turn about
// the pivot of one of its parts (OBJECT+0x1db).
void DrawBuilding(GMODEL *model, int unused, OBJECT *obj)
{
    int *pivot;
    int i;
    MATRIX place;
    FMATRIX m;
    MATRIX t;
    MATRIX r;

    if (model->anim.rate && &model->anim) {
        g_AnimRegs[1] = g_Time7c72d0 / (unsigned int)model->anim.rate;
        g_AnimRegs[1] %= model->anim.frames;
    }
    if (obj->part) {
        pivot = (int *)(FIELD(obj->model->mesh, 0x4c, char *) + (unsigned char)obj->part * 0x80);
        TranslationMatrix(&t, -pivot[13], -pivot[14], -pivot[15]);
        if (obj->unknown12c)
            PlaceMatrixEx(&place, &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(&place, &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(&place, &obj->place);
        MulMatrix(&place, &t, &r);
        FMatrixFrom(&m, &r);
    } else
        FPlaceMatrix(&m, &obj->place);
    for (i = 0; i < model->numparts; i++)
        g_DrawMatrices[i] = m;
    for (i = 0; i < model->numparts; i++) {
        if ((obj->partmask | g_HiddenParts) & (1 << i))
            FIELD(&g_DrawMatrices[i].m[15], 0, int) = 0;
    }
    DrawModels(model, g_DrawMatrices);
    g_AnimRegs[1] = 0;
}

// 0x48cc90 ("ewpn"): the matrices of a gun on a vehicle: the parts 1 and
// 2 turn with the object at OBJECT+0x134 (its yaw, its pitch).
MATRIX *TurretMatrices(MODEL *model, OBJECT *obj)
{
    OBJECT *t;
    int *pivot;
    int i;
    MATRIX m;
    PLACE place;

    if (obj->unknown134 && ((OBJECT *)obj->unknown134)->attached != obj)
        obj->unknown134 = 0;
    PlaceMatrix(&g_PartMatrices[0], &obj->place);
    g_PartMatrices[0].m[15] = 0;
    t = (OBJECT *)obj->unknown134;
    if (t) {
        place.angle.x = t->yaw - obj->yaw;
        place.angle.y = t->spin + t->pitch;
        place.angle.z = 0;
        pivot = FIELD(model, 0x54, int *);
        place.pos.x = -pivot[3];
        place.pos.y = -pivot[4];
        place.pos.z = -pivot[5];
        PlaceMatrix2(&m, &place);
        MulMatrix(&g_PartMatrices[0], &m, &g_PartMatrices[1]);
        MulMatrix(&g_PartMatrices[0], &m, &g_PartMatrices[2]);
        return g_PartMatrices;
    }
    for (i = 1; i < FIELD(model, 0x48, int); i++)
        g_PartMatrices[i] = g_PartMatrices[0];
    return g_PartMatrices;
}

// 0x48cd90 ("ewpn"): the draw of a gun on a vehicle: the parts 1 and 2
// turn with the object at OBJECT+0x134; the flash of its fire (part 2)
// has three frames.
// Retail bug: the product is made with a matrix (r) that is not set.
void DrawWeapon(GMODEL *model, int unused, OBJECT *obj)
{
    OBJECT *t;
    float *pivot;
    PLACE place;
    FMATRIX m;
    FMATRIX r[2];

    if (obj->unknown134 && ((OBJECT *)obj->unknown134)->attached != obj)
        obj->unknown134 = 0;
    FPlaceMatrixEx(&g_DrawMatrices[0], &obj->place, obj->unknown12c);
    t = (OBJECT *)obj->unknown134;
    if (t) {
        place.angle.x = t->yaw - obj->yaw;
        place.angle.y = t->spin + t->pitch;
        place.angle.z = 0;
        pivot = FIELD(model, 0x1c, float *);
        place.pos.x = (int)(-pivot[3] * 65536.0);
        place.pos.y = (int)(-pivot[4] * 65536.0);
        place.pos.z = (int)(-pivot[5] * 65536.0);
        FPlaceMatrix2(&m, &place);
#ifdef DFSRC_MODERN
        // the turn of the gun in the matrix of the object (retail: a local
        // matrix that is not set, RETAIL_BUGS.md)
        g_DrawMatrices[1] = *FMulMatrix(&m, &g_DrawMatrices[0]);
#else
        g_DrawMatrices[1] = *FMulMatrix(&m, r);
#endif
    } else
        g_DrawMatrices[1] = g_DrawMatrices[0];
    g_DrawMatrices[2] = g_DrawMatrices[1];
    if (obj->unknown134 && (((OBJECT *)obj->unknown134)->flags & 0x800)) {
        if (++g_MuzzleFrame > 3)
            g_MuzzleFrame = 1;
    } else
        g_DrawMatrices[2].m[15] = 0.0f;
    g_AnimRegs[1] = g_MuzzleFrame;
    DrawModels(model, g_DrawMatrices);
    g_AnimRegs[1] = 0;
}

// 0x48cef0 ("gnrc" and others): the matrices of the parts: the matrix of
// the object, or the animation of its parts when its type has a function
// at OBJDEF+0x118.
MATRIX *GenericMatrices(MODEL *model, OBJECT *obj)
{
    GMODEL *gm;
    FMATRIX *fm;
    int i;

    gm = FIELD(obj->model, 0x90, GMODEL *);
    if (!(obj->flags & 0x80000)) {
        if (obj->unknown12c)
            PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(OBJMATRIX(obj), &obj->place);
    }
    FMatrixFrom(&g_DrawMatrices[0], OBJMATRIX(obj));
    if (obj->def && FIELD(obj->def, 0x118, OBJFN)) {
        ((void (*)(OBJECT *))FIELD(obj->def, 0x118, OBJFN))(obj);
        for (i = 1; i < gm->numparts; i++)
            g_DrawMatrices[i] = g_DrawMatrices[0];
        fm = AnimateParts(gm, g_DrawMatrices, 0);
        for (i = 0; i < gm->numparts; i++)
            MatrixFromF(&g_PartMatrices[i], &fm[i]);
        return g_PartMatrices;
    }
    g_PartMatrices[0] = *OBJMATRIX(obj);
    g_PartMatrices[0].m[15] = 0;
    for (i = 1; i < FIELD(model, 0x48, int); i++)
        g_PartMatrices[i] = g_PartMatrices[0];
    return g_PartMatrices;
}

// 0x48d060 ("gnrc" and others): the draw of a model with the matrix of
// the object in all its parts; the parts that are gone are not drawn.
void DrawGeneric(GMODEL *model, int unused, OBJECT *obj)
{
    FMATRIX m;
    int i;

    ObjectLight(obj);
    if (obj->def && FIELD(obj->def, 0x118, OBJFN))
        ((void (*)(OBJECT *))FIELD(obj->def, 0x118, OBJFN))(obj);
    if (model->anim.rate && &model->anim) {
        g_AnimRegs[1] = g_Time7c72d0 / (unsigned int)model->anim.rate;
        g_AnimRegs[1] %= model->anim.frames;
    }
    if (!(obj->flags & 0x80000))
        FPlaceMatrix(&m, &obj->place);
    else
        FMatrixFrom(&m, OBJMATRIX(obj));
    for (i = 0; i < model->numparts; i++)
        g_DrawMatrices[i] = m;
    if (!FIELD(obj, 0x30, int)) {
        for (i = 0; i < model->numparts; i++) {
            if ((obj->partmask | g_HiddenParts) & (1 << i))
                FIELD(&g_DrawMatrices[i].m[15], 0, int) = 0;
        }
    }
    if (model->flags & 1)
        DrawModels2(model, g_DrawMatrices);
    else
        DrawModels(model, g_DrawMatrices);
    g_AnimRegs[1] = 0;
}

// 0x48d190 ("pwp0"): all the parts with the matrix of the object.
void DrawPlain(GMODEL *model, int unused, OBJECT *obj)
{
    int i;
    FMATRIX m;

    if (!(obj->flags & 0x80000))
        FPlaceMatrix(&m, &obj->place);
    else
        FMatrixFrom(&m, OBJMATRIX(obj));
    for (i = 0; i < model->numparts; i++)
        g_DrawMatrices[i] = m;
    DrawModels(model, g_DrawMatrices);
}

// 0x48d210 ("tree"): all the parts with the matrix of the object.
MATRIX *TreeMatrices(MODEL *model, OBJECT *obj)
{
    int i;

    if (obj->unknown12c)
        PlaceMatrixEx(&g_PartMatrices[0], &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(&g_PartMatrices[0], &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(&g_PartMatrices[0], &obj->place);
    g_PartMatrices[0].m[15] = 0;
    for (i = 1; i < FIELD(model, 0x48, int); i++)
        g_PartMatrices[i] = g_PartMatrices[0];
    return g_PartMatrices;
}

// A vector of floats (D3DVECTOR).
struct FVEC3 {
    float x, y, z;
};

// 0x48d2b0 ("tree"): the draw of a tree: the matrix of the object in all
// the parts (the parts that are gone are not drawn); in the wind at the
// place of the tree (FindRenderItemAxis: its strength and direction), the
// part 1 turns about the pivot of the first part (+0x64 of the parts of
// the model, floats) with five waves of the frame and the place, and it
// moves with the wind.
// near: retail keeps the sine in the slot of obj; the order of the waves.
void DrawTree(GMODEL *model, int unused, OBJECT *obj)
{
    int i;
    int phase;
    int a;
    int b;
    int c;
    int d;
    int e;
    int lim1;
    int lim2;
    int lim3;
    int lim4;
    int strength;
    int sn;
    int cs;
    float k;
    float x;
    float y;
    float z;
    FMATRIX save;
    FMATRIX r;
    FMATRIX m;
    FMATRIX t;
    FVEC3 v;
    VECTOR pos;
    VECTOR dir;

    ObjectLight(obj);
    if (model->anim.rate && &model->anim) {
        g_AnimRegs[1] = g_Time7c72d0 / (unsigned int)model->anim.rate;
        g_AnimRegs[1] %= model->anim.frames;
    }
    if (!(obj->flags & 0x80000))
        FPlaceMatrix(&m, &obj->place);
    else
        FMatrixFrom(&m, OBJMATRIX(obj));
    for (i = 0; i < model->numparts + 1; i++)
        g_DrawMatrices[i] = m;
    for (i = 0; i < model->numparts; i++) {
        if ((obj->partmask | g_HiddenParts) & (1 << i))
            FIELD(&g_DrawMatrices[i].m[15], 0, int) = 0;
    }
    pos.x = obj->pos.x;
    pos.y = obj->pos.y;
    pos.z = obj->pos.z + 0x20000;
    if (FindRenderItemAxis(&pos, &strength, &dir)) {
        lim1 = strength;
        k = (float)strength * 4.57763671875e-05f;
        if (lim1 > 0xc000)
            lim1 = 0xc000;
        lim2 = strength - 0x3000;
        if (lim2 < 0)
            lim2 = 0;
        else if (lim2 > 0x4000)
            lim2 = 0x4000;
        lim3 = strength - 0x6000;
        if (lim3 < 0)
            lim3 = 0;
        else if (lim3 > 0x4000)
            lim3 = 0x4000;
        lim4 = strength - 0x9000;
        if (lim4 < 0)
            lim4 = 0;
        else if (lim4 > 0x4000)
            lim4 = 0x4000;
        phase = (obj->pos.x >> 14) + (obj->pos.y >> 14) + g_Frame + (obj->pos.z >> 14);
        SinCos2(phase * 0xe000000, &sn, &cs);
        a = FixedMul(sn >> 11, lim1);
        SinCos2(phase * 0xb000000, &sn, &cs);
        b = FixedMul(sn >> 10, lim2);
        SinCos2(phase * 0x8000000, &sn, &cs);
        c = FixedMul(sn >> 10, lim3);
        SinCos2(phase * 0x5000000, &sn, &cs);
        d = FixedMul(sn >> 9, lim4);
        SinCos2(phase * 0x2000000, &sn, &cs);
        e = FixedMul(sn >> 12, strength);
        save = g_DrawMatrices[1];
        // retail turns about the pivot with the rotation of the object
        // only; without these the place of the tree was added two times
        // and the top of a tree near a rotor flew away (GitHub issue 4)
        save.m[14] = 0.0f;
        save.m[13] = 0.0f;
        save.m[12] = 0.0f;
        FTranslation(&t, -FIELD(FIELD(model, 0x14, char *), 0x64, float), -FIELD(FIELD(model, 0x14, char *), 0x68, float),
                     -FIELD(FIELD(model, 0x14, char *), 0x6c, float));
        t.m[0] = 1.0f;
        t.m[5] = 1.0f;
        t.m[10] = 1.0f;
        FRotationY(&r, (float)((e + d + a) >> 2) * 9.587380e-05f);
        t = *FMulMatrix(&t, &r);
        FRotationX(&r, (float)(b >> 2) * 9.587380e-05f);
        t = *FMulMatrix(&t, &r);
        FRotationZ(&r, (float)(c >> 2) * 9.587380e-05f);
        t = *FMulMatrix(&t, &r);
        t = *FMulMatrix(&t, &save);
        x = FIELD(FIELD(model, 0x14, char *), 0x64, float);
        y = FIELD(FIELD(model, 0x14, char *), 0x68, float);
        z = FIELD(FIELD(model, 0x14, char *), 0x6c, float);
        t.m[12] += x * g_DrawMatrices[0].m[0] + y * g_DrawMatrices[0].m[4] + z * g_DrawMatrices[0].m[8] + g_DrawMatrices[0].m[12];
        t.m[13] += x * g_DrawMatrices[0].m[1] + y * g_DrawMatrices[0].m[5] + z * g_DrawMatrices[0].m[9] + g_DrawMatrices[0].m[13];
        t.m[14] += g_DrawMatrices[0].m[2] * x + g_DrawMatrices[0].m[6] * y + g_DrawMatrices[0].m[10] * z + g_DrawMatrices[0].m[14];
        g_DrawMatrices[1] = t;
        VecToD3D(&v, &dir);
        g_DrawMatrices[1].m[12] += v.x * k;
        g_DrawMatrices[1].m[13] += v.y * k;
        g_DrawMatrices[1].m[14] += v.z * k;
    }
    if (model->flags & 1)
        DrawModels2(model, g_DrawMatrices);
    else
        DrawModels(model, g_DrawMatrices);
    g_AnimRegs[1] = 0;
}

// 0x48d7d0 ("door"): the draw of an object with doors: the state of each
// door goes to the renderer (0xb5bb30).
// near: retail jumps into the loop of the hidden parts and loads n and obj
// again in another order (registers).
void DrawDoor(GMODEL *model, int unused, OBJECT *obj)
{
    int n;
    int i;
    int d;
    FMATRIX m;

    n = obj->def->numdoors;
    if (model->anim.rate && &model->anim) {
        g_AnimRegs[1] = g_Time7c72d0 / (unsigned int)model->anim.rate;
        g_AnimRegs[1] %= model->anim.frames;
    }
    if (!(obj->flags & 0x80000))
        FPlaceMatrix(&m, &obj->place);
    else
        FMatrixFrom(&m, OBJMATRIX(obj));
    for (i = 0; i < model->numparts; i++)
        g_DrawMatrices[i] = m;
    {
    i = 0;
    while (i < model->numparts)
    {
        if ((g_HiddenParts | obj->partmask) & (1 << i))
            FIELD(&g_DrawMatrices[i].m[15], 0, int) = 0;
        i++;
    }
    }
    for (i = 0; i < n; ++i) {
        if ((d = obj->firstdoor + i) >= 0)
            g_DoorAnim[i] = FIELD(&g_Doors[d], 4, int);
    }
    int flags = model->flags;
    DEBUGTRACE(model);
    if (flags & 1)
        DrawModels2(model, g_DrawMatrices);
    else
        DrawModels(model, g_DrawMatrices);
    g_AnimRegs[1] = 0;
}

// 0x48d920 ("door"): the matrices of the parts of an object with doors.
// near: retail loads n before obj after the first loop.
MATRIX *DoorMatrices(MODEL *model, OBJECT *obj)
{
    FMATRIX *fm;
    DEBUGTRACE(fm);
    GMODEL *gm;
    int n;
    int i;
    int d;

    gm = FIELD(obj->model, 0x90, GMODEL *);
    n = obj->def->numdoors;
    if (!(obj->flags & 0x80000))
        FPlaceMatrix(&g_DrawMatrices[0], &obj->place);
    else
        FMatrixFrom(&g_DrawMatrices[0], OBJMATRIX(obj));
    for (i = 1; i < gm->numparts; i++)
        g_DrawMatrices[i] = g_DrawMatrices[0];
    for (i = 0; i < n; i++) {
        if ((d = obj->firstdoor + i) >= 0)
            g_DoorAnim[i] = FIELD(&g_Doors[d], 4, int);
    }
    fm = AnimateParts(gm, g_DrawMatrices, 0);
    for (i = 0; i < gm->numparts; i++)
        MatrixFromF(&g_PartMatrices[i], &fm[i]);
    return g_PartMatrices;
}

// 0x48da20: the draw functions of the object type tag (the table of
// itemdefs.cpp first); the first entry if there is none.
void GetModelFns(int tag, MODELDRAWFN *draw, MODELDRAWFN *before)
{
    int i;

    for (i = 0; i < g_NumItemModelFns; i++) {
        if (g_ItemModelFns[i].tag == tag) {
            *draw = g_ItemModelFns[i].draw;
            *before = g_ItemModelFns[i].before;
            return;
        }
    }
    for (i = 0; i < g_NumModelFns; i++) {
        if (g_ModelFns[i].tag == tag) {
            *draw = g_ModelFns[i].draw;
            *before = g_ModelFns[i].before;
            return;
        }
    }
    *draw = g_ModelFns[0].draw;
    *before = g_ModelFns[0].before;
}

// 0x48dac0: the matrix function of the object type tag.
MODELMATRIXFN2 GetMatrixFn(int tag)
{
    int i;

    for (i = 0; i < g_NumItemModelFns; i++) {
        if (g_ItemModelFns[i].tag == tag)
            return g_ItemModelFns[i].matrices;
    }
    for (i = 0; i < g_NumModelFns; i++) {
        if (g_ModelFns[i].tag == tag)
            return g_ModelFns[i].matrices;
    }
    return g_ModelFns[0].matrices;
}

// 0x48db30: the fixed matrix of the "bfst" models.
void InitBfstMatrix(void)
{
    PLACE place;

    place.pos.x = 0;
    place.pos.y = 0;
    place.pos.z = 0;
    place.angle.x = 0xeaab0000;
    place.angle.y = 0xd1c80000;
    place.angle.z = 0xeaab0000;
    PlaceMatrix(&g_BfstMatrix, &place);
}

// 0x48db70: the fixed matrix of the "org0" and "bone" models.
void InitOrgMatrix(void)
{
    PLACE place;

    place.pos.x = 0;
    place.pos.y = 0;
    place.pos.z = 0;
    place.angle.x = 0x80000000;
    place.angle.y = 0xee390000;
    place.angle.z = 0xf5560000;
    PlaceMatrix(&g_OrgMatrix, &place);
}

// 0x48dbb0 ("bfst"): the matrices of the bones (the animation at
// OBJECT+0x27c) without the pitch of the object.
MATRIX *BfstMatrices(MODEL *model, OBJECT *obj)
{
    int pitch;
    int n;
    int i;
    FMATRIX m[64];
    FMATRIX f;

    pitch = obj->pitch;
    obj->pitch = 0;
    FPlaceMatrix(&f, &obj->place);
    obj->pitch = pitch;
    n = BoneAnim2(FIELD(obj, 0x27c, int), m, model);
    for (i = n; i < FIELD(model, 0x48, int); i++)
        FIdentity(&m[i]);
    for (i = 0; i < FIELD(model, 0x48, int); i++) {
        m[i] = *FMulMatrix(&m[i], &f);
        MatrixFromF(&g_PartMatrices[i], &m[i]);
    }
    return g_PartMatrices;
}

// 0x48dc90 ("org0", "bone"): the matrices of the bones of the object.
MATRIX *OrgMatrices(MODEL *model, OBJECT *obj)
{
    FMATRIX m[64];
    int i;

    BoneMatrices(m, obj, 0, 0, 0);
    for (i = 0; i < FIELD(model, 0x48, int); i++)
        MatrixFromF(&g_PartMatrices[i], &m[i]);
    return g_PartMatrices;
}

// 0x48de10 ("org0", "bone", "bfst"): the values of the draw of a soldier
// (0xb5bb24..0xb5bb2c): a time for the object at 0x9dadd0, its
// damage (OBJECT+0x118, from 0x3e to 0xf8) and its pitch.
void BeforeOrg(OBJECT *obj)
{
    int n;

    if (g_9dadd0 == obj) {
        if ((g_Ticks60a924 & 0x3ffffff) > 0x400)
            g_b5bb24 = 0x10000;
        else
            g_b5bb24 = g_Ticks60a924 << 6;
    } else
        g_b5bb24 = 0;
    if ((obj->flags & 4) && FIELD(obj, 0x118, int) < 0xf8) {
        n = FIELD(obj, 0x118, int) - 0x3e;
        if (n < 0)
            n = 0;
        g_b5bb28 = (n << 16) / 0xba;
    } else
        g_b5bb28 = 0xffff;
    g_b5bb2c = (unsigned int)(obj->pitch + 0x3fffffc0) >> 15;
}

// 0x48dd00 ("bfst"): the draw of a model with bones (the animation at
// OBJECT+0x27c), turned by the angles at OBJECT+0x60.
void DrawBfst(GMODEL *model, int unused, OBJECT *obj)
{
    int n;
    int i;
    int yaw;
    int pitch;
    FMATRIX m[64];
    FMATRIX f;

    n = BoneAnim(FIELD(obj, 0x27c, int), m, model);
    yaw = obj->yaw;
    pitch = obj->pitch;
    obj->pitch = FIELD(obj, 0x64, int);
    obj->yaw = FIELD(obj, 0x60, int);
    FPlaceMatrix(&f, &obj->place);
    obj->yaw = yaw;
    obj->pitch = pitch;
    for (i = n; i < model->numparts; i++)
        FIdentity(&m[i]);
    for (i = 0; i < model->numparts; i++)
        m[i] = *FMulMatrix(&m[i], &f);
    if (model->flags & 1)
        DrawModels2(model, m);
    else
        DrawModels(model, m);
}

// 0x48deb0 ("org0" and others): the draw of a soldier at the level of
// detail lod: its bones, then the model of g_ObjDefs[0x7f569c] in his hand
// (for the group of the player in a game with the map flag 0x100000),
// the model at OBJECT+0x170 (his weapon) and the model of the object that
// he carries (behind his back).
// Retail bug: for a carried object with OBJDEF flag 0x2000 the place of
// the carried model is not set (the stack slot).
// near: registers (retail copies the definition of the carried object to
// another register). Tried (no change): def assigned in the test, no def
// local, a local for the holder.
void DrawOrg(GMODEL *model, int unused, OBJECT *obj, int lod)
{
    GMODEL *gm;
    MODEL *mdl;
    OBJDEF *def;
    int l;
    int i;
    FMATRIX m[64];
    FMATRIX r1;
    FMATRIX r2;
    FMATRIX hand;
    PLACE pl;

    if (obj == g_CamTarget && !CinemaCameraOn() && !g_CamMode)
        return;
    if (!FIELD(obj, 0x27c, int))
        return;
    BoneMatrices(m, obj, (int)&r1, (int)&r2, 0);
    g_be8b74 = obj->wantspeed;
    hand = m[14];
    if (FIELD(obj, 0x15c, unsigned short))
        SelectInstTargets(FIELD(obj, 0x15c, unsigned short));
    if (model->flags & 1)
        DrawModels2(model, m);
    else
        DrawModels(model, m);
    if (FIELD(obj, 0x15c, unsigned short))
        ClearModelTargets();
    if (!g_Multiplayer && (g_Unknown715720 & 0x100000) && g_PlayerState.player
        && obj->group == g_PlayerState.player->group) {
        mdl = g_ObjDefs[g_7f569c].model;
        l = lod;
        if (l >= FIELD(mdl, 0x1c, int))
            l = FIELD(mdl, 0x1c, int) - 1;
        gm = FIELD(mdl, 0x90 + l * 4, GMODEL *);
        if (!(obj->flags & 4))
            g_b5bb20 = g_PlayerState.unknown22c - (g_PlayerState.unknown22c << 16) + 0xffff;
        else
            g_b5bb20 = 0xffff;
        if (gm) {
            for (i = 0; i < gm->numparts; i++)
                m[i] = hand;
            if (gm->flags & 1)
                DrawModels2(gm, m);
            else
                DrawModels(gm, m);
        }
    }
    mdl = FIELD(obj, 0x170, MODEL *);
    if (mdl) {
        l = lod;
        if (l >= FIELD(mdl, 0x1c, int))
            l = FIELD(mdl, 0x1c, int) - 1;
        gm = FIELD(mdl, 0x90 + l * 4, GMODEL *);
        if (gm) {
            for (i = 0; i < gm->numparts; i++)
                m[i] = r1;
            if (gm->flags & 1)
                DrawModels2(gm, m);
            else
                DrawModels(gm, m);
        }
    }
    if (obj->holder && obj->holder->def) {
        def = obj->holder->def;
#ifdef DFSRC_MODERN
        pl = obj->place;    // also with 0x2000: retail leaves pl not set (RETAIL_BUGS.md)
#else
        if (!(def->flags & 0x2000))
            pl = obj->place;
#endif
        pl.angle.x += 0x7fffffff;
        pl.angle.y = 0;
        pl.angle.z = 0;
        FPlaceMatrix(&hand, &pl);
        hand.m[12] = r2.m[12];
        hand.m[13] = r2.m[13];
        hand.m[14] = r2.m[14];
        mdl = obj->holder->model;
        if (mdl) {
            if (lod >= FIELD(mdl, 0x1c, int))
                lod = FIELD(mdl, 0x1c, int) - 1;
            gm = FIELD(mdl, 0x90 + lod * 4, GMODEL *);
            for (i = 0; i < gm->numparts; i++)
                m[i] = hand;
            if (gm->flags & 1)
                DrawModels2(gm, m);
            else
                DrawModels(gm, m);
        }
    }
}
