// bms.cpp -- the soldiers of the map (.bms): their behaviour, their aim,
// the reactions to the hits, the carried objects.
// Reconstructed for dfsrc from dfbhd.exe (0x472270..0x485120). The name of
// the file is ours; it includes <string> (the guard 0x485100 ends it).

#include "dfint.h"
#include <math.h>
#include <string.h>
#include <string>
#include "objtype.h"
#include "world.h"
#include "playertail.h"
#include "game.h"
#include "weapon.h"
#include "session.h"
#include "sky.h"
#include "grminst.h"

extern char g_DefLoadout[6][0x258];                         // 0x643700 (menus.cpp), the default loadouts

// A point of a segment (0x10 bytes).
struct VECTOR4 {
    int x;                                      // +0x00
    int y;                                      // +0x04
    int z;                                      // +0x08
    int unknown0c;                              // +0x0c
};

extern "C" {
void SoldierUpdate2(OBJECT *obj);                            // 0x477350
VECTOR *AimPoint(OBJECT *obj, int a, int b, int dist);       // 0x480820
void AnimStep(void *state, DFINT anim, OBJECT *obj);           // 0x413f30 (animmap.c)
int MoveSoldier(OBJECT *obj, int a, int b);                  // 0x473600
void ObjectNop(OBJECT *obj);                                 // 0x5382e0 (an empty function, folded)
void MoveObjectEffect(OBJECT *obj);                          // 0x55ccf0 (ptlfiles.cpp)
void UpdateShadow(int index, OBJECT *obj);                  // 0x535110 (shadow.cpp?)
void SetInstPos(int index, OBJECT *obj);                     // 0x4f69c0 (grm.cpp: a GRMPOS *)
void UpdateObjectsLate(void);
int StaticPartsHit(VECTOR4 *pts, int *radius, int n, OBJECT *obj);
void FindStaticHit(VECTOR *pos, int *plane, int *hit);
void FindObjectPlane(OBJECT *obj);
void FallObject(OBJECT *obj);
void ResetSoldier(OBJECT *obj, int kill);
void BobView(void);
int TakeSeat(OBJECT *obj, OBJECT *veh, char seat);
int EwepLeave(OBJECT *obj, OBJECT *veh);                     // 0x4d4480 (arty.cpp)
void CountKill(OBJECT *obj);                                 // 0x4a5940 (srvgame.cpp)
EFFECT *SpawnNamedEffect(OBJECT *owner, void *params, int x, int y, int z, char *name); // 0x55c130
int DropHeight(VECTOR *pos, OBJECT *obj, OBJECT **hit, int noground);
int RayModels(OBJECT *objs, int count, HITRAY2 *ray, int flags); // 0x48f6c0 (rounds.cpp)
void RideCarrier(OBJECT *obj, int event, int arg);         // 0x46cc40 (terrain.cpp)
void RideCarrier2(OBJECT *obj, int event, int arg);         // 0x46d010 (terrain.cpp)
void PlaceMatrixEx(MATRIX *m, PLACE *place, int scale);      // 0x55f260
void RotateMatrix(MATRIX *m, int yaw, int pitch, int roll);   // 0x55fe00
int UserPointPlace(OBJECT *obj, char *name, VECTOR *pos, int *yaw);
void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out);       // 0x560240
void AnimMove(OBJECT *obj);

void FindNearObjects(OBJECT *obj);                             // 0x472440
void UnuseNode(OBJECT *obj);                                 // 0x407320 (ainode.cpp)
int BoneAnim(DFINT anim, FMATRIX *m, GMODEL *model);           // 0x413a40 (animmap.c)
FMATRIX *FMulMatrix(FMATRIX *a, FMATRIX *b);                 // 0x55d780

void ResetObjects(void);
void SoldierHit(OBJECT *obj, char *round, OBJECT *src);
void ResetSoldierPath(OBJECT *obj);
void AttachTo(OBJECT *obj, int id);
MATRIX *TargetPlace(OBJECT *obj, int unused, PLACE *place, OBJECT **target);
VECTOR *AimTarget(OBJECT *obj, int dist, int dyaw, int dpitch);
void EyePlace(PLACE *out, OBJECT *obj, char *cam);            // 0x488450 (waypoint.cpp)
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void MatrixToPlace(MATRIX *dst, MATRIX *src);                   // 0x55e450
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
void Unknown543350(PLACE *eye, VECTOR *in, VECTOR *out);     // 0x543350
void BoneMatricesAt(FMATRIX *m, FMATRIX *f, GMODEL *model, DFINT anim);
void PointPlace(PLACE *out, OBJECT *obj, unsigned char point);
void BoneMatrices(FMATRIX *m, OBJECT *obj, FMATRIX *a, FMATRIX *b, FMATRIX *c); // 0x484150
void MatrixFromF(MATRIX *m, FMATRIX *from);                  // 0x55d4e0
void VehicleEye(PLACE *out, int a, MATRIX *m, OBJECT *vehicle, void *cam, DFINT b); // 0x4d3f30
void FaceTo(OBJECT *obj, VECTOR *p);
void SoldierInit2(OBJECT *obj);
DFINT CarriedObject(OBJECT *obj);
int DropCarried(OBJECT *obj, int what);
void Unknown480990(OBJECT *obj, int a, int b);
void SkipAnimation(OBJECT *obj);
int SoldierFlag212(OBJECT *obj);
void SetSoldierGoal(OBJECT *obj, VECTOR *goal);
void PlayerTurnKeys(void);
OBJECT *SoldierTarget(OBJECT *obj, int range);
int HeightAt(OBJECT *obj, int dx, int dy, int up, int len, int all); // 0x47fd80
int GroundTilt(OBJECT *obj, int *pitch, int *roll, int all);
int GroundHeight(int x, int y);                              // 0x5409a0
int PartsHit(VECTOR4 *pts, int r, int n, OBJECT *obj, VECTOR4 *out);
int SpheresHitObject(VECTOR4 *pts, int *radius, int n, OBJECT *obj, VECTOR *push);
void InvertMatrix(MATRIX *m, MATRIX *out);                   // 0x55ee80 (fixmath.cpp)
OBJECT *ScanTargets(SCAN *scan, OBJECT **out, int max);      // 0x4c2790 (scan.cpp)
void SetTrigBit4449c0(int a, int b);                         // 0x4449c0 (trigger.h)
void SetTrigBit444a20(int a, int b);                         // 0x444a20
void SetTrigBit444a50(unsigned int a, int b);                // 0x444a50
void SetTrigBit444ab0(unsigned int a, int b);                // 0x444ab0
void SetTrigBit444ae0(int b, unsigned int a);                // 0x444ae0
void SetTrigBit444b40(int b, unsigned int a);                // 0x444b40
void SetTrigBit444b70(unsigned int a, unsigned int b);       // 0x444b70
void SetTrigBit444bf0(unsigned int a, unsigned int b);       // 0x444bf0
int PointInParts(OBJECT *obj, int x, int y, int z);
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750
int Unknown474330(VECTOR4 *pts, int *radius, int n, OBJECT *obj, VECTOR4 *push, int *flags, int mode);
void EwepAttach(OBJECT *obj, OBJECT *vehicle);            // 0x4d4a60 (arty.cpp)
void PlaceOnCarrier(OBJECT *obj, OBJECT *vehicle);            // 0x45c100 (explode.cpp)
void *FindPlayer(OBJECT *obj);                               // 0x4b1650 (units.cpp)
void SetupObject(OBJECT *obj);                             // 0x415740
int AddShadow(OBJECT *obj, int kind);                        // 0x534c20 (shadow.cpp)
int FindWeaponIndex(char *name);                             // 0x4cacb0 (weapon.cpp)
void HealObject(OBJECT *obj);                                // 0x441b30 (dlgitems.cpp)
int BuildObjState(char *buf, int size, OBJECT *obj, int a);  // 0x422e70 (clientmsg.cpp)
void NetSend(int type, int a, int to, void *data, int len);  // 0x4238a0 (clientmsg.cpp)
void QueueRadio(OBJECT *obj, DFINT sound);                     // 0x4be3f0 (dbf.cpp)
void PlayerInit(OBJECT *obj, int event, int arg);
void BounceObject(OBJECT *obj, char *hit, OBJECT *other);
void ThrownMove(OBJECT *obj);
void Unknown472ab0(int frame);
void UpdateHulls(void);                                      // 0x4f3dd0
void UpdateScoreAvg(void);                                   // 0x467710
extern "C++" void RenderItemWash(void);                                    // 0x5261a0
void MoveRounds(void);                                       // 0x491a40 (glass.cpp)
void UpdateBlasts(void);                                    // 0x493670 (glass.cpp)
void UpdateDoorAnim(DOOR *d);                                // 0x46d5e0 (terrain.cpp: a DOORANIM)
void DecayLinkCosts(void);                                   // 0x4095b0 (aipath.cpp)
void UpdateListener(void);                                   // 0x43f330
void Hook467a80(void);                                       // 0x467a80
void Unknown480460(char *s, OBJECT *obj);
int RoomPending(void);                                       // 0x40d2d0 (aitask.cpp)
int MaxHealth(OBJECT *obj);                                  // 0x441b90 (dlgitems.cpp)
char *MenuText(char *section, char *key);                    // 0x4b4e50 (gameloop.cpp)
int AmmoCount(int cls, OBJECT *obj);                         // 0x4cd480 (weapon.cpp)
int GetSlotAmmo(int slot, OBJECT *obj);                      // 0x4cd3b0 (weapon.cpp)
int MakeRay(HITRAY *ray, VECTOR *a, VECTOR *b, int h);       // 0x468cb0
int RayObjectParts(OBJECT *list, int n, HITRAY *ray);         // 0x4684a0
int TerrainRay(VECTOR *a, VECTOR *dir, int len);             // 0x543320 (tiles.cpp)
void FlagTouch(OBJECT *obj, OBJECT *item);
int ReturnFlag(OBJECT *obj);                                 // 0x43e3d0 (dlgitems.cpp)
void ServerHit(OBJECT *obj, OBJECT *other, int x, int y, int z); // 0x4aa880 (srvgame.cpp: x, z)
void ServerPlayerUnused(OBJECT *obj, OBJECT *item);          // 0x4aa990 (srvgame.cpp: obj only)
void ServerPickup(OBJECT *obj, OBJECT *item);                // 0x4a3f00 (srvgame.cpp)
short PackInt(int v);                                        // 0x432a20 (netmsg.cpp)
int UnpackInt(short v);                                      // 0x432a70 (netmsg.cpp)
void ObjectMatrix(OBJECT *obj, USERPOINT *point, MATRIX *m, PLACE *out, int firstperson);
void ResetWeaponSway(void);                                  // 0x4892f0 (player.cpp)
void FMatrixFrom(FMATRIX *m, MATRIX *from);                  // 0x55d400 (fixmath.cpp)
int FindAmmoDef(char *name);                                 // 0x40f520 (ammodef.cpp)
WEAPON *TakeNearestGun(OBJECT *obj);                         // 0x4d4880 (arty.cpp)
USERPOINT *FindUserPoint(MODEL *model, char *name);          // 0x518ab0
extern "C++" struct RITEM *FindRenderItemNear(VECTOR *p, int range);      // 0x526c30 (render.cpp)
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0
void SoldierStart(OBJECT *obj);
int PathSpeed(OBJECT *obj, int max);
}
extern int g_7fab10;                                         // 0x7fab10
extern int g_9dae04;                                         // 0x9dae04 (srvgame.cpp)
extern int g_9f3710;                                         // 0x9f3710 (gameloop.cpp)
extern int g_7c7250;                                         // 0x7c7250 (client.cpp), the time
extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8 (itemdefs.cpp)

// C++ linkage, as their callers in other files declare them.
void HitImpulse(OBJECT *obj, char flag, unsigned char kind, POINT3 pos, OBJECT *src);
extern "C" void TryTakeObject(OBJECT *holder, OBJECT *obj);             // 0x43d3e0 (savegame.cpp)
int NearestPathNode(OBJECT *obj, int path);                  // 0x406460
extern "C" void PartPointPlace(VECTOR *pos, int matrix[16], VECTOR *dir, OBJECT *obj,
                   USERPOINT *point, MODEL *model);          // 0x4ebec0 (action.cpp's declaration)

extern int g_DebugFlags;                                     // 0x9f3718
extern int g_9f371c;                                         // 0x9f371c
extern int g_IsHost;                                         // 0x9f2190

extern PLAYERSTATE g_PlayerState;                            // 0x96c290
extern OBJECT *g_Objects;                                    // 0x715900
extern int g_NumObjects;                                     // 0x683f10
extern OBJECT *g_Objects2;                                   // 0x715908
extern int g_NumObjects2;                                    // 0x683f14
// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_Unknown7c72bc (*(int *)((char *)&g_Clock + 0x04))  // 0x7c72bc
extern int g_9f2194;                                         // 0x9f2194
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_GameType;                                       // 0x9f21a4
struct SKYINFO;
extern "C++" SKYINFO g_Sky;                                  // 0xb63320 (sky.h)
#define g_b635c0 (*(int *)((char *)&g_Sky + 0x2a0)) // 0xb635c0, g_Sky.unknown2a0, the shake of the view
#define g_b635c4 (*(int *)((char *)&g_Sky + 0x2a4)) // 0xb635c4, g_Sky.unknown2a4
// The message to send (client.h's MSGBUF, which this file does not include).
struct MSGBUF;
extern MSGBUF g_Msg;                                         // 0x71e0b8
#define g_MsgData ((char *)&g_Msg)                           // 0x71e0b8
#define g_MsgLen (*(int *)((char *)&g_Msg + 0x400))          // 0x71e4b8
extern OBJECT *g_PathObjects;                                // 0x71590c, 768
extern int g_NumPathObjects;                                 // 0x70ddd8
extern int g_NumDoors;                                       // 0x95b7d8
extern DOOR g_Doors[];                                       // 0x87a7d8 (itemdefs.cpp)
extern int g_Unknown9f3730;                                  // 0x9f3730 (gameloop.cpp), a count of frames
#define g_Unknown7c72c0 (*(int *)((char *)&g_Clock + 0x08))  // 0x7c72c0
extern int g_StrikesLeft;                                    // 0x9dddd4 (server.cpp)
#include "blk_detail.h"
#ifdef DFSRC_MODERN
#include "modern.h"
#endif

// The test of a point against the static objects (0x20 bytes).
struct STATICRAY {
    VECTOR pos;                                 // +0x00
    char unknown0c[0x20 - 0x0c];
};

// The same test with the best distance in it (0x28 bytes).
struct PLANERAY {
    VECTOR pos;                                 // +0x00
    char unknown0c[0x20 - 0x0c];
    int dist;                                   // +0x20
    int unknown24;                              // +0x24
};

// The save and the load of the state of an object (the fourth function
// of an object type; landmine.cpp's OBJIO).
struct OBJIO {
    int unknown00;
    int unknown04;
    char *end;                                  // +0x08
    char *p;                                    // +0x0c
    OBJECT *obj;                                // +0x10
    int op;                                     // +0x14, 1: save, 2: load
    int kind;                                   // +0x18
    char *player;                               // +0x1c, the player of the session (op 3, 4)
};
extern "C" {
int SlgtFn4(OBJIO *io);
int OrgFn4(OBJIO *io);
int PlyrFn4(OBJIO *io);
char HealthState(OBJECT *obj);                               // 0x50be60 (hud.h)
int HealthLevel(OBJECT *obj, char state);                    // 0x50bed0 (hud.h)
int GetCammo(int character, int slot);                       // 0x418f20 (chardefs.cpp)
int FindObjDef(int id);                                      // 0x466cc0 (items.h)
void SetModelFns(void *model);                               // 0x414840 (animmap.c)
int SgulFn4(OBJIO *io);
int PrnhFn4(OBJIO *io);
int PengFn4(OBJIO *io);
}
// A trace of a read (client.h's MSGTRACE): VC6 removes the branch only
// late, thus the value is kept as it was read.
void MsgReadTrace(const void *p);
#define IOTRACE(p) { int msgtrace = 0; if (msgtrace) MsgReadTrace(p); }
// A value of the type T from the stream of io.
#define IOREAD(io, T) (*(T *)(((io)->p += sizeof(T)) - sizeof(T)))
// The value v of the type T to the stream of io, if it has the room.
#define IOWRITE(io, T, v) { (io)->p += sizeof(T); if ((io)->p < (io)->end) ((T *)(io)->p)[-1] = (v); }
// A position packed into 16 bits (PackInt is called also without room).
#define IOPACK(io, v) { if (((io)->p += 2) >= (io)->end) PackInt(v); else ((short *)(io)->p)[-1] = PackInt(v); }


// The places that the packed positions are relative to (client.h's
// CLIENTCOUNTS, server.h's SVRCOUNTS).
struct CLIENTCOUNTS {
    int a, b, c;
};
struct SVRCOUNTS {
    int a, b, c;
};
extern CLIENTCOUNTS g_ClientCounts;                          // 0x71f3d0 (dcb.cpp)
extern SVRCOUNTS g_ServerCounts;                             // 0x9e06a8 (serverlog.cpp)

// The data of a soldier at OBJECT+0x18c (its names are the offsets in
// the object). Stores to it make VC6 load the fields of the object again.
struct SOLDIER {
    char unknown18c[0x190 - 0x18c];
    int unknown190;                             // +0x190
    int unknown194;                             // +0x194
    int unknown198;                             // +0x198
    int unknown19c;                             // +0x19c
    int unknown1a0;                             // +0x1a0
    int unknown1a4;                             // +0x1a4
    char unknown1a8[0x1cc - 0x1a8];
    VECTOR home;                                // +0x1cc, the place where it started
    int homeyaw;                                // +0x1d8
    char unknown1dc[0x1ec - 0x1dc];
    int unknown1ec;                             // +0x1ec
    char unknown1f0[0x200 - 0x1f0];
    int unknown200;                             // +0x200
    char unknown204[0x208 - 0x204];
    char unknown208;                            // +0x208
    char unknown209[0x210 - 0x209];
    char unknown210;                            // +0x210, the hit animation
    char unknown211[0x215 - 0x211];
    char unknown215;                            // +0x215
    char unknown216;
    char unknown217;                            // +0x217
};
#define SOLDIERDATA(obj) ((SOLDIER *)((char *)(obj) + 0x18c))

// The path of each object (aipath.h, which this file cannot include: its
// LINK is another structure than game.h's).
struct OBJPATH {
    char nodes[0x0c];                           // +0x00, ARRAY<unsigned short>
    int valid;                                  // +0x0c
    int unknown10;                              // +0x10
    VECTOR pos;                                 // +0x14
};
extern OBJPATH g_ObjPaths[256];                              // 0x6819a8 (aipath.cpp)
#define PATH_GOAL(p) (FIELD(p, 0x08, unsigned short *)[0])  // nodes.data[0]

// An AI node (ainode.h, which this file cannot include either; 0x34 bytes).
struct AINODE {
    int x, y, z;                                // +0x00, 16.16
    unsigned char flags;                        // +0x0c
    unsigned char kind;                         // +0x0d
    unsigned char team;                         // +0x0e
    unsigned char radius;                       // +0x0f, << 12
    char unknown10[0x34 - 0x10];
};
template <class T> struct ARRAY {
    int count;
    int max;
    T *data;
};
extern ARRAY<AINODE> g_AINodes;                             // 0x680090 (ainode.cpp)

// A plane of a hull of a part of a mesh (0x10 bytes): the normal and the
// distance.
struct HULLPLANE {
    VECTOR n;                                   // +0x00
    int d;                                      // +0x0c
};

// A hull of a part of a mesh (0x60 bytes): a convex volume (kind 1) with
// its box and its planes.
struct PARTHULL {
    int kind;                                   // +0x00, 1: convex
    char unknown04[0x30 - 0x04];
    int minx;                                   // +0x30
    int maxx;                                   // +0x34
    int miny;                                   // +0x38
    int maxy;                                   // +0x3c
    int minz;                                   // +0x40
    int maxz;                                   // +0x44
    int numplanes;                              // +0x48
    HULLPLANE *planes;                          // +0x4c
    char unknown50[0x60 - 0x50];
};

// The hulls and the box of a part of a mesh (MESHPART).
#define PART_NUMHULLS(part) FIELD(part, 0x1c, int)
#define PART_HULLS(part) FIELD(part, 0x20, PARTHULL *)
#define PART_BOX(part) (&FIELD(part, 0x40, int))

// The dot product of the row p of a matrix and v in 22-bit fixed point
// (rounded), with a 64-bit sum.
#pragma warning(disable: 4035)
inline int RowDot22(int *p, VECTOR *v)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(p[0], v->x, p[1], v->y, p[2], v->z, 22, 0x200000);
#else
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
#endif
}
#pragma warning(default: 4035)

extern "C" {
float NodeCover(unsigned short n, OBJECT *obj);              // 0x406da0 (ainode.cpp)
unsigned short FindNearestNode(VECTOR *pos, int maxdist, OBJECT *obj); // 0x406f00 (ainode.cpp)
int Distance(int adx, int ady, int adz);                     // 0x55e6a0
int FindNodePath(OBJECT *obj, unsigned short start, unsigned short goal); // 0x408620 (aipath.cpp)
int FindCoverPath(OBJECT *obj, unsigned short start, OBJECT *threat);     // 0x408a30 (aipath.cpp)
unsigned short PathGoal(OBJECT *obj);                        // 0x408f90 (aipath.cpp)
int VisibleParts(OBJECT *a, OBJECT *b, VECTOR *from, VECTOR *to, int dz, int c, int d); // 0x4c3fa0
}

// The plane of a static object (OBJECT+0x234), copied as one block.
struct PLANE4 {
    int v[4];
};

int g_LastX;                                                 // 0x9651bc, the place of the player
int g_LastY;                                                 // 0x9651c0  in the last frame
int g_LastZ;                                                 // 0x9651c4
int g_Still;                                                 // 0x9651c8, it did not move
int g_StillBob;                                              // 0x9651cc
int g_LastDz;                                                // 0x9651d0
// g_BobOffset: a field of g_PlayerState (player.h)
// g_BobSpeed: a field of g_PlayerState (player.h)
// g_BobPush: a field of g_PlayerState (player.h)

int g_HitUnknown961640;                                      // 0x961640
int g_PartsYaw;                                              // 0x961644
int g_PartsPitch;                                            // 0x961648
int g_Unknown96164c;                                         // 0x96164c
VECTOR g_PartsPos;                                           // 0x961650, the place of the ladder that a soldier touches
int g_HitPlane[4];                                           // 0x96165c
int g_HitObject = -1;                                        // 0x63c064 (.data)

extern OBJECT *g_ObjectsB;                                   // 0x715904
extern int g_NumObjectsB;                                    // 0x70dddc

int g_962270;                                                // 0x962270
int g_965158;                                                // 0x965158, the soldier moved against a part (MoveSoldier)
int g_9651b8;                                                // 0x9651b8, the soldier that moves is the player
int g_962274;                                                // 0x962274
MATRIX g_AimMatrix;                                          // 0x965160
MATRIX g_AimMatrix2;                                         // 0x9651a0
// The point that the gun aims at: g_HeliTarget (scan.cpp).
extern PLACE g_HeliTarget;                                   // 0xa034f8
#define g_AimPoint (g_HeliTarget.pos)                        // 0xa034f8
#define g_AimPoint2 (g_HeliTarget.angle)                     // 0xa03504

// The vertical segment of a test against the parts (0x20 bytes).
struct PARTRAY {
    VECTOR from;                                // +0x00
    int unknown0c;                              // +0x0c
    VECTOR to;                                  // +0x10
    int unknown1c;                              // +0x1c
};

extern "C" {
void PowerupPickup(OBJECT *taker, OBJECT *obj);              // 0x48b560 (powerup.cpp)
void ServerAddLink(DFINT a, int b, DFINT c);                     // 0x4b18f0 (units.cpp)
}

// The push of one hit of a part (MoveSoldier): a push down that is larger
// than the side push is no push; a soldier on the ground (flag 0x2000)
// that is pushed up falls less.
#define PARTPUSH(p, acc) { \
    if ((p).z < 0) { \
        if (abs((p).y) + abs((p).x) < abs((p).z)) { \
            (p).x = 0; \
            (p).y = 0; \
        } \
        (p).z = 0; \
    } \
    if (!inveh) { \
        if ((p).z > 0 && obj->vel.z > -0xa7 && (obj->flags & 0x2000)) { \
            if (abs((p).y) < (p).z && abs((p).x) < (p).z) \
                obj->vel.z = -0xa7; \
            else \
                obj->vel.z -= 0x53; \
        } \
        (acc).x -= (p).x; \
        (acc).y -= (p).y; \
        (acc).z -= (p).z; \
        moved = 1; \
    } \
}

// 0x473600: the move of the soldier obj against the parts near it
// (OBJECT+0x21c, the count +0x220) from the height lo to hi over its feet:
// the push out of the solid parts (tested two times), the powerups and the
// flags that it touches, the damage of the parts (the flags 0x40, 0x80,
// 0x100), the ladders (the flag 1: OBJECT+0x20 0x400000), the push away
// from the other objects when it did not move; the result is the drop to
// the ground under it.
// near: 40 bytes more (registers).
int MoveSoldier(OBJECT *obj, int lo, int hi)
{
    int inveh;
    int turned;
    int flat;
    int net;
    int x0, y0;
    int moved;
    int *parts;
    int h;
    int low;
    int top;
    int r1;
    int m;
    int mode;
    int i;
    int s, c, s2, c2;
    int t;
    int fl;
    int z;
    int dz;
    int hp;
    int rad;
    int lim;
    int dx, dy;
    int ang;
    OBJECT *o;
    OBJDEF *d;
    PARTRAY ray;
    int scale[2];
    VECTOR push;
    VECTOR4 p1;
    VECTOR4 p2;

    inveh = (obj->attach && obj->health > 0) ? 1 : 0;
    turned = ((unsigned int)obj->flags >> 22) & 1;
    flat = obj->flags & 1;
    net = 0;
    if (g_IsHost && g_Multiplayer && flat && obj != g_PlayerState.player)
        net = 4;
    x0 = obj->pos.x;
    y0 = obj->pos.y;
    if (!flat) {
        if ((x0 == obj->aim.x && y0 == obj->aim.y && obj->pos.z == obj->aim.z)
            || obj->unknown164 == 99 || obj->unknown164 == 0x74 || obj->unknown164 == 0x55
            || obj->unknown164 == 1 || obj->unknown164 == 0xf || obj->unknown164 == 2
            || obj->unknown164 == 0x10) {
            unsigned char n = FIELD(obj, 0x217, unsigned char);

            if (n < 13)
                FIELD(obj, 0x217, unsigned char) = n + 1;
            else if (!obj->vel.x && !obj->vel.y) {
                FIELD(obj, 0x217, unsigned char) = ++n;
                if (n > 24)
                    FIELD(obj, 0x217, unsigned char) = 0;
                t = obj->vel.z;
                obj->vel.z = 0;
                obj->pos.z -= t;
                return 0;
            }
        } else
            FIELD(obj, 0x217, unsigned char) = 0;
    }
    if (inveh && !obj->attached->def)
        inveh = 0;
    inveh |= obj->info->flags & 2;
    obj->flags &= 0xfebfffef;
    moved = 0;
    if (obj == g_PlayerState.player) {
        g_PlayerState.player->flags &= ~0x10;
        g_9f371c = 0;
    }
    memset(g_HitPlane, 0, 16);
    g_HitObject = 0;
    g_HitUnknown961640 = 0;
    g_9651b8 = (char)obj->flags & 1;
    push.x = 0;
    push.y = 0;
    push.z = 0;
    if (FIELD(obj, 0x220, int)) {
        parts = FIELD(obj, 0x21c, int *);
        h = hi - lo;
        low = lo >> 4;
        top = (h >> 1) + low;
        m = top * -2 + 0xe000;
        r1 = lo >> 1;
        if (m < 0x1000)
            m = 0x1000;
        if (top < m) {
            r1 -= 0x1000;
            top = m;
        }
        if (FIELD(obj, 0x84, int)) {
            SinCos(FIELD(g_PlayerState.player, 0x84, int), &s, &c);
            t = FixedMul22(s, h) * 3;
            top += abs(t >> 3);
        }
        if (!turned && !net) {
            if (r1 < 0x1800)
                r1 = 0x1800;
            if (top < 0x1800)
                top = 0x1800;
        } else {
            r1 = 0x6200;
            top = 0x6200;
        }
        ray.from.x = obj->pos.x;
        ray.from.y = obj->pos.y;
        ray.to.z = top - low + 0x1000;
        ray.from.z = 0x1000;
        ray.to.x = ray.from.x;
        ray.to.y = ray.from.y;
        scale[0] = r1;
        scale[1] = top;
        if (turned) {
            SinCos(FIELD(obj, 0x64, int), &s, &c);
            SinCos(FIELD(obj, 0x60, int), &s2, &c2);
            t = FixedMul22(ray.from.z, s);
            ray.from.z = FixedMul22(ray.from.z, c);
            ray.from.x += FixedMul22(c2, t);
            ray.from.y += FixedMul22(s2, t);
        }
        ray.to.z += obj->pos.z + lo;
        ray.from.z += obj->pos.z + lo;
        mode = net + flat * 2;
        for (i = 0; i < FIELD(obj, 0x220, int); i++) {
            if (Unknown474330((VECTOR4 *)&ray, scale, 2, (OBJECT *)parts[i], &p1, &fl, mode + turned)) {
                o = (OBJECT *)parts[i];
                d = o->def;
                if (d && (d->flags & 2)) {
                    if (obj->flags & 1)
                        PowerupPickup(obj, o);
                } else if (d && (d->flags & 1))
                    FlagTouch(obj, o);
                else
                    PARTPUSH(p1, push);
            }
            if (g_IsHost) {
                hp = obj->health;
                if ((fl & 0x40) && hp > 0) {
                    obj->health = hp - 1;
                    obj->explosion = (DFINT)obj;
                }
                if ((fl & 0x80) && obj->health > 0) {
                    obj->health -= 6;
                    obj->explosion = (DFINT)obj;
                }
                if ((fl & 0x100) && obj->health > 0) {
                    obj->health -= 50;
                    obj->explosion = (DFINT)obj;
                }
                if (hp > 0 && obj->health <= 0)
                    obj->flags |= 0x2000000;
                if (fl & 0x200) {
                    o = (OBJECT *)parts[i];
                    if (o->def && (o->def->flags & 0x20000) && !g_9f3710 && !g_9dae04 && o && g_IsHost
                        && !(obj->flags & 4) && obj->health > 0 && g_GameType && g_GameType != 4
                        && g_GameType != 9)
                        ServerAddLink((DFINT)o, obj->side, (DFINT)obj);
                }
            }
            if ((fl & 1) && !(obj->flags & 4)
                && (turned || (obj->flags & 1) || (obj->info->flags & 0x400))) {
                z = obj->pos.z;
                dz = g_PartsPos.z - z;
                if (turned)
                    obj->flags |= 0x400000;
                if ((!(obj->flags & 1) || ((dz < 0 || abs(obj->yaw - g_PartsPitch) < 0x2aaaaa80)
                                           && (dz > 0) == (obj->pitch > 0))) && !turned) {
                    obj->pos.x = g_PartsPos.x;
                    obj->pos.y = g_PartsPos.y;
                    scale[1] = 0x6200;
                    scale[0] = 0x6200;
                    obj->flags |= 0x400000;
                    turned = 1;
                    if (dz < 0 && z > g_Sky.water)
                        z -= 0x10000;
                    else
                        z += 0x5000;
                    obj->pos.z = z;
                }
                if (obj->flags & 0x400000) {
                    if (!(obj->flags & 1)) {
                        FIELD(obj, 0x1a4, int) = g_PartsPitch;
                        obj->wantyaw = g_PartsPitch;
                        obj->yaw = g_PartsPitch;
                        FIELD(obj, 0x60, int) = g_PartsPitch;
                    } else {
                        t = (g_PartsPitch - FIELD(obj, 0x60, int) + 8) >> 4;
                        FIELD(obj, 0x60, int) += t;
                        obj->yaw += t;
                    }
                    FIELD(obj, 0x64, int) = g_PartsYaw;
                    SinCos2(g_PartsPitch, &s, &c);
                    obj->pos.x += FixedMul22(c, 0x1000);
                    obj->pos.y += FixedMul22(s, 0x1000);
                    obj->pos.x += (g_PartsPos.x - obj->pos.x + 0x20) >> 6;
                    obj->pos.y += (g_PartsPos.y - obj->pos.y + 0x20) >> 6;
                }
            }
            if (fl & 4)
                obj->flags |= 0x1000000;
            if (fl & 0x10) {
                if (!(obj->flags & 1) || obj != g_PlayerState.player) {
                    if (g_HitUnknown961640 & 2)
                        obj->flags |= 0x10;
                } else {
                    g_9f371c |= g_HitUnknown961640;
                    if (g_HitUnknown961640 & 2) {
                        g_PlayerState.player->flags |= 0x10;
                        obj->flags |= 0x10;
                    }
                }
            }
            if (fl & 0x20)
                ((OBJECT *)parts[i])->func22c((OBJECT *)parts[i], 6, 0);
        }
        if (moved) {
            ray.from.x += push.x;
            ray.from.y += push.y;
            ray.to.x += push.x;
            ray.to.y += push.y;
            p1.x = 0;
            p1.y = 0;
            p1.z = 0;
            moved = 0;
            for (i = 0; i < FIELD(obj, 0x220, int); i++) {
                if (Unknown474330((VECTOR4 *)&ray, scale, 2, (OBJECT *)parts[i], &p2, &fl, mode + turned)
                    && (!(d = ((OBJECT *)parts[i])->def) || (!(d->flags & 2) && !(d->flags & 1))))
                    PARTPUSH(p2, p1);
            }
            if (!moved || (obj->flags & 0x400000)) {
                obj->pos.x += push.x;
                obj->pos.y += push.y;
                obj->pos.z += push.z;
            } else {
                obj->pos.x += (p1.x + push.x) >> 1;
                obj->pos.y += (p1.y + push.y) >> 1;
                obj->pos.z += push.z;
            }
            moved = 1;
        }
    }
    FIELD(obj, 0x234, int) = g_HitPlane[0];
    FIELD(obj, 0x238, int) = g_HitPlane[1];
    FIELD(obj, 0x23c, int) = g_HitPlane[2];
    FIELD(obj, 0x240, int) = g_HitPlane[3];
    if (moved) {
        dy = y0 - obj->pos.y;
        dx = x0 - obj->pos.x;
        FIELD(obj, 0x217, char) = 0;
        if (dy + dx && abs(obj->wantyaw - FIELD(obj, 0x60, int)) < 0x5b05b00) {
            ang = (int)(atan2((double)dy, (double)dx) * RAD2ANGLE);
            if (abs(obj->wantyaw - ang) < 0xaaaaaa0)
                FIELD(obj, 0x211, char)++;
        }
    }
    g_965158 = moved;
    if (!moved && !(obj->flags & 4) && !inveh && obj->unknown164 != 0x6e && obj->unknown164 != 0x6d
        && obj->unknown164 != 0x6c && obj->unknown164 != 0x48 && obj->unknown164 != 0x55) {
        rad = obj->radius;
        o = g_Objects;
        for (i = 0; i < g_NumObjects; i++, o++) {
            if (o->used && !(o->flags & 4) && o != obj) {
                lim = (o->radius + rad) * 30 / 100;
                dx = obj->pos.x - o->pos.x;
                if (abs(dx) <= lim) {
                    dy = obj->pos.y - o->pos.y;
                    if (abs(dy) <= lim && abs(o->pos.z - obj->pos.z - lo) <= lim
                        && (t = Distance(abs(dx), abs(dy), 0)) <= lim) {
                        ang = (int)(atan2((double)dy, (double)dx) * RAD2ANGLE);
                        t = (lim - t) >> 2;
                        SinCos(ang, &s, &c);
                        obj->pos.x += FixedMul22(c, t);
                        obj->pos.y += FixedMul22(s, t);
                    }
                }
            }
        }
    }
    z = obj->pos.z;
    obj->pos.z = (z + 0xfff + lo) & 0xfffff000;
    h = HeightAt(obj, 0, 0, 0, 0x1000, 1);
    obj->pos.z = z;
    return z - h;
}

// 0x474190: turns the player with the keys of the view (+0x100: 0x1000
// left, 0x2000 right, 0x4000 up, 0x8000 down; 0x800 slow) and keeps the
// pitch in -90..90 degrees; then the vehicle that the player is in, and
// the requests of the view flags.
// near: retail also computes keys & 0x20 into esi, which it does not use
// (a dead value: no form of the source keeps it), thus edi is its zero.
// Tried also: walk = keys & 0x20 with a dead use (IOTRACE) after it and at
// the end, and in an if with a dead call.
void PlayerTurnKeys(void)
{
    OBJECT *obj;
    OBJECT *v;
    int keys;
    int step;

    obj = g_PlayerState.player;
    keys = FIELD(obj, 0x100, int);
    if (!(g_DebugFlags & 2)) {
        step = (keys & 0x800) ? 0xffffff : 0x1fffffe;
        if (keys & 0x1000)
            obj->yaw += step;
        if (keys & 0x2000)
            obj->yaw -= step;
        if (keys & 0x4000)
            obj->pitch += step;
        if (keys & 0x8000)
            obj->pitch -= step;
        if ((unsigned)obj->pitch > 0x80000000) {
            if ((unsigned)obj->pitch < 0xc0000000)
                obj->pitch = 0xc0000000;
        } else if ((unsigned)obj->pitch > 0x40000000)
            obj->pitch = 0x40000000;
        v = obj->attached;
        if (v) {
            if (v->def->flags & 0x20)
                EwepAttach(obj, v);
            else if (v->def->flags & 0x40)
                PlaceOnCarrier(obj, v);
        }
    }
    if (g_PlayerState.request20) {
        g_PlayerState.request20 = 0;
        g_PlayerState.flag40 = 0;
        g_PlayerState.flag20 = 1;
    }
    if (g_PlayerState.request40) {
        g_PlayerState.request40 = 0;
        g_PlayerState.flag40 = 1;
        g_PlayerState.flag20 = 0;
    }
    if (g_PlayerState.requestoff) {
        g_PlayerState.requestoff = 0;
        g_PlayerState.flag40 = 0;
        g_PlayerState.flag20 = 0;
    }
}

// 0x4742a0: all the objects of the map that are not static (flag 2) are
// started again.
void ResetObjects(void)
{
    OBJECT *o;
    int i;

    g_962270 = 0;
    g_962274 = 0;
    o = g_Objects;
    for (i = 0; i < g_NumObjects; i++, o++) {
        if (o->used && !(o->flags & 2))
            FindNearObjects(o);
    }
    o = g_ObjectsB;
    for (i = 0; i < g_NumObjectsB; i++, o++) {
        if (o->used && !(o->flags & 2))
            FindNearObjects(o);
    }
}

// 0x4755b0: the push of a hit from pos on obj (C++ linkage, as
// objtype.cpp calls it): flag (the hit animation, OBJECT+0x210) and its
// time (+0x118: less from the side of the shooter src and from behind);
// kind 1 and 4 push it up and away, kind 2 away along the ground, kind 3
// shakes the view of the player (not for the shots of his own side in a
// network game with the session flag 0x200).
// near: retail keeps info in the slot of obj and loads the flags again
// after the store of +0x210 (registers).
void HitImpulse(OBJECT *obj, char flag, unsigned char kind, POINT3 pos, OBJECT *src)
{
    OBJINFO *info;
    int a;
    int m;
    int v;
    int c;
    int s;

    info = obj->info;
    a = (int)(atan2((double)(obj->pos.y - pos.y), (double)(obj->pos.x - pos.x)) * RAD2ANGLE);
    m = 4;
    if (abs(a - obj->yaw) < 0x3fffffc0)
        m = 3;
    if (flag && !(obj->flags & 4)) {
        SOLDIERDATA(obj)->unknown210 = flag;
        if (obj->flags & 1)
            v = 1;
        else if (src->group == obj->group)
            v = (m * 2) >> 2;
        else
            v = (m * 48) >> 2;
        FIELD(obj, 0x118, int) = v;
    }
    switch (kind) {
    case 1:
        if (obj->motion[2] < 0x1000 && !(FIELD(info, 0x34, int) & 2)) {
            SinCos(a, &s, &c);
            if (obj->flags & 4) {
                obj->motion[2] += 0xa00;
                obj->motion[0] += FixedMul22(0x1200, c);
                obj->motion[1] += FixedMul22(0x1200, s);
            } else {
                obj->motion[2] += 0x1400;
                obj->motion[0] += FixedMul22(0x2400, c);
                obj->motion[1] += FixedMul22(0x2400, s);
            }
        }
        break;
    case 2:
        if (abs(obj->motion[1]) + abs(obj->motion[0]) < 0x1000 && !(FIELD(info, 0x34, int) & 2)) {
            SinCos(a, &s, &c);
            if (obj->flags & 4) {
                obj->motion[0] += FixedMul22(0x900, c);
                obj->motion[1] += FixedMul22(0x900, s);
            } else {
                obj->motion[0] += FixedMul22(0x2400, c);
                obj->motion[1] += FixedMul22(0x2400, s);
            }
        }
        break;
    case 3:
        if (obj == g_PlayerState.player) {
            if (src != obj && (src->group != obj->group || src->side != obj->side)) {
                FIELD(&g_PlayerState, 0x198, int) = 0xff;
                g_b635c0 = 0xa000;
                g_b635c4 = ((m << 15) >> 2) / ((m * 310) >> 2);
                return;
            }
            if (g_Multiplayer && (g_GameFlags & 0x200))
                return;
            FIELD(&g_PlayerState, 0x198, int) = 0xff;
            g_b635c0 = 0xa000;
            g_b635c4 = 0x8000 / ((m * 124) >> 2);
        }
        break;
    case 4:
        if (obj->motion[2] < 0x1000 && !(FIELD(info, 0x34, int) & 2)) {
            SinCos(a, &s, &c);
            obj->motion[0] += FixedMul22(0x400, c);
            obj->motion[1] += FixedMul22(0x400, s);
            obj->motion[2] += 0x400;
        }
        break;
    }
}

// 0x4758c0: obj is hit by src (a round of the class 3 makes the view of
// the player shake).
void SoldierHit(OBJECT *obj, char *round, OBJECT *src)
{
    if (round && round[0xc9] == 3 && obj == g_PlayerState.player && FIELD(&g_PlayerState, 0x198, int) < 0x80)
        FIELD(&g_PlayerState, 0x198, int) = 0x80;
    if (obj != src) {
        FIELD(obj, 0x213, char) = 1;
        if (FIELD(obj, 0x1b0, int) < 0x19)
            FIELD(obj, 0x1b0, int) += 10;
        FIELD(obj, 0x1ac, OBJECT *) = src;
    }
}

// 0x475a30: obj turns to the point p.
void FaceTo(OBJECT *obj, VECTOR *p)
{
    obj->wantyaw = (int)(atan2((double)(p->y - obj->pos.y), (double)(p->x - obj->pos.x)) * RAD2ANGLE);
}

// 0x4759c0: obj has no path of AI nodes.
void ResetSoldierPath(OBJECT *obj)
{
    OBJINFO *info;

    info = obj->info;
    UnuseNode(obj);
    FIELD(info, 0x154, short) = 0;
    info->ainode = 0xffff;
    info->lastainode = 0xffff;
    info->pathindex = 0;
    FIELD(info, 0x160, int) = 0;
    FIELD(info, 0x168, int) = 0;
    FIELD(info, 0x16c, int) = 0;
    FIELD(info, 0x170, int) = 0;
    obj->flags &= ~0x400000;
    FIELD(info, 0x178, int) = 0;
}

// 0x472290: the height under pos where a thing falls to: the top of the
// object that the vertical line from pos down to 0 meets first (the
// objects of g_Objects2, then of g_ObjectsB; obj is not tested), or the
// ground (unless noground) when it is higher. *hit is the object.
// near: retail keeps found in a stack slot and the zero in ebx (the
// registers of the arguments of the first search).
int DropHeight(VECTOR *pos, OBJECT *obj, OBJECT **hit, int noground)
{
    int found;
    int best;
    int h;
    int g;
    OBJECT *o;
    VECTOR p;
    HITRAY2 r;

    memset(&r, 0, sizeof(r));
    p = *pos;
    r.start = *pos;
    r.end = *pos;
    found = 0;
    r.end.z = 0;
    if (r.start.x < r.end.x) {
        r.min.x = r.start.x;
        r.max.x = r.end.x;
    } else {
        r.min.x = r.end.x;
        r.max.x = r.start.x;
    }
    if (r.start.y < r.end.y) {
        r.min.y = r.start.y;
        r.max.y = r.end.y;
    } else {
        r.min.y = r.end.y;
        r.max.y = r.start.y;
    }
    if (r.start.z < r.end.z) {
        r.min.z = r.start.z;
        r.max.z = r.end.z;
    } else {
        r.min.z = r.end.z;
        r.max.z = r.start.z;
    }
    r.len = best = pos->z;
    r.to = obj;
    r.fromholder = 0;
    o = 0;
    if (!RayModels(g_Objects2, g_NumObjects2, &r, 0) && r.t < best && r.hit) {
        best = r.t;
        o = &g_Objects2[r.index];
        found = 1;
    }
    if (!RayModels(g_ObjectsB, g_NumObjectsB, &r, 0) && r.t < best && r.hit) {
        best = r.t;
        o = &g_ObjectsB[r.index];
        found = 1;
    }
    if (found)
        h = r.start.z - best;
    else
        h = p.z;
    if (!noground) {
        g = GroundHeight(p.x, p.y);
        if (!o || h < g)
            h = g;
    }
    if (hit)
        *hit = o;
    return h;
}

OBJECT *g_NearObjects[3000];                                 // 0x962278

// The distance of (x, y, z).
static inline int FDist(float x, float y, float z)
{
    return (int)sqrt(x * x + y * y + z * z);
}

// 0x472440: the objects near a soldier (the category 1, 3 or 6 of its
// definition): the list at OBJECT+0x21c (in g_NearObjects, at most 3000 for
// all), its count at OBJECT+0x220.
void FindNearObjects(OBJECT *obj)
{
    int r;
    int d;
    int i;
    int dx, dy, dz;
    OBJECT *o;

    switch (obj->def->category) {
    case 1:
        r = obj->radius + 0x50000;
        break;
    case 3:
    case 6:
        r = obj->radius + 0x20000;
        break;
    default:
        return;
    }
    FIELD(obj, 0x21c, OBJECT **) = &g_NearObjects[g_962274];
    FIELD(obj, 0x220, int) = 0;
    for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
        if (o->used && !(o->flags & 2)) {
            d = o->radius + r;
            if ((dx = abs(o->pos.x - obj->pos.x)) <= d && (dy = abs(o->pos.y - obj->pos.y)) <= d
                && (dz = abs(o->pos.z - obj->pos.z)) <= d && FDist(dx, dy, dz) <= d && o != obj) {
                if (g_962274 >= 3000)
                    return;
                g_NearObjects[g_962274++] = o;
                FIELD(obj, 0x220, int)++;
            }
        }
    }
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (o->used && !(o->flags & 2)) {
            d = o->radius + 0x50000 + r;
            if ((dx = abs(o->pos.x - obj->pos.x)) <= d && (dy = abs(o->pos.y - obj->pos.y)) <= d
                && (dz = abs(o->pos.z - obj->pos.z)) <= d && FDist(dx, dy, dz) <= d && o != obj) {
                if (g_962274 >= 3000)
                    return;
                g_NearObjects[g_962274++] = o;
                FIELD(obj, 0x220, int)++;
            }
        }
    }
}

// 0x472650: the soldier obj (of the server, with OBJECT+0x100 flag
// 0x80000 or 0x100000) touches item: an item that it can carry (OBJDEF
// flag 0x2000); a flag of a base (0xffb, 0xffd: its own side returns it,
// the other side takes it; 0xfff: any side takes it); a base (0x1002,
// 0x1004, 0x1007, 0x1006 for the sides 1..4) where it brings the flag
// that it carries.
// near: retail keeps obj in esi and item in edi (registers). Tried: the
// first test as four ifs, the tests written with == 0.
void FlagTouch(OBJECT *obj, OBJECT *item)
{
    int f;
    int x;
    int y;
    int z;
    OBJECT *h;

    if (!g_IsHost || !(FIELD(obj, 0x100, int) & 0x180000) || !item || (obj->flags & 4))
        return;
    f = obj->flags & 1;
    if (f && !obj->holder && (item->def->flags & 0x2000)) {
        TryTakeObject(obj, item);
        return;
    }
    switch (item->def->kind) {
    case 0xffd:
        if (!f)
            return;
        if (obj->side == 2) {
            x = item->pos.x;
            y = item->pos.y;
            z = item->pos.z;
            if (ReturnFlag(item))
                ServerHit(obj, item, x, y, z);
            return;
        }
        goto take;
    case 0xffb:
        if (!f)
            return;
        if (obj->side == 1) {
            x = item->pos.x;
            y = item->pos.y;
            z = item->pos.z;
            if (ReturnFlag(item))
                ServerHit(obj, item, x, y, z);
            return;
        }
        goto take;
    case 0xfff:
        if (!f)
            return;
take:
        if (!obj->holder) {
            TryTakeObject(obj, item);
            ServerPlayerUnused(obj, item);
            FIELD(obj, 0xf8, int) = 0;
        }
        return;
    case 0x1002:
        if (!f)
            return;
        if (g_GameType != 9 && obj->side != 1)
            return;
        h = obj->holder;
        if (!h)
            return;
        if (!h->def) {
            h->unknown134 = 0;
            obj->holder = 0;
            return;
        }
        if (h->def->kind == 0xffd || h->def->kind == 0xfff)
            ServerPickup(obj, h);
        return;
    case 0x1004:
        if (!f || obj->side != 2)
            return;
        h = obj->holder;
        if (!h)
            return;
        if (!h->def) {
            h->unknown134 = 0;
            obj->holder = 0;
            return;
        }
        if (h->def->kind == 0xffb || h->def->kind == 0xfff)
            ServerPickup(obj, h);
        return;
    case 0x1007:
        if (!f || obj->side != 3)
            return;
        h = obj->holder;
        if (!h)
            return;
        if (!h->def) {
            h->unknown134 = 0;
            obj->holder = 0;
            return;
        }
        if (h->def->kind == 0xfff)
            ServerPickup(obj, h);
        return;
    case 0x1006:
        if (!f || obj->side != 4)
            return;
        h = obj->holder;
        if (!h)
            return;
        if (!h->def) {
            h->unknown134 = 0;
            obj->holder = 0;
            return;
        }
        if (h->def->kind == 0xfff)
            ServerPickup(obj, h);
        return;
    }
}

// 0x472910: the bob of the view of the player when he goes up or down
// (g_BobOffset moves to the push and comes back), and a small bob when he
// stops; then the place of this frame is kept.
void BobView(void)
{
    OBJECT *pl;

    pl = g_PlayerState.player;
    if (g_LastZ) {
        if (!g_BobSpeed) {
            if (g_BobOffset < 0)
                g_BobOffset += 0x20;
            else if (g_BobOffset > 0)
                g_BobOffset -= 0x20;
            if (abs(g_BobOffset) < 0x20)
                g_BobOffset = 0;
        }
        if (!g_BobPush) {
            if (pl->pos.z > g_LastZ)
                g_BobPush = 0x200;
            else if (pl->pos.z < g_LastZ)
                g_BobPush = -0x200;
            else
                goto move;
            if (abs(pl->pos.z - g_LastZ) < 0x2000)
                g_BobPush >>= 3;
        }
        if (g_BobPush < 0 && g_BobOffset < g_BobPush || g_BobPush > 0 && g_BobOffset > g_BobPush) {
            g_BobSpeed = (g_BobSpeed >> 1) + (g_BobSpeed >> 2);
            if (abs(g_BobSpeed) <= 0x10)
                g_BobSpeed = 0;
        } else if (g_BobPush > 0) {
            g_BobSpeed += 0x20;
            if (g_BobSpeed > 0x100)
                g_BobSpeed = 0x100;
        } else if (g_BobPush < 0) {
            g_BobSpeed -= 0x20;
            if (g_BobSpeed < -0x100)
                g_BobSpeed = -0x100;
        }
    move:
        g_BobOffset += g_BobSpeed;
        if (!g_BobSpeed && g_BobOffset)
            g_BobPush = 0;
    }
    if (g_Still && !g_StillBob) {
        g_BobPush = -0x80;
        g_BobSpeed = -8;
        g_StillBob = 1;
    }
    if (g_LastX == pl->pos.x && g_LastY == pl->pos.y)
        g_Still = 1;
    else {
        g_Still = 0;
        g_StillBob = 0;
    }
    g_LastDz = pl->pos.z - g_LastZ;
    g_LastX = pl->pos.x;
    g_LastY = pl->pos.y;
    g_LastZ = pl->pos.z;
}

// The matrix function of a model (MODEL+0x80).
typedef MATRIX *(*MATRIXFN3)(char *mesh, OBJECT *obj, int a);

// obj turns back (once: OBJECT+0x84) and the function returns.
#define TURNBACK(obj) { \
    if (!FIELD(obj, 0x84, int)) { \
        (obj)->motion[0] = -(obj)->motion[0]; \
        (obj)->motion[1] = -(obj)->motion[1]; \
        FIELD(obj, 0x84, int) = 1; \
    } \
    return; \
}

// The dot product of a and b (16.16, in 64 bits).
inline int FixedDot(VECTOR *a, VECTOR *b)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(a->x, b->x, a->y, b->y, a->z, b->z, 16, 0);
#else
    __asm {
        mov esi, a
        mov edi, b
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
        shrd eax, edx, 16
    }
#endif
}

// 0x472ab0: the update of the objects in a frame (frame: its number):
// every 32 frames the lists of the near objects; then (unless the clock
// stops it) the static things, the hulls, the scores, the rounds, the
// vehicles (one in 8 each frame), the doors, the objects of the paths
// (one in 64 each frame), and the objects. (Our name: UpdateObjects;
// gameloop.cpp calls it Unknown472ab0.)
void Unknown472ab0(int frame)
{
    OBJECT *o;
    DOOR *d;
    int i;

    if ((unsigned int)g_962270 >= 0x20) {
        g_962270 = 0;
        g_962274 = 0;
        for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++)
            if (o->used && !(o->flags & 2))
                FindNearObjects(o);
        for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++)
            if (o->used && !(o->flags & 2))
                FindNearObjects(o);
    } else
        g_962270++;
    if (g_Unknown7c72bc || !g_PlayerState.player)
        return;
    if (!g_Unknown7c72c0) {
        for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
            if (!o->used)
                continue;
            if (FIELD(o, 0x114, int) && !--FIELD(o, 0x114, int)) {
                if (g_IsHost)
                    FinishObject(o);
                continue;
            }
            if (o->delay <= 0) {
                FindObjectPlane(o);
                if (o->func22c)
                    o->func22c(o, 0, 0);
            }
            if (o->func224 != (OBJFN)ObjectNop && o->func224) {
                ((void (*)(OBJECT *))o->func224)(o);
                if (o->effect)
                    MoveObjectEffect(o);
                if (g_ShadowDetail > 0 && FIELD(o, 0x15a, unsigned short))
                    UpdateShadow(FIELD(o, 0x15a, unsigned short), o);
            }
            o->delay--;
        }
        UpdateHulls();
        UpdateScoreAvg();
        RenderItemWash();
        MoveRounds();
        UpdateBlasts();
        for (i = frame & 7, o = &g_Objects2[i]; i < g_NumObjects2; i += 8, o += 8) {
            if (!o->used)
                continue;
            if (o->delay <= 0) {
                FindObjectPlane(o);
                if (o->func22c)
                    o->func22c(o, 0, 0);
                else
                    o->delay = 0x3e;
            } else
                o->delay -= 8;
            if (o->def && o->func224 != (OBJFN)ObjectNop && o->func224) {
                ((void (*)(OBJECT *))o->func224)(o);
                if (o->effect)
                    MoveObjectEffect(o);
            }
        }
        for (i = 0, d = g_Doors; i < g_NumDoors; i++, d++)
            UpdateDoorAnim(d);
        for (i = frame & 0x3f, o = &g_PathObjects[i]; i < g_NumPathObjects; i += 0x40, o += 0x40) {
            if (!o->used)
                continue;
            if (o->func22c) {
                if (o->delay <= 0)
                    o->func22c(o, 0, 0);
                else
                    o->delay -= 0x40;
            }
            if (o->func224)
                ((void (*)(OBJECT *))o->func224)(o);
        }
        if (!(frame & 0x3f))
            DecayLinkCosts();
    } else {
        for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++)
            FIELD(o, 0x54, PLACE) = o->place;
    }
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (FIELD(o, 0x228, int) && o->func224 != (OBJFN)ObjectNop)
            continue;
        if (o->func224 != (OBJFN)ObjectNop && o->func224) {
            ((void (*)(OBJECT *))o->func224)(o);
            if (g_ShadowDetail > 0 && FIELD(o, 0x15a, unsigned short))
                UpdateShadow(FIELD(o, 0x15a, unsigned short), o);
            if (FIELD(o, 0x15c, unsigned short))
                SetInstPos(FIELD(o, 0x15c, unsigned short), o);
        }
    }
    UpdateListener();
    if (g_Unknown7c72c0) {
        Hook467a80();
        return;
    }
    g_Unknown9f3730++;
}



// 0x472ea0: obj bounces off the polygon of hit (+0x68: the part, +0x6c:
// the polygon) of the model of other: its velocity is reflected about the
// normal of the polygon (with a loss); without a polygon it turns back
// (once: OBJECT+0x84).
// near: retail keeps other in edx and the mesh of the model in ecx
// (registers). Found: the two tests of +0x84 and +0x80 are separate ifs
// (the order of the TURNBACK copies). Tried: a local for +0x84, the call
// through (*fn). Wave 6 (no change, the same code): locals for +0x84 and
// +0x80 together (tested and passed), an inline function for the choice of
// the model. The only difference is edx/ecx for other and the +0x84 value.
void BounceObject(OBJECT *obj, char *hit, OBJECT *other)
{
    MODEL *model;
    MATRIX *m;
    char *mesh;
    char *poly;
    short *n;
    int part;
    int d;
    VECTOR *vel;
    VECTOR v;


    if (!other)
        return;
    if (!(other->flags & 8) || !(model = (MODEL *)other->unknown2c)) {
        model = other->model;
        if (!model)
            TURNBACK(obj);
    }
    if (!FIELD(model, 0x84, char *))
        TURNBACK(obj);
    if (!FIELD(model, 0x80, MATRIXFN3))
        TURNBACK(obj);
    m = FIELD(model, 0x80, MATRIXFN3)(FIELD(model, 0x84, char *), other, 0);
    part = FIELD(hit, 0x68, int);
    if (part < 0 || part >= FIELD(model, 0x90, GMODEL *)->numparts)
        TURNBACK(obj);
    m += part;
    if (!m)
        TURNBACK(obj);
    mesh = FIELD(FIELD(model, 0x84, char *), 0x4c, char *) + part * 0x80;
    if (!mesh)
        TURNBACK(obj);
    if (FIELD(hit, 0x6c, int) < 0 || FIELD(hit, 0x6c, int) >= FIELD(mesh, 0xc, int))
        TURNBACK(obj);
    poly = FIELD(mesh, 0x10, char *) + FIELD(hit, 0x6c, int) * 0x2c;
    if (!poly)
        TURNBACK(obj);
    n = (short *)(FIELD(mesh, 0x18, char *) + FIELD(poly, 6, short) * 8);
    if (!n)
        TURNBACK(obj);
    v.x = n[0] << 2;
    v.y = n[1] << 2;
    v.z = n[2] << 2;
    TransformDir(m, &v, &v);
    vel = &obj->vel;
    d = FixedDot(&v, &obj->vel);
    vel->x -= FixedMul(FixedMul(v.x, d), 0x15eb8);
    obj->vel.y -= FixedMul(FixedMul(v.y, d), 0x15eb8);
    obj->vel.z -= FixedMul(FixedMul(v.z, d), 0x15eb8);
    vel->x = FixedMul(vel->x, 0xe666);
    obj->vel.y = FixedMul(obj->vel.y, 0xe666);
    obj->vel.z = FixedMul(obj->vel.z, 0xe666);
}

// 0x4730e0: obj is thrown (its velocity +0x6c, and that of the object
// that carries it): it moves to the ground or to the nearest object on its
// way (the vehicles, the static things, the objects), slows down, falls
// and bounces off the objects (OBJECT+0x125: the bounces that are left;
// +0x84 adds one at each hit of an object). At rest it takes the update of
// its definition (OBJDEF+0x12c).
// near: retail keeps the velocity in eax, esi, edi and loads the carrier
// after it (registers).
void ThrownMove(OBJECT *obj)
{
    int hit;
    OBJECT *c;
    OBJECT *o;
    int t;
    VECTOR *pos;
    VECTOR v;
    VECTOR end;
    VECTOR ground;
    HITRAY ray;
    HITRAY best;

    hit = 0;
    o = 0;
    pos = &obj->pos;
    FIELD(obj, 0x54, PLACE) = *(PLACE *)pos;
    if (!obj)
        return;
    v = obj->vel;
    if ((c = obj->carrier) != 0) {
        v.x += c->vel.x;
        v.y += c->vel.y;
        v.z += c->vel.z;
    }
    if (!v.x && !v.y && !v.z) {
        if (FIELD(obj, 0x125, char))
            return;
        if (!obj->def)
            return;
        obj->func224 = FIELD(obj->def, 0x12c, OBJFN);
        return;
    }
    end.x = pos->x + v.x;
    end.y = obj->pos.y + v.y;
    end.z = obj->pos.z + v.z;
    if (MakeRay(&ray, pos, &end, 0))
        return;
    t = ray.len;
    best = ray;
    if (!(obj->flags & 0x10) && TerrainRay(&obj->pos, &ground, t) != 1) {
        obj->vel.x = 0;
        obj->vel.y = 0;
        obj->vel.z = 0;
        FIELD(obj, 0x125, char) = 0;
        obj->pos.z = GroundHeight(obj->pos.x, obj->pos.y) + 0x400;
        return;
    }
    if (!RayObjectParts(g_Objects2, g_NumObjects2, &ray) && ray.t < t) {
        t = ray.t;
        best = ray;
        hit = 1;
        o = &g_Objects2[ray.index];
    }
    if (!RayObjectParts(g_ObjectsB, g_NumObjectsB, &ray) && ray.t < t) {
        t = ray.t;
        best = ray;
        hit = 1;
        o = &g_ObjectsB[ray.index];
    }
    if (!RayObjectParts(g_Objects, g_NumObjects, &ray) && ray.t < t) {
        t = ray.t;
        best = ray;
        hit = 1;
        o = &g_Objects[ray.index];
        if (FIELD(obj, 0x84, int))
            FIELD(obj, 0x125, char)++;
    }
    if (t < ray.len) {
        if (hit && FIELD(obj, 0x125, char) > 0)
            BounceObject(obj, (char *)&best, o);
    } else {
        obj->vel.x = obj->vel.x - FixedMul(obj->vel.x, 0x400);
        obj->vel.y = obj->vel.y - FixedMul(obj->vel.y, 0x400);
        obj->vel.z -= 0x14e;
        if (obj->vel.z < -0xffff)
            obj->vel.z = -0xffff;
        else if (obj->vel.z > 0xfffe)
            obj->vel.z = 0xfffe;
    }
    obj->pos.x = FixedMul(ray.t, ray.dir.x) + ray.end.x;
    obj->pos.y = FixedMul(ray.t, ray.dir.y) + ray.end.y;
    obj->pos.z = FixedMul(ray.t >> 1, ray.dir.z) + ray.end.z;
    obj->flags &= ~0x80000;
    if (hit && FIELD(obj, 0x125, char) > 0 && !--FIELD(obj, 0x125, char)) {
        obj->vel.x = 0;
        obj->vel.y = 0;
        obj->vel.z = 0;
        obj->func224 = FIELD(obj->def, 0x12c, OBJFN);
    }
    if (obj->pos.z <= 0) {
        obj->pos.z = GroundHeight(obj->pos.x, obj->pos.y);
        obj->vel.x = 0;
        obj->vel.y = 0;
        obj->vel.z = 0;
    }
    if (!(g_Frame & 0xf))
        FindObjectPlane(obj);
}

// 0x473490: obj falls (its velocity +0x6c; the gravity takes 0xa7 from
// the vertical speed each frame) to the ground or the object under it. On
// the ground it rests on that object (OBJECT+0x13c) and moves with it.
void FallObject(OBJECT *obj)
{
    int h;
    int f;
    OBJECT *hit;
    VECTOR *pos;
    VECTOR n;
    VECTOR p;

    if (!obj)
        return;
    pos = &obj->pos;
    FIELD(obj, 0x54, PLACE) = *(PLACE *)pos;
    n.x = pos->x + obj->motion[0];
    n.y = obj->pos.y + obj->motion[1];
    n.z = obj->pos.z + obj->motion[2];
    obj->motion[2] -= 0xa7;
    p.x = pos->x;
    p.y = pos->y;
    p.z = pos->z + 0x1000;
    f = obj->flags & 0x10;
    h = DropHeight(&p, obj, &hit, f);
    if (n.z <= h) {
        obj->pos.z = h;
        obj->carrier = hit;
        obj->motion[0] = 0;
        obj->motion[1] = 0;
        obj->motion[2] = 0;
        if (obj->def) {
            switch (obj->def->kind) {
            case 0xffb:
            case 0xffd:
            case 0xfff:
                if (hit)
                    obj->func224 = RideCarrier;
                else
                    obj->func224 = 0;
                break;
            default:
                if (hit && (hit->flags & 4))
                    obj->func224 = RideCarrier2;
                else
                    obj->func224 = RideCarrier;
                break;
            }
        } else
            obj->func224 = 0;
    } else
        obj->pos = n;
    if (obj->unknown12c)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(OBJMATRIX(obj), &obj->place);
    RotateMatrix(OBJMATRIX(obj), FIELD(obj, 0x78, int), FIELD(obj, 0x7c, int), FIELD(obj, 0x80, int));
}

// 1 when one of the spheres pts (n of them, the radii in radius) is in
// the box of the radius of obj.
inline int PointNear(VECTOR4 *p, VECTOR *c, int r)
{
    return abs(p->x - c->x) <= r && abs(p->y - c->y) <= r && abs(p->z - c->z) <= r;
}

inline int SpheresNear(VECTOR4 *pts, int *radius, int n, OBJECT *obj)
{
    int i;

    for (i = 0; i < n; i++) {
        if (PointNear(&pts[i], &obj->pos, obj->radius + radius[i]))
            return 1;
    }
    return 0;
}

// The dot product of a and b in 64 bits, shifted right by 11.
#pragma warning(disable: 4035)
inline int FixedDot11(VECTOR *a, VECTOR *b)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(a->x, b->x, a->y, b->y, a->z, b->z, 11, 0);
#else
    __asm {
        mov esi, a
        mov edi, b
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
        shrd eax, edx, 11
    }
#endif
}
#pragma warning(default: 4035)

// 0x474330: the segment pts (n spheres, the radii in radius) against the
// hulls of the parts of obj: the push out of the solid hulls (*push, 16.16)
// and the flags of the special hulls (*flags: 1 a ladder, its place in
// g_PartsPos and its angles in g_PartsPitch and g_PartsYaw; 4, 8, 0x10 the
// kinds 6, 7, 8 (the last as StaticPartsHit); 0x20 a door node; 0x40,
// 0x80, 0x100 the damage of the kinds 18, 17, 16 in a network game; 0x200
// the kind 10). The parts of the open doors are not tested. mode: 1 a
// player in a network game (the first push only), 2 flat (the kind 19),
// 4 the ladder boxes are larger. The result is 1 when it pushes.
// near: 2963 of 3010 bytes; retail's frame is 0x130, ours 0x110. Wave 6:
// `count` is one variable for the function (-1 once, `start = count` for
// each part), as in StaticPartsHit; the matrix function is called through
// a local. Left: retail keeps a zero register (as StaticPartsHit, see its
// note), the registers and the order of the tests.
int Unknown474330(VECTOR4 *pts, int *radius, int n, OBJECT *obj, VECTOR4 *push, int *flags, int mode)
{
    int doors;
    int ndoors;
    int firstdoor;
    int firstnode;
    int net;
    int result;

    int start;
    int count;
    int i;
    int k;
    int sx;
    int h;
    int p;
    int any;
    int was;
    int r;
    int d;
    int best;
    int second;
    int bi;
    int bi2;
    int hyp;
    MODEL *model;
    MESH *mesh;
    MATRIX *m;
    MESHPART *part;
    PARTHULL *hull;
    int *box;
    VECTOR t;
    VECTOR v;
    VECTOR pa;
    VECTOR pb;
    VECTOR c;
    int sn;
    int cs;
    MATRIX inv;
    MODELMATRIXFN fn;

    doors = 0;
    ndoors = 0;
    firstdoor = 0;
    firstnode = 0;
    net = (g_IsHost && g_Multiplayer) ? 1 : 0;
    *flags = 0;
    push->x = 0;
    push->y = 0;
    push->z = 0;
    push->unknown0c = 0;
    if (!obj)
        return 0;
    if (!obj->radius)
        return 0;
    if (!SpheresNear(pts, radius, n, obj))
        return 0;
    if (!(obj->flags & 8) || !(model = FIELD(obj, 0x2c, MODEL *)))
        model = obj->model;
    if (!model)
        return 0;
    mesh = model->mesh;
    if (!mesh)
        return 0;
    if (!FIELD(mesh, 0x60, int))
        return 0;
    fn = model->matrix;
    m = fn(mesh, obj, 0);
    if (!m)
        return 0;
    result = 0;
    if (obj->def->category == 5)
        obj->unknown18c = 0;
    if (!g_9651b8 && obj->def->category == 5 && (ndoors = obj->def->numdoors) != 0) {
        firstnode = obj->def->firstnode;
        firstdoor = obj->firstdoor;
        doors = 1;
    }
    count = -1;
    part = mesh->parts;
    for (i = 0; i < mesh->numparts; i++, part++, m++) {
        any = 0;
        if (!PART_NUMHULLS(part))
            continue;
        if (doors && i - firstnode >= 0 && i - firstnode < ndoors
            && (g_Doors[firstdoor + i - firstnode].state == 2 || g_Doors[firstdoor + i - firstnode].state == 1))
            continue;
        if (m->m[15] & 1)
            continue;
        InvertMatrix(m, &inv);
        pa.x = 0;
        pa.y = 0;
        pa.z = 0;
        pb.x = 0;
        pb.y = 0;
        pb.z = 0;
        start = count;
        for (k = 0; k < n; k++) {
            was = any;
            r = radius[k];
            v.x = pts[k].x + inv.m[3];
            v.y = pts[k].y + inv.m[7];
            v.z = inv.m[11] + pts[k].z;
            t.x = RowDot22(inv.m, &v);
            t.y = RowDot22(inv.m + 4, &v);
            t.z = RowDot22(inv.m + 8, &v);
            box = PART_BOX(part);
            if (t.x - r > box[1] || r + t.x < box[0] || t.y - r > box[3] || r + t.y < box[2]
                || t.z - r > box[5] || r + t.z < box[4])
                continue;
            count = start;
            hull = PART_HULLS(part);
            for (h = 0; h < PART_NUMHULLS(part); h++, hull++) {
                if (hull->kind == 8)
                    count++;
                if ((mode & 5) && hull->kind == 4) {
                    if (t.x - r - 0x8000 > hull->maxx || r + t.x + 0x8000 < hull->minx
                        || t.y - r - 0x8000 > hull->maxy || r + t.y + 0x8000 < hull->miny
                        || t.z - r - 0x8000 > hull->maxz || r + t.z + 0x8000 < hull->minz)
                        continue;
                    best = 0xc0000000;
                    second = 0xc0000000;
                    bi = 0;
                    bi2 = 0;
                    for (p = 0; p < hull->numplanes; p++) {
                        d = FixedDot11(&hull->planes[p].n, &t) + ((hull->planes[p].d - r - 0x8000) << 5);
                        if (d >= 0)
                            goto next;
                        if (d > best) {
                            best = d;
                            bi = p;
                        }
                    }
                } else {
                    if (t.x - r > hull->maxx || r + t.x < hull->minx || t.y - r > hull->maxy
                        || r + t.y < hull->miny || t.z - r > hull->maxz || r + t.z < hull->minz)
                        continue;
                    best = 0xc0000000;
                    second = 0xc0000000;
                    bi = 0;
                    bi2 = 0;
                    for (p = 0; p < hull->numplanes; p++) {
                        d = FixedDot11(&hull->planes[p].n, &t) + ((hull->planes[p].d - r) << 5);
                        if (d >= 0)
                            goto next;
                        if (d > best) {
                            second = best;
                            bi2 = bi;
                            best = d;
                            bi = p;
                        } else if (d > second) {
                            second = d;
                            bi2 = p;
                        }
                    }
                }
                if (hull->kind == 4) {
                    *flags |= 1;
                    g_PartsPos.x = ((hull->maxx - hull->minx) >> 1) + hull->minx;
                    c.x = g_PartsPos.x;
                    g_PartsPos.y = ((hull->maxy - hull->miny) >> 1) + hull->miny;
                    c.y = g_PartsPos.y;
                    g_PartsPos.z = t.z;
                    c.z = hull->maxz - 0x10000;
                    TransformDir(m, &g_PartsPos, &g_PartsPos);
                    TransformDir(m, &c, &c);
                    g_PartsPos.z = c.z;
                    g_PartsPos.x += obj->pos.x;
                    g_PartsPos.y += obj->pos.y;
                    g_PartsPos.z += obj->pos.z;
                    hyp = (int)sqrt((float)hull->planes[0].n.x * hull->planes[0].n.x
                                    + (float)hull->planes[0].n.y * hull->planes[0].n.y);
                    g_PartsPitch = obj->yaw - (int)(atan2((double)-hull->planes[0].n.y,
                                                          (double)-hull->planes[0].n.x) * -RAD2ANGLE);
                    g_PartsYaw = obj->pitch - (int)(atan2((double)hull->planes[0].n.z, (double)hyp) * -RAD2ANGLE);
                    SinCos2(g_PartsPitch, &sn, &cs);
                    g_PartsPos.x -= FixedMul22(cs, 0x6000);
                    g_PartsPos.y -= FixedMul22(sn, 0x6000);
                } else if (hull->kind == 6)
                    *flags |= 4;
                else if (hull->kind == 7)
                    *flags |= 8;
                else if (hull->kind == 8) {
                    *flags |= 0x10;
                    if (obj->def->category == 5) {
                        g_HitUnknown961640 |= FIELD(hull, 0x04, int) ^ 6;
                        if (g_HitObject != -1 && g_HitObject < 4 && count < 16)
                            g_HitPlane[g_HitObject++] = (((obj - g_Objects2) & 0xfff) * 0x100 + (i & 0x1f)) << 12;
                    }
                } else if (hull->kind == 9) {
                    *flags |= 0x20;
                    obj->unknown18c |= 1 << (i - obj->def->firstnode);
                } else if (hull->kind == 16 && net)
                    *flags |= 0x100;
                else if (hull->kind == 17 && net)
                    *flags |= 0x80;
                else if (hull->kind == 18 && net)
                    *flags |= 0x40;
                else if (hull->kind == 10)
                    *flags |= 0x200;
                else if (hull->kind == 5)
                    any = 1;
                else if (hull->kind != 19 || (mode & 2)) {
                    if (was && (mode & 1))
                        continue;
                    if ((r << 5) + second > 0 && !(mode & 1)) {
                        pb.x += FixedMul(best, hull->planes[bi2].n.x);
                        pb.y += FixedMul(best, hull->planes[bi2].n.y);
                        pb.z += FixedMul(best, hull->planes[bi2].n.z);
                    }
                    any = 1;
                    pa.x += FixedMul(best, hull->planes[bi].n.x);
                    pa.y += FixedMul(best, hull->planes[bi].n.y);
                    pa.z += FixedMul(best, hull->planes[bi].n.z);
                }
            next:
                ;
            }
        }
        if (any) {
            TransformDir(m, &pa, &pa);
            push->x += pa.x;
            push->y += pa.y;
            push->z += pa.z;
            if (abs(pb.y) + abs(pb.z) + abs(pb.x)) {
                TransformDir(m, &pb, &pb);
                if (abs(push->x) < abs(pb.x))
                    push->x += pb.x;
                if (abs(push->y) < abs(pb.y))
                    push->y += pb.y;
            }
            result = 1;
        }
    }
    push->x = (push->x + 0x10) >> 5;
    push->y = (push->y + 0x10) >> 5;
    push->z = (push->z + 0x10) >> 5;
    return result;
}

// 0x474f00: the spheres pts (n of them, the radii in radius) against the
// hulls of the kind 8 of the static object obj (category 5): the result is
// 1 when a sphere is in one. The flags of the hull (+0x04, xor 6) go into
// g_HitUnknown961640, and the first four hits into g_HitPlane (the object,
// the part and the hull as one number).
// near (1187 of 1178 bytes, 425 of 425 instructions, retail's frame). Wave 6
// fixed: `count` is one variable for the whole function (it starts at -1 and
// each part starts from the value that the part before it left; the source
// had a constant -1 for each part); the box of the part is read through the
// macro at each use (retail's pointer base +0x40); the matrix function is in
// a local (`call *%eax`). What is left, in this order:
// 1. The zero register. Retail has `xor %ebx,%ebx` directly after the choice
//    of the model, and then uses ebx for `!model`, `!mesh`, the 0x60 test,
//    the argument 0, `!m`, `numparts <= 0`, `hit = 0` and `i = 0` (and each
//    early return has its own `xor %eax,%eax`). Ours has immediates. A zero
//    store at that place (`hit = 0;` or `i = 0;` before `if (!model)`) gives
//    all of retail's code but puts that store there; retail has the stores
//    of hit and i before the loop. These do NOT give it: `model = 0` first or
//    in an else branch, a dead `hit = 0` or a never-read local there, a
//    zero local as the argument of the call, an inline function for the
//    tests with the 0 as a parameter, `for (hit = i = 0; ...)`.
//    Unknown474330 has the same `xor` at the same place in retail.
// 2. The order of the six hoisted `lea` of the RowDot22 arguments before
//    the loop of k: retail has v, row for each call in turn (b1 a1 b2 a2 b3
//    a3), ours b1 a1 a2 b2 b3 a3; then pts, radius, n (ours radius, n, pts).
//    The registers of the loop body follow from this (retail: x in ecx, y in
//    edx, pts.z in esi before inv.m[11]; t.x stays in ecx for the hull
//    loop). The other order of RowDot22's parameters, `&inv.m[4]`, locals
//    for the three coordinates and `v.z` in two statements do not change it.
// 3. SpheresNear: retail loads radius[i] before obj->radius. An inline
//    function for the three compares with `obj->radius + radius[i]` as its
//    argument gave this order one time; the order changes with other,
//    unrelated edits of this function.
int StaticPartsHit(VECTOR4 *pts, int *radius, int n, OBJECT *obj)
{
    int i;
    MODEL *model;
    MESH *mesh;
    MODELMATRIXFN fn;
    MATRIX *m;
    int hit;
    MESHPART *part;
    int k;
    int sx;

    int start;
    int r;
    int h;
    int count;
    PARTHULL *hull;
    int p;
    VECTOR v;
    VECTOR t;
    MATRIX inv;

    if (!obj)
        return 0;
    if (obj->def->category != 5)
        return 0;
    if (!SpheresNear(pts, radius, n, obj))
        return 0;
    if (!(obj->flags & 8) || !(model = FIELD(obj, 0x2c, MODEL *)))
        model = obj->model;
    if (!model)
        return 0;
    mesh = model->mesh;
    if (!mesh)
        return 0;
    if (!FIELD(mesh, 0x60, int))
        return 0;
    fn = model->matrix;
    m = fn(mesh, obj, 0);
    if (!m)
        return 0;
    hit = 0;
    count = -1;
    part = mesh->parts;
    for (i = 0; i < mesh->numparts; i++, part++, m++) {
        if (!PART_NUMHULLS(part) || (m->m[15] & 1))
            continue;
        InvertMatrix(m, &inv);
        start = count;
        for (k = 0; k < n; k++) {
            v.x = pts[k].x + inv.m[3];
            v.y = pts[k].y + inv.m[7];
            v.z = inv.m[11] + pts[k].z;
            t.x = RowDot22(inv.m, &v);
            t.y = RowDot22(inv.m + 4, &v);
            t.z = RowDot22(inv.m + 8, &v);
            r = radius[k];
            if (t.x - r > PART_BOX(part)[1] || r + t.x < PART_BOX(part)[0]
                || t.y - r > PART_BOX(part)[3] || r + t.y < PART_BOX(part)[2]
                || t.z - r > PART_BOX(part)[5] || r + t.z < PART_BOX(part)[4])
                continue;
            count = start;
            hull = PART_HULLS(part);
            for (h = 0; h < PART_NUMHULLS(part); h++, hull++) {
                if (hull->kind != 8)
                    continue;
                count++;
                if (t.x - r > hull->maxx || r + t.x < hull->minx || t.y - r > hull->maxy
                    || r + t.y < hull->miny || t.z - r > hull->maxz || r + t.z < hull->minz)
                    continue;
                for (p = 0; p < hull->numplanes; p++)
                    if (hull->planes[p].d - r + FixedDot(&hull->planes[p].n, &t) >= 0)
                        break;
                if (p < hull->numplanes)
                    continue;
                if (obj->def->category == 5) {
                    g_HitUnknown961640 |= FIELD(hull, 0x04, int) ^ 6;
                    if (g_HitObject != -1 && g_HitObject < 4 && count < 16)
                        g_HitPlane[g_HitObject++] = (((obj - g_Objects2) & 0xfff) * 0x100 + (i & 0x1f)) << 12;
                }
                hit = 1;
            }
        }
    }
    return hit;
}

// 0x4753a0: the plane (four ints) of the static object (category 5) that
// pos hits, and its number.
void FindStaticHit(VECTOR *pos, int *plane, int *hit)
{
    int i;
    OBJECT *o;
    PLANERAY r;

    r.pos = *pos;
    r.dist = 0x8000;
    memset(g_HitPlane, 0, sizeof(g_HitPlane));
    g_HitObject = 0;
    g_HitUnknown961640 = 0;
    o = g_Objects2;
    for (i = 0; i < g_NumObjects2; i++, o++)
        if (o->def && o->def->category == 5)
            StaticPartsHit((VECTOR4 *)&r, &r.dist, 1, o);
    memcpy(plane, g_HitPlane, sizeof(g_HitPlane));
    *hit = g_HitObject;
}

// 0x475460: the plane of the static object (category 5) under obj
// (OBJECT+0x234; a static object takes its own, +0x190) and the flag 0x10
// of obj when the hit has the flag 2. For the player, the flags of the hit
// also go into 0x9f371c.
// near: retail has obj in edi and o in esi (ours: the reverse, and edi
// saved late), and the scratch registers after the test of the category
// are one step earlier (eax for unknown190; ecx, edx for the two lea).
// Found: `r.pos = obj->pos` gives retail's esi/edi but a lea for the
// copy. Tried (no change): the null test as a block, the order of the
// declarations, the loop as while / with an index / with o in the for,
// continue forms, the player in a local, a pointer to flags, r as two
// locals or an int array, memcpy for the plane, the last if/else the
// other way round.
void FindObjectPlane(OBJECT *obj)
{
    int i;
    OBJECT *o;
    PLANERAY r;

    if (!obj)
        return;
    r.pos.x = obj->pos.x;
    r.pos.y = obj->pos.y;
    r.pos.z = obj->pos.z;
    memset(g_HitPlane, 0, sizeof(g_HitPlane));
    g_HitObject = 0;
    obj->flags &= ~0x10;
    r.dist = 0x8000;
    if (obj == g_PlayerState.player) {
        g_9f371c &= ~0x3e;
        g_PlayerState.player->flags &= ~0x10;
        g_9f371c = 0;
    }
    g_HitUnknown961640 = 0;
    o = g_Objects2;
    for (i = 0; i < g_NumObjects2; i++, o++) {
        if (o != obj && o->def && o->def->category == 5) {
            if (obj->def && obj->def->category == 5)
                g_HitPlane[0] = obj->unknown190;
            else
                StaticPartsHit((VECTOR4 *)&r, &r.dist, 1, o);
        }
    }
    FIELD(obj, 0x234, PLANE4) = *(PLANE4 *)g_HitPlane;
    if (obj == g_PlayerState.player) {
        g_9f371c |= g_HitUnknown961640;
        if (g_HitUnknown961640 & 2)
            g_PlayerState.player->flags |= 0x10;
    } else if (g_HitUnknown961640 & 2)
        obj->flags |= 0x10;
}

// 0x475920: obj is attached to the static thing with the path id id, at
// its user point "attach" (the last one); 0 detaches it.
// near: retail keeps the name pointer in the slot of id and j in ebx.
// Retail also tests j < numpoints before the loop, sets the start of name
// after that test, and adds 0x30 to name after the load of numpoints.
// Tried: IOTRACE(&name) (gives ebx and the slot, 3 bytes shorter); a
// do-while in an if; name computed from j; char *volatile name; the
// increments in the other order; obj->unknown1e0 = j in the else.
// Wave 5: id used again for the name gives the same code as name. With
// IOTRACE(&id) the name is in the slot of id as in retail (153 bytes): then
// retail loads it again at the top of the loop, and adds 0x30 after the
// load of numpoints; a cast `*(char **)&id` is folded, a volatile cast
// gives other code.
void AttachTo(OBJECT *obj, int id)
{
    int j;
    int i;
    OBJECT *o;
    MODEL *m;
    char *name;

    j = 0;
    if (id) {
        o = g_ObjectsB;
        for (i = 0; i < g_NumObjectsB; i++, o++) {
            if (o->pathid == id) {
                m = o->model;
                for (name = (char *)m->points + 0x20; j < m->numpoints; j++, name += 0x30) {
                    if (!_stricmp(name, "attach")) {
                        FIELD(obj, 0x20c, char) = (char)j + 1;
                        obj->unknown1e0 = (DFINT)o;
                    }
                }
                return;
            }
        }
    } else
        obj->unknown1e0 = 0;
}

// The stance of the animation anim of a soldier: 1 crouched, 2 and 3 the
// others; 0 standing.
inline int AnimStance(int anim)
{
    if (anim == 0x2c || anim == 0x66 || anim == 0x20 || anim == 0x1f || anim == 0x21 || anim == 0x53
        || anim == 0x47 || anim == 0x49 || anim == 0x6d || anim == 0x30)
        return 1;
    if (anim == 0x52)
        return 2;
    if (anim == 0x24 || anim == 0x67 || anim == 0x4e || anim == 0x4a || anim == 0x57 || anim == 0x58)
        return 3;
    return 0;
}

// The direction of (x, y) on the ground: (x, y, 0) of the length 1, or
// zero.
inline void FlatDir(VECTOR *v, int x, int y)
{
    float fx;
    float fy;
    int l;

    fy = (float)y;
    fx = (float)x;
    l = (int)sqrt(fx * fx + fy * fy);
    if (l) {
        v->x = FixedDiv(x, l);
        v->y = FixedDiv(y, l);
        v->z = FixedDiv(0, l);
    } else {
        v->z = 0;
        v->y = 0;
        v->x = 0;
    }
}

// 0x475a70: the speed (0 to max) of obj along its path: its next node
// (OBJINFO+0x15c) or the goal of the path. It is 0 when the node is behind
// obj (then the flag 0x100000), less in a turn and more on a straight
// line; 1 when the next node is under obj. -1 for an object with the flag
// 4.
// near: retail keeps speed in the slot of obj; registers.
int PathSpeed(OBJECT *obj, int max)
{
    OBJINFO *info;
    int i;
    int speed;
    unsigned short cur;
    unsigned short next;
    unsigned int d;
    VECTOR v1;
    VECTOR v2;

    info = obj->info;
    if (obj->flags & 4)
        return -1;
    i = OBJINDEX(obj);
    speed = max;
    if (info->pathindex > 0) {
        cur = FindNearestNode(&obj->pos, 0x80000, obj);
        next = FIELD(&g_ObjPaths[i], 0x08, unsigned short *)[info->pathindex];
        if (next == 0xffff || next >= g_AINodes.count)
            return speed;
        speed = AnimStance(FIELD(obj, 0x164, int)) + 1;
        if (max < speed)
            speed = max;
        obj->wantyaw = (int)(atan2((double)(g_AINodes.data[next].y - obj->pos.y), (double)(g_AINodes.data[next].x - obj->pos.x)) * RAD2ANGLE);
        if (Distance(abs(g_AINodes.data[next].x - g_AINodes.data[cur].x), abs(g_AINodes.data[next].y - g_AINodes.data[cur].y), abs(g_AINodes.data[next].z - g_AINodes.data[cur].z)) < 0x10000 && info->pathindex == 0)
            speed = 0;
        FlatDir(&v1, g_AINodes.data[next].x - obj->pos.x, g_AINodes.data[next].y - obj->pos.y);
        FlatDir(&v2, g_AINodes.data[cur].x - obj->pos.x, g_AINodes.data[cur].y - obj->pos.y);
        d = (int)(atan2((double)(g_AINodes.data[next].y - obj->pos.y), (double)(g_AINodes.data[next].x - obj->pos.x)) * RAD2ANGLE) - FIELD(obj, 0x60, int);
        if (d > 0x38000000 && d < 0xc8000000) {
            obj->flags |= 0x100000;
            speed = 0;
        } else {
            obj->flags &= ~0x100000;
            if (FixedMul(v1.x, v2.x) + FixedMul(v1.y, v2.y) + FixedMul(v1.z, v2.z) < 0xc000
                && (d < 0x10000000 || d > 0xf0000000))
                speed = speed < max ? speed + 1 : max;
        }
        if (next < g_AINodes.count) {
            Distance(abs(g_AINodes.data[next].x - obj->pos.x), abs(g_AINodes.data[next].y - obj->pos.y), abs(g_AINodes.data[next].z - obj->pos.z));
            if (obj->pos.z - g_AINodes.data[cur].z > abs(obj->pos.z - g_AINodes.data[cur].z) >> 1)
                speed = 1;
        }
        return speed;
    }
    d = Distance(abs(g_ObjPaths[i].pos.x - obj->pos.x), abs(g_ObjPaths[i].pos.y - obj->pos.y),
                 abs(g_ObjPaths[i].pos.z - obj->pos.z));
    switch (max) {
    case 3:
        speed = 3;
        if ((int)d > 0x18000)
            break;
    case 2:
        speed = 2;
        if ((int)d > 0x18000)
            break;
    case 1:
        speed = 1;
    }
    d = (int)(atan2((double)(g_ObjPaths[i].pos.y - obj->pos.y), (double)(g_ObjPaths[i].pos.x - obj->pos.x))
              * RAD2ANGLE) - FIELD(obj, 0x60, int);
    if (d > 0x38000000 && d < 0xc8000000) {
        obj->flags |= 0x100000;
        speed = 0;
        return speed;
    }
    obj->flags &= ~0x100000;
    return speed;
}

// The distance of p from the node a on the ground.
inline int NodeFlatDist(AINODE *a, VECTOR *p)
{
    int dz = 0;

    return Distance(abs(p->x - a->x), abs(p->y - a->y), abs(dz));
}

extern "C" {
void AddLinkCost(unsigned short a, unsigned short b, int cost); // 0x4094d0 (aipath.cpp)
int NodeRadius(unsigned short node);                         // 0x406d70 (ainode.cpp)
int FindNodeLink(unsigned short a, unsigned short b);        // 0x407470 (ainode.cpp)
unsigned char NodeLinkFlags(unsigned short n, int link);     // 0x4074d0 (ainode.cpp)
int MoveState(OBJECT *obj, int *state);
}

// The count and the nodes of the path of an object.
#define PATH_COUNT(p) FIELD(p, 0x00, int)
#define PATH_NODES(p) FIELD(p, 0x08, unsigned short *)

// The animation of a move at the speed speed (-1: the one it has).
#define MOVEANIM(speed) { \
    switch (speed) { \
    case 1: \
        *state = 0x2c; \
        return 1; \
    case 2: \
        *state = 0x52; \
        return 1; \
    case 3: \
        *state = 0x24; \
        return 1; \
    case -1: \
        *state = FIELD(obj, 0x164, int); \
        return 1; \
    case 0: \
    default: \
        *state = 1; \
        return 1; \
    } \
}

// 0x475f60: the move of obj along its path (g_ObjPaths) with the
// animation *state: a stuck soldier (OBJECT+0x211) adds a cost to the link
// and loses its path; a jump over a link (OBJINFO+0x178: 1 to the node
// +0x17c, 2 the turn to +0x17e, 3 the jump, 4..7 in the air, 8 again);
// else the next node that it sees (OBJINFO+0x15c counts down), the flags of
// the link (+0x154: 1 a jump, 8 a ladder), the yaw it wants and the speed
// of the animation. The result is 1.
// near: registers; the two tails of the speed are one block in retail.
int MoveState(OBJECT *obj, int *state)
{
    OBJINFO *info;
    int stance;
    unsigned int i;
    unsigned short n;
    unsigned short to;
    int dist;
    int speed;
    int k;
    int sx;
    int j;
    int p;
    int see;
    int d;
    int margin;
    unsigned char f;
    unsigned short prev;
    AINODE *a;
    VECTOR *pos;
    int dx, dy;
    int ax, ay, az;
    int t;

    info = obj->info;
    stance = AnimStance(*state);
    i = OBJINDEX(obj);
    if (FIELD(obj, 0x211, char)) {
        AddLinkCost(FindNearestNode(&obj->pos, 0x80000, obj),
                    PATH_NODES(&g_ObjPaths[i])[info->pathindex], 0x1900000);
        FIELD(obj, 0x211, char) = 0;
        g_ObjPaths[i].valid = 0;
        return 1;
    }
    if (FIELD(info, 0x178, int)) {
        a = &g_AINodes.data[FIELD(info, 0x17c, unsigned short)];
        dist = Distance(abs(a->x - obj->pos.x), abs(a->y - obj->pos.y), abs(a->z - obj->pos.z));
        n = FindNearestNode(&obj->pos, 0x80000, obj);
        switch (FIELD(info, 0x178, int)) {
        case 1:
            info->pathindex = 0;
            g_ObjPaths[i].valid = 0;
            if (!FindNodePath(obj, n, FIELD(info, 0x17c, unsigned short))) {
                FIELD(info, 0x154, short) &= ~1;
                FIELD(info, 0x178, int) = 0;
                FIELD(info, 0x17c, unsigned short) = 0xffff;
                FIELD(info, 0x17e, unsigned short) = 0xffff;
            }
            a = &g_AINodes.data[FIELD(info, 0x17c, unsigned short)];
            obj->wantyaw = (int)(atan2((double)(a->y - obj->pos.y), (double)(a->x - obj->pos.x)) * RAD2ANGLE);
            d = FIELD(obj, 0x60, int) - obj->wantyaw;
            if ((d <= 0x30000000 || (unsigned int)d >= 0xd0000000)
                && (unsigned int)dist < (unsigned int)NodeRadius(FIELD(info, 0x17c, unsigned short)) >> 1)
                FIELD(info, 0x178, int) = 2;
            if (FIELD(info, 0x178, int) != 2)
                break;
        case 2:
            a = &g_AINodes.data[FIELD(info, 0x17e, unsigned short)];
            obj->wantyaw = (int)(atan2((double)(a->y - obj->pos.y), (double)(a->x - obj->pos.x)) * RAD2ANGLE);
            d = FIELD(obj, 0x60, int) - obj->wantyaw;
            if ((d <= 0x20000000 || (unsigned int)d >= 0xe0000000)
                && (unsigned int)dist > (unsigned int)(NodeRadius(FIELD(info, 0x17c, unsigned short)) * 2) / 3)
                FIELD(info, 0x178, int) = 3;
            if (FIELD(info, 0x178, int) != 3)
                break;
        case 3:
            a = &g_AINodes.data[FIELD(info, 0x17e, unsigned short)];
            dx = a->x - obj->pos.x;
            dy = a->y - obj->pos.y;
            d = Distance(abs(dx), abs(dy), abs(0));
            obj->flags |= 0x2000;
            t = 0x4000;
            obj->vel.x += FixedDiv(FixedMul(dx, t), d);
            obj->vel.y += FixedDiv(FixedMul(dy, t), d);
            obj->vel.z = 0x1e00;
            FIELD(info, 0x178, int) = 4;
            *state = 0x73;
            return 1;
        case 4:
            if (n != FIELD(info, 0x17c, unsigned short)) {
                FIELD(info, 0x154, short) &= ~1;
                FIELD(info, 0x178, int) = 0;
                FIELD(info, 0x17c, unsigned short) = 0xffff;
                FIELD(info, 0x17e, unsigned short) = 0xffff;
                g_ObjPaths[i].valid = 0;
                break;
            }
        case 5:
        case 6:
        case 7:
            if (!(obj->flags & 0x2000))
                FIELD(info, 0x178, int)++;
            break;
        case 8:
            FIELD(info, 0x178, int) = 2;
            break;
        }
        MOVEANIM(stance);
    }
    n = FindNearestNode(&obj->pos, 0x80000, obj);
    if (n != 0xffff) {
        if (n >= g_AINodes.count)
            goto have;
        a = &g_AINodes.data[n];
        if (NodeFlatDist(a, &obj->pos) <= (a->radius + 8) << 12 && abs(obj->pos.z - a->z) <= 0x10000)
            goto have;
        n = 0xffff;
    }
    if (info->ainode != 0xffff) {
        a = &g_AINodes.data[info->ainode];
        if (NodeFlatDist(a, &obj->pos) <= a->radius << 13 && abs(obj->pos.z - a->z) <= 0x10000)
            n = info->ainode;
    }
have:
    if (info->ainode != n) {
        info->lastainode = info->ainode;
        info->ainode = n;
    }
    pos = &g_ObjPaths[i].pos;
    to = FindNearestNode(pos, 0x80000, 0);
    if (to != 0xffff && to < g_AINodes.count) {
        a = &g_AINodes.data[to];
        if (NodeFlatDist(a, pos) > a->radius << 13 || abs(pos->z - a->z) > 0x14000)
            to = 0xffff;
    }
    if (n == to && n != 0xffff && n < g_AINodes.count && to != 0xffff && to < g_AINodes.count) {
        if (FIELD(info, 0x160, int))
            goto direct;
        speed = PathSpeed(obj, stance);
        if (speed > 0 || Distance(abs(obj->pos.x - pos->x), abs(obj->pos.y - pos->y), abs(obj->pos.z - pos->z)) > 0x10000)
            obj->wantyaw = (int)(atan2((double)(pos->y - obj->pos.y), (double)(pos->x - obj->pos.x)) * RAD2ANGLE);
        MOVEANIM(speed);
    }
    if (FIELD(info, 0x160, int) || !g_ObjPaths[i].valid)
        goto direct;
    k = info->pathindex;
    margin = -0x2000;
    if (PATH_COUNT(&g_ObjPaths[i]) - 1 == k)
        margin = 0x2000;
    a = &g_AINodes.data[PATH_NODES(&g_ObjPaths[i])[k]];
    if (NodeFlatDist(a, &obj->pos) <= (a->radius << 12) + margin && abs(obj->pos.z - a->z) <= 0x14000)
        info->pathindex = k - 1;
    d = 0;
    see = 1;
    j = PATH_COUNT(&g_ObjPaths[i]) - 1;
    if (j >= info->pathindex)
        j = info->pathindex;
    p = (short)j;
    if (info->pathindex >= 0)
        FIELD(info, 0x154, short) = NodeLinkFlags(n, FindNodeLink(n, PATH_NODES(&g_ObjPaths[i])[info->pathindex]));
    else
        FIELD(info, 0x154, short) = 0;
    if (!(FIELD(info, 0x154, short) & 9)) {
        p = info->pathindex;
        while (p > 0) {
            see = 0;
            if (VisibleParts(obj, 0, &obj->pos, (VECTOR *)&g_AINodes.data[PATH_NODES(&g_ObjPaths[i])[p]], 0x8000, 1, 0))
                see = 1;
            prev = PATH_NODES(&g_ObjPaths[i])[(short)j];
            if (g_AINodes.data[prev].flags & 1)
                see = 0;
            f = NodeLinkFlags(PATH_NODES(&g_ObjPaths[i])[(short)j],
                              FindNodeLink(prev, PATH_NODES(&g_ObjPaths[i])[p]));
            FIELD(info, 0x154, short) = f;
            if (f & 9)
                see = 0;
            a = &g_AINodes.data[PATH_NODES(&g_ObjPaths[i])[p]];
            d = Distance(abs(obj->pos.x - a->x), abs(obj->pos.y - a->y), abs(obj->pos.z - a->z));
            if (!see || d > 0xa0000)
                break;
            j = p;
            p--;
        }
    }
    if (p < 0) {
        info->pathindex = 0;
        if (d < (g_AINodes.data[PATH_NODES(&g_ObjPaths[i])[PATH_COUNT(&g_ObjPaths[i]) - 1]].radius + 4) << 12) {
            FIELD(info, 0x160, int) = 1;
            g_ObjPaths[i].valid = 0;
        }
    } else if (see)
        info->pathindex = p;
    else
        info->pathindex = j;
    a = &g_AINodes.data[PATH_NODES(&g_ObjPaths[i])[info->pathindex]];
    ax = a->x;
    ay = a->y;
    az = a->z;
    obj->wantyaw = (int)(atan2((double)(ay - obj->pos.y), (double)(ax - obj->pos.x)) * RAD2ANGLE);
    f = NodeLinkFlags(n, FindNodeLink(n, PATH_NODES(&g_ObjPaths[i])[info->pathindex]));
    FIELD(info, 0x154, short) = f;
    if (f & 1) {
        FIELD(info, 0x178, int) = 1;
        FIELD(info, 0x17c, unsigned short) = n;
        FIELD(info, 0x17e, unsigned short) = PATH_NODES(&g_ObjPaths[i])[info->pathindex];
    }
    if (f & 8)
        info->flags |= 0x400;
    else {
        info->flags &= ~0x400;
        obj->flags &= ~0x400000;
    }
    speed = PathSpeed(obj, stance);
    if (n == to) {
        d = Distance(abs(ax - obj->pos.x), abs(ay - obj->pos.y), abs(az - obj->pos.z));
        if (d > g_AINodes.data[to].radius * 5 << 13)
            speed = 3;
        else
            speed = (d > g_AINodes.data[to].radius * 5 << 12) + 1;
    }
    MOVEANIM(speed);
direct:
    speed = PathSpeed(obj, stance);
    if (speed > 0 || Distance(abs(obj->pos.x - pos->x), abs(obj->pos.y - pos->y), abs(obj->pos.z - pos->z)) > 0x10000)
        obj->wantyaw = (int)(atan2((double)(pos->y - obj->pos.y), (double)(pos->x - obj->pos.x)) * RAD2ANGLE);
    if (Distance(abs(pos->x - obj->pos.x), abs(pos->y - obj->pos.y), abs(pos->z - obj->pos.z)) < 0x10000)
        speed = 0;
    MOVEANIM(speed);
}

// 0x476d00: a new path of obj to pos (mode 0: a path along the nodes to
// the node at pos; modes 1 and 2: a path to cover from the threat at
// OBJECT+0x1dc). The path that obj has is kept when its goal is the node
// node. When there is no path, obj sees pos (VisibleParts) or it stops
// (OBJINFO+0x160). The result is 1 when obj has a way to pos.
// near: registers; retail is 30 bytes larger.
int FindPath(OBJECT *obj, VECTOR *pos, int unused, int mode, unsigned short node)
{
    OBJINFO *info;
    int i;
    unsigned short n;
    unsigned short to;
    AINODE *a;
    int r;

    info = obj->info;
    i = OBJINDEX(obj);
    if (g_ObjPaths[i].valid) {
        n = FindNearestNode(&g_ObjPaths[i].pos, 0x80000, 0);
        if ((mode == 2 || mode == 1) && NodeCover(n, FIELD(obj, 0x1dc, OBJECT *)) != 0.0f
            && n == PATH_GOAL(&g_ObjPaths[i]))
            return 1;
        if (n != 0xffff && n < g_AINodes.count) {
            a = &g_AINodes.data[n];
            if (NodeFlatDist(a, pos) > a->radius * 0x2000
                || abs(pos->z - a->z) > 0x14000)
                n = 0xffff;
        }
        if (n == node && node != 0xffff && node < g_AINodes.count) {
            g_ObjPaths[i].pos.x = pos->x;
            g_ObjPaths[i].pos.y = pos->y;
            g_ObjPaths[i].pos.z = pos->z;
            return 1;
        }
    }
    n = FindNearestNode(&obj->pos, 0x80000, obj);
    to = FindNearestNode(pos, 0x80000, 0);
    if (to != 0xffff && to < g_AINodes.count) {
        a = &g_AINodes.data[to];
        if (NodeFlatDist(a, pos) > a->radius * 0x2000
            || abs(pos->z - a->z) > 0x14000)
            to = 0xffff;
    }
    info->pathindex = 0;
    g_ObjPaths[i].pos.x = pos->x;
    g_ObjPaths[i].pos.y = pos->y;
    g_ObjPaths[i].pos.z = pos->z;
    g_ObjPaths[i].valid = 0;
    FIELD(info, 0x160, int) = 0;
    if (to != 0xffff && to < g_AINodes.count) {
        a = &g_AINodes.data[to];
        if (NodeFlatDist(a, &obj->pos) <= (a->radius + 8) * 0x1000
            && abs(obj->pos.z - a->z) <= 0x10000)
            n = to;
    }
    switch (mode) {
    case 0:
        if (n == 0xffff || n >= g_AINodes.count || to == 0xffff || to >= g_AINodes.count
            || (info->flags & 0x40000)
            || (obj->carrier && obj->carrier->def && FIELD(obj->carrier->def, 0x38, int) == 1)
            || n == to) {
            FIELD(info, 0x160, int) = 1;
            UnuseNode(obj);
            return 1;
        }
        break;
    case 1:
    case 2:
        to = 0xffff;
        if (n == 0xffff)
            return 0;
        break;
    }
    r = 0;
    if (to != n) {
        if (mode == 0)
            r = FindNodePath(obj, n, to);
        else if (mode > 0 && mode <= 2 && (r = FindCoverPath(obj, n, FIELD(obj, 0x1dc, OBJECT *))) != 0
                 && PathGoal(obj) == n && (info->covernode = n) != 0xffff && n < g_AINodes.count
                 && NodeCover(n, FIELD(obj, 0x1dc, OBJECT *)) != 0.0f)
            obj->wantyaw = (int)(atan2((double)(FIELD(obj, 0x1c4, int) - obj->pos.y),
                                       (double)(FIELD(obj, 0x1c0, int) - obj->pos.x)) * RAD2ANGLE);
    }
    g_ObjPaths[i].valid = r;
    if (!r && !FIELD(info, 0x160, int)) {
        r = VisibleParts(obj, obj, &obj->pos, pos, 0x4000, 1, r);
        FIELD(info, 0x160, int) = r;
    }
    return r;
}

// 0x4771a0: the soldier obj starts again (it leaves its emplaced
// weapon, looks where it looks, takes the nearest node of its path, the
// effect of its definition); kill: the server counts it.
void ResetSoldier(OBJECT *obj, int kill)
{
    int *anim;
    OBJINFO *info;
    SOLDIER *s;
    char *name;

    anim = FIELD(FIELD(obj, 0x27c, char *), 0x48, int *);
    info = obj->info;
    s = SOLDIERDATA(obj);
    FIELD(obj, 0x80, int) = 0;
    if (obj->attach) {
        EwepLeave(obj, obj->attached);
        FIELD(obj, 0xdc, int) = 0;
        obj->weapondef = 0;
        FIELD(obj, 0xf4, short) = 0;
        FIELD(obj, 0x170, int) = 0;
    }
    s->unknown1ec = 0;
    s->unknown217 = 0;
    s->home = obj->pos;
    s->homeyaw = obj->yaw;
    s->unknown1a4 = obj->wantyaw = FIELD(obj, 0x60, int) = obj->yaw;
    s->unknown19c = obj->yaw;
    s->unknown1a0 = obj->yaw;
    s->unknown190 = obj->yaw;
    s->unknown194 = obj->yaw;
    s->unknown208 = 0;
    obj->info->node = NearestPathNode(obj, obj->info->path);
    if (anim[0x110 / 4] != anim[0])
        obj->unknown164 = 0x44;
    else
        obj->unknown164 = 2;
    name = (char *)obj->def + 0x344;
    if (*name)
        SpawnNamedEffect(0, 0, obj->pos.x, obj->pos.y, obj->pos.z, name);
    UnuseNode(obj);
    info->pathindex = 0;
    g_ObjPaths[OBJINDEX(obj)].valid = 0;
    if (g_IsHost && kill)
        CountKill(obj);
}

// 0x477310
void SoldierInit2(OBJECT *obj)
{
    OBJINFO *info;

    info = obj->info;
    FIELD(info, 0xa4, int) = 0x12c0000;
    FIELD(info, 0xa8, int) = 0x12c0000;
    FIELD(info, 0xac, int) = 0x12c0000;
    info->path = 0x7e;
    SoldierUpdate2(obj);
}

// The declarations of SoldierUpdate2 (0x477350).
extern "C" {
EFFECT *SpawnParticle(PARTICLE *p, EFFECTPARAMS *params);    // 0x55bf40 (ptlfiles.cpp)
void StopEffect(EFFECT *effect);                             // 0x55d190 (ptlfiles.cpp)
int PlaySound3(DFINT sound, VECTOR *pos, OBJECT *src);         // 0x4be5d0 (dbf.cpp)
int Visible(OBJECT *a, OBJECT *b, VECTOR *p, VECTOR *q, int h); // 0x4c3e30 (scan.cpp)
void FreeObject(OBJECT *obj);                                // 0x4418b0 (dlgitems.cpp)
void ObjectGone(OBJECT *obj);                                // 0x4a6010 (srvgame.cpp)
void GroundSlope(int x, int y, int *dx, int *dy);            // 0x5404c0 (polytrnmp.cpp)
int MoveState(OBJECT *obj, int *state);
int BuildCoded(char *buf, int size, OBJECT *obj, int a);     // 0x49e130 (server.cpp)
int ServerSend(int type, int flags, int retries, void *data, int len); // 0x49fcd0 (server.cpp)
void PathNodeReached(int who, int path, int node);           // 0x444960 (triggers.cpp)
void PathNodeScript(unsigned int id, int path, int node);    // 0x444990 (triggers.cpp)
int GetPlace(VECTOR *out, OBJECT *obj);                      // 0x441500 (dlgitems.cpp)
void ShotEffects(PLACE *pl, OBJECT *obj, int ammo);          // 0x4c95c0 (weapon.cpp)
void ServerTextPlace(DFINT sound, VECTOR *pos);                // 0x4a8000 (srvgame.cpp)
}
int ChooseAnim(OBJECT *obj, int kind, int side, int type);   // 0x43dc00 (dlgitems.cpp)
int RemoveBrain(OBJECT *obj);                                // 0x4096c0 (aibrain.cpp)
CAIBrain *GetBrain(OBJECT *obj);                             // 0x409640 (aibrain.cpp)
// The brain of a soldier (ai.h, which this file does not include).
class CAIBrain {
public:
    int Think(int *state);                                   // 0x409900 (aibrain.cpp)
};
extern int g_Frame;                                          // 0x9f374c
extern char g_9f2f0f;                                        // 0x9f2f0f
// The flags of the map: a field of g_MapHeader (trigger.h).
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698 (items.cpp)
#define g_715720 (*(int *)((char *)&g_MapHeader + 0x88))     // 0x715720
extern PATH g_Paths[];                                       // 0x70fff0 (items.cpp)
extern OBJECT *g_SpeechObj2;                                 // 0x9dadd0 (script.cpp)
extern char g_TokenClass[256];                               // 0x9d7b94 (script.cpp), the face of each animation
extern int g_SendFlags;                                      // 0x9e4798 (server.cpp)
extern MSGBUF g_ServerMsg;                                   // 0x9e47b0 (server.cpp)
#define g_ServerMsgData ((char *)&g_ServerMsg)               // 0x9e47b0
#define g_ServerMsgLen (*(int *)((char *)&g_ServerMsg + 0x400)) // 0x9e4bb0
extern "C" int g_AnimEvents;                                 // 0x683f04 (animmap.c), the events of the animation step
#define g_b63374 (*(int *)((char *)&g_Sky + 0x54)) // 0xb63374, g_Sky.water, the height of the water
extern DFINT g_Snd_BODYWATER1;                                 // 0xa021ec (dbf.cpp)
extern DFINT g_Snd_SURFACE_WTR;                                // 0xa021f0 (dbf.cpp)
extern int g_Effect_sboatwake;                               // 0xe91dc4 (ptlfiles.cpp)
extern int g_Effect_SmlSplash;                               // 0xe91e4c (ptlfiles.cpp)
#define g_Unknown7c72c4 (*(int *)((char *)&g_Clock + 0x0c))  // 0x7c72c4, an animation for all the soldiers
#include "grminst.h"
// The face of the model n of an object (GRMINST+0x34).
#define GRMFACE(n) (GRMINST::all[n].unknown34)

// The animation n of the animation table t is not the default one (t[0]).
#define TBLANIM(t, n) ((t)[n] != (t)[0])
// The yaw of the direction (dx, dy).
#define ANGLE2(dy, dx) (int)(atan2((double)(dy), (double)(dx)) * RAD2ANGLE)
#define NANGLE2(dy, dx) (int)(atan2((double)(dy), (double)(dx)) * -RAD2ANGLE)

// The length of (x, y), rounded by the FPU.
inline int SoldierLength2(int x, int y)
{
#ifdef DFSRC_NOASM
    x = dfsrc_length3(x, y, 0);
#else
    __asm {
        fild x
        fmul st, st(0)
        fild y
        fmul st, st(0)
        faddp st(1), st
        fsqrt
        fistp x
    }
#endif
    return x;
}

// SoldierUpdate2 turns obj to dest, or (OBJECT+0x211) a small turn to
// the side that the frame gives.
#define TURNTO() { \
    if (FIELD(obj, 0x211, char)) { \
        if (g_Frame & 0x100) \
            obj->wantyaw += 0xe38e380; \
        else \
            obj->wantyaw += 0xf1c71c80; \
        FIELD(obj, 0x211, char) = 0; \
    } else { \
        obj->wantyaw = ANGLE2(dest.y - obj->pos.y, dest.x - obj->pos.x); \
    } \
}
// SoldierUpdate2: a wall 2 m away in the direction dir turns obj away
// from it (turn is the mean of the free directions).
#define AWAY(dir) { \
    wall = obj->pos; \
    SinCos2(dir, &sn, &cs); \
    wall.x += FixedMul22(cs, 0x20000); \
    wall.y += FixedMul22(sn, 0x20000); \
    wall.z += 0x4000; \
    if (!VisibleParts(obj, obj, &obj->pos, &wall, 0x4000, 0, 0)) \
        turn += (dir - turn + 0x7fffff80) / ++cnt; \
}
// v in -m..m.
#define LIMIT(v, m) { \
    if ((v) > (m)) \
        (v) = (m); \
    else if ((v) < -(m)) \
        (v) = -(m); \
}
// The same, but the test of the top has one zero more than the limit (a
// retail bug: docs/RETAIL_BUGS.md).
#ifdef DFSRC_MODERN
// the limit is the same to the left and to the right (RETAIL_BUGS.md)
#define LIMITBUG(v, m) { \
    if ((v) > (m)) \
        (v) = (m); \
    else if ((v) < -(m)) \
        (v) = -(m); \
}
#else
#define LIMITBUG(v, m) { \
    if ((v) > (m) * 16) \
        (v) = (m); \
    else if ((v) < -(m)) \
        (v) = -(m); \
}
#endif

// 0x477350: the update of a soldier of the AI ("org1"; SoldierInit2 starts
// it): its death and its new start, the tilt to the ground, the seat, the
// carrier, the AI of its path (OBJINFO+0x13c) and of its brain, its
// animation (OBJECT+0x164) and its move.
// near: the order of some blocks (retail puts the path of the nodes and
// some cases of the seats after the code that follows them) and the stack
// slots (retail shares more slots between the blocks).
void SoldierUpdate2(OBJECT *obj)
{
    int phase;
    OBJINFO *info;
    OBJDEF *def;
    int inemp;
    int *tbl;
    int seatx;
    int seaty;
    int seatz;
    int seatdist;
    int fire;
    int attack;
    int look;
    int phase3;
    OBJECT *o;
    int i;
    int a;
    int sn;
    int cs;
    int t;
    int h;
    int e;
    int m;
    int r;
    int dz;
    int ez;
    int lat;
    int oldz;
    int lvl;
    int *tb;
    VECTOR wall;
    int state[5];
    PLACE shot;
    PARTICLE p;
    FMATRIX mats[64];

    phase = g_Frame + obj->pathid * 36;
    info = obj->info;
    def = obj->def;
    inemp = obj->attach && obj->health > 0 ? 1 : 0;
    tbl = FIELD(FIELD(obj, 0x27c, char *), 0x48, int *);
    seatx = 0;
    seaty = 0;
    seatz = 0;
    seatdist = 0;
    fire = 0;
    attack = 0;
    look = 0;
    if (obj->attach && !obj->attached->def)
        inemp = 0;
    if (g_Unknown7c72c0)
        return;
    state[0] = 0;
    state[1] = 0;
    state[2] = 0;
    state[3] = 0;
    state[4] = 0;
    if (FIELD(obj, 0x27c, int))
        AnimStep(state, FIELD(obj, 0x27c, int), obj);
    phase3 = phase & 3;
#ifdef DFSRC_MODERN
    // A client of a coop game also moved the NPCs along their paths
    // itself, and the snapshots of the host moved them back: the NPCs
    // jumped between two places (docs/RETAIL_BUGS.md). The modern client
    // leaves the move to the host (ClientNpcFix of [Game] in modern.ini).
    if (phase3 == 2 && g_Multiplayer && !g_IsHost && g_ClientNpcFix)
        ;
    else
#endif
    if (phase3 == 2 && !g_9f2f0f && !FIELD(obj, 0x209, char)) {
        a = obj->unknown164;
        if (a == 0x2c || a == 0x66 || a == 0x53 || a == 0x47 || a == 0x49 || a == 0x30 || a == 0x52
            || a == 0x24 || a == 0x67 || a == 0x4e || a == 0x4a || a == 0x57 || a == 0x58 || a == 0x6d) {
            a = 0x24;
            MoveState(obj, &a);
            if (FIELD(obj, 0x1ec, OBJECT *) == obj)
                obj->wantyaw += 0x80000000;
        }
    }
    obj->aim = obj->pos;

    // The death.
    if (obj->health <= 0 && !(obj->flags & 4)) {
        if (obj->attach) {
            EwepLeave(obj, obj->attached);
            FIELD(obj, 0xdc, int) = 0;
            obj->weapondef = 0;
            FIELD(obj, 0xf4, short) = 0;
            FIELD(obj, 0x170, int) = 0;
        }
        if (obj->hitmask & 1) {
            FIELD(obj, 0x206, short) = 0;
            FIELD(obj, 0x118, int) = def->delayrandom - 0x3d;
        } else {
            FIELD(obj, 0x118, int) = def->delayrandom;
            if (!(g_715720 & 0x100000)) {
                if (def->deathsound)
                    PlaySound3(def->deathsound, &obj->pos, obj);
            } else {
                if (FIELD(def, 0x758, int))
                    PlaySound3(FIELD(def, 0x758, int), &obj->pos, obj);
            }
        }
        if (!obj->anim) {
            obj->anim = ChooseAnim(obj, 0, 0, 4);
            obj->explosion = 0;
            obj->func22c(obj, 1, 0);
        }
        if (obj->flags & 0x20000)
            obj->unknown164 = 0xf4;
        else
            obj->unknown164 = obj->anim;
        obj->speed = 0;
        obj->flags |= 4;
        obj->deathtime = g_Frame;
        info->flags &= 0xfffbfffd;
        obj->anim = 0;
        obj->unknown1e0 = 0;
        if (g_IsHost && g_Multiplayer)
            ObjectGone(obj);
        RemoveBrain(obj);
    }
    if (obj->flags & 4) {
        int dx;
        int dy;
        FMATRIX ma;
        FMATRIX mb;

        info->flags &= ~2;
        o = FIELD(obj, 0x1ec, OBJECT *);
        if (o && o->used && !(o->flags & 4) && tbl[0x6e] != tbl[0]) {
            a = FIELD(o, 0x60, int);
            BoneMatrices(mats, o, &ma, 0, 0);
            dx = (int)(ma.m[14] * 65536.0f);
            dy = (int)(ma.m[12] * -65536.0f);
            BoneMatrices(mats, obj, 0, 0, &mb);
            obj->pos.x += dx - (int)(mb.m[14] * 65536.0f);
            obj->pos.y += dy - (int)(mb.m[12] * -65536.0f);
            obj->wantyaw = a;
            SOLDIERDATA(obj)->unknown1a4 = a;
            SOLDIERDATA(obj)->unknown208 = 0;
            obj->unknown164 = 0x6e;
            obj->speed = 0;
        }
        if (!(def->flags & 0x400000) || (obj->hitmask & 1)) {
            if (--FIELD(obj, 0x118, int) == 0xba && !(obj->hitmask & 1) && def->effect[0]) {
                memset(&p, 0, sizeof(p));
                if (obj->effect) {
                    if (obj->effect->owner == obj)
                        StopEffect(obj->effect);
                    obj->effect = 0;
                }
                p.pos = obj->pos;
                p.particle = 0;
                p.type = 1;
                p.target = obj;
                p.dir.x = 0;
                p.dir.y = 0;
                p.dir.z = 0xffff8000;
                p.name = def->effect;
                obj->effect = SpawnParticle(&p, 0);
            }
            if (FIELD(obj, 0x118, int) <= 0) {
                if (FIELD(obj, 0x206, short) <= 0) {
                    if (!g_Multiplayer && !def->effect[0]
                        && Visible(obj, g_PlayerState.player, &obj->pos, &g_PlayerState.player->pos, 0)) {
                        FIELD(obj, 0x118, int) = 0x3e;
                    } else {
                        FreeObject(obj);
                        return;
                    }
                } else if (!g_Multiplayer
                           && Visible(obj, g_PlayerState.player, &SOLDIERDATA(obj)->home, &g_PlayerState.player->pos, 0)) {
                    FIELD(obj, 0x118, int) = 0x3e;
                } else {
                    // A new start at its home.
                    FIELD(obj, 0x206, short)--;
                    obj->speed = 0;
                    info->target = 0;
                    obj->hitmask = 0;
                    FIELD(obj, 0x213, char) = 0;
                    FIELD(obj, 0x1b0, int) = 0;
                    FIELD(obj, 0x204, short) = FIELD(def, 0x798, short);
                    obj->flags &= ~4;
                    obj->health = def->maxhealth;
                    FIELD(obj, 0xe4, short) = FIELD(def, 0x15e, short);
                    obj->pos = SOLDIERDATA(obj)->home;
                    obj->yaw = SOLDIERDATA(obj)->homeyaw;
                    FIELD(obj, 0x64, int) = 0;
                    obj->roll = 0;
                    if (obj->effect) {
                        if (obj->effect->owner == obj)
                            StopEffect(obj->effect);
                        obj->effect = 0;
                    }
                    ResetSoldier(obj, 1);
                    g_962270 = 0;
                    g_962274 = 0;
                    o = g_Objects;
                    for (i = 0; i < g_NumObjects; i++, o++) {
                        if (o->used && !(o->flags & 2))
                            FindNearObjects(o);
                    }
                    o = g_ObjectsB;
                    for (i = 0; i < g_NumObjectsB; i++, o++) {
                        if (o->used && !(o->flags & 2))
                            FindNearObjects(o);
                    }
                    obj->info->brain = GetBrain(obj);
                }
            }
        }
    }

    // The tilt of the body to the ground.
    if (((def->flags & 0x200) || (obj->flags & 4) || obj->unknown164 == 0x53 || obj->unknown164 == 0x54)
        && !(obj->flags & 0x422000)) {
        int dx;
        int dy;
        int pitch;
        int roll;

        if (!(phase & 7)) {
            if ((obj->flags & 4) && (obj->flags & 0x2000)) {
                pitch = 0x20 - (phase & 0x3f);
                pitch = (pitch << 24) - pitch;
                roll = 0x20 - (((unsigned int)phase >> 6) - phase & 0x3f);
                roll = (roll << 24) - roll;
                FIELD(obj, 0x18c, int) = pitch + roll;
                SOLDIERDATA(obj)->unknown1a4 = obj->wantyaw;
                SOLDIERDATA(obj)->unknown208 = 0;
                FIELD(obj, 0x64, int) += (pitch - FIELD(obj, 0x64, int) + 4) >> 3;
                obj->roll += (roll - obj->roll + 4) >> 3;
                obj->wantyaw += roll >> 2;
            } else {
                SinCos(obj->yaw, &sn, &cs);
                dx = FixedMul22(0x5800, sn);
                dy = FixedMul22(0x5800, cs);
                h = HeightAt(obj, dy, dx, 0x4000, 0x1000, 1);
                pitch = (h - HeightAt(obj, -dy, -dx, 0x4000, 0x1000, 1)) << 14;
                if (pitch > 0x271c71a0)
                    pitch = 0x271c71a0;
                else if (pitch < (int)0xd8e38e60)
                    pitch = 0xd8e38e60;
                dx >>= 2;
                dy >>= 2;
                h = HeightAt(obj, -dx, dy, 0x4000, 0x1000, 1);
                roll = (h - HeightAt(obj, dx, -dy, 0x4000, 0x1000, 1)) << 16;
                if (roll > 0x271c71a0)
                    roll = 0x271c71a0;
                else if (roll < (int)0xd8e38e60)
                    roll = 0xd8e38e60;
                if (pitch > 0x22222200) {
                    obj->vel.x -= FixedMul22(0x800, cs);
                    obj->vel.y -= FixedMul22(0x800, sn);
                }
                if (pitch < (int)0xddddde00) {
                    obj->vel.x += FixedMul22(0x800, cs);
                    obj->vel.y += FixedMul22(0x800, sn);
                }
                if (roll > 0x22222200) {
                    obj->vel.x += FixedMul22(0x800, sn);
                    obj->vel.y -= FixedMul22(0x800, cs);
                }
                if (roll < (int)0xddddde00) {
                    obj->vel.x -= FixedMul22(0x800, sn);
                    obj->vel.y += FixedMul22(0x800, cs);
                }
                if (obj->flags & 4) {
                    FIELD(obj, 0x18c, int) = pitch;
                    SOLDIERDATA(obj)->unknown1a4 = obj->wantyaw;
                    SOLDIERDATA(obj)->unknown208 = 0;
                }
                FIELD(obj, 0x64, int) += (pitch - FIELD(obj, 0x64, int) + 4) >> 3;
                obj->roll += (roll - obj->roll + 4) >> 3;
            }
        }
    } else {
        FIELD(obj, 0x64, int) -= (FIELD(obj, 0x64, int) + 8) >> 4;
        obj->roll -= (obj->roll + 8) >> 4;
    }

    // The seat that it goes to.
    o = (OBJECT *)obj->unknown1e0;
    if (o && FIELD(obj, 0x20c, char) && o->def) {
        OBJECT *c;
        VECTOR pt;

        if (o->def->flags & 0x1000) {
            c = FIELD(o, 0x34, OBJECT *);
            UserPointPlace(o, "attach", &pt, 0);
            seatz = FIELD(c, 0x22c, int);
            seatx = pt.x;
            seaty = pt.y;
            if (obj->pos.z < FIELD(c, 0x230, int))
                FIELD(c, 0x230, int) = obj->pos.z;
        } else {
            UserPointPlace(o, "attach", &pt, 0);
            seatx = pt.x;
            seaty = pt.y;
            seatz = pt.z;
        }
        seatdist = SoldierLength2(seatx - obj->pos.x, seaty - obj->pos.y);
        info->flags &= ~2;
    }

    // The carrier that it stands on.
    if (obj->carrier) {
        OBJECT *c;
        int dyaw;
        int dpitch;
        int droll;
        int rx;
        int ry;
        int rz;
        int sy;
        int cy;
        int sp;
        int cp;
        int sr;
        int cr;
        int x1, x2, x3, x4;
        int y1, y2, y3, y4;
        int z1, z2, z3, z4, z5;

        c = obj->carrier;
        dyaw = c->yaw - FIELD(c, 0x60, int);
        dpitch = c->pitch - FIELD(c, 0x64, int);
        droll = c->roll - FIELD(c, 0x68, int);
        obj->pos.x += c->pos.x - FIELD(c, 0x54, int);
        obj->pos.y += c->pos.y - FIELD(c, 0x58, int);
        obj->pos.z += c->pos.z - FIELD(c, 0x5c, int);
        if (droll || dpitch || dyaw) {
            rx = ((obj->pos.x - c->pos.x) << 8) + 0x7f;
            ry = ((obj->pos.y - c->pos.y) << 8) + 0x7f;
            rz = ((obj->pos.z - c->pos.z) << 8) + 0x7f;
            SinCos2(FIELD(c, 0x60, int), &sy, &cy);
            SinCos2(FIELD(c, 0x64, int), &sp, &cp);
            SinCos2(FIELD(c, 0x68, int), &sr, &cr);
            sy = -sy;
            sp = -sp;
            sr = -sr;
            x1 = FixedMul22(cy, rx) - FixedMul22(sy, ry);
            y1 = FixedMul22(sy, rx) + FixedMul22(cy, ry);
            z1 = rz;
            x2 = FixedMul22(cp, x1) - FixedMul22(sp, z1);
            z2 = FixedMul22(sp, x1) + FixedMul22(cp, z1);
            y2 = FixedMul22(cr, y1) - FixedMul22(sr, z2);
            z3 = FixedMul22(sr, y1) + FixedMul22(cr, z2);
            SinCos2(c->roll, &sr, &cr);
            SinCos2(c->pitch, &sp, &cp);
            SinCos2(c->yaw, &sy, &cy);
            y3 = FixedMul22(cr, y2) - FixedMul22(sr, z3);
            z4 = FixedMul22(sr, y2) + FixedMul22(cr, z3);
            x3 = FixedMul22(cp, x2) - FixedMul22(sp, z4);
            z5 = FixedMul22(sp, x2) + FixedMul22(cp, z4);
            x4 = FixedMul22(cy, x3) - FixedMul22(sy, y3);
            y4 = FixedMul22(sy, x3) + FixedMul22(cy, y3);
            obj->pos.x = (x4 >> 8) + c->pos.x;
            obj->pos.y = (y4 >> 8) + c->pos.y;
            obj->pos.z = (z5 >> 8) + c->pos.z;
            obj->yaw += dyaw;
            FIELD(obj, 0x60, int) += dyaw;
            obj->wantyaw += dyaw;
            SOLDIERDATA(obj)->unknown190 += dyaw;
            SOLDIERDATA(obj)->unknown1a4 += dyaw;
            SOLDIERDATA(obj)->unknown194 += dyaw;
            SOLDIERDATA(obj)->unknown1a0 += dyaw;
            SOLDIERDATA(obj)->unknown19c += dyaw;
            SinCos2(c->yaw - FIELD(obj, 0x60, int), &sy, &cy);
            t = FixedMul22(cy, dpitch) - FixedMul22(sy, droll);
            FIELD(obj, 0x64, int) += t;
            obj->roll += FixedMul22(sy, dpitch) + FixedMul22(cy, droll);
            obj->pitch += t;
            FIELD(obj, 0x18c, int) += t;
        }
    } else if (!(obj->flags & 0x422010)) {
        int sx;
        int sy;
        int k;
        int len;

        sx = 0;
        sy = 0;
        k = 0x66640;
        GroundSlope(obj->pos.x, obj->pos.y, &sx, &sy);
        len = SoldierLength2(sx, sy);
        if (len >= 0x300) {
            state[0] = -FixedMul(k, sx);
            state[1] = FixedMul(k, sy);
            if (obj->vel.z > -0xa7)
                obj->vel.z = -0xa7;
            obj->flags |= 0x40000;
        } else {
            obj->flags &= ~0x40000;
        }
    } else {
        obj->flags &= ~0x40000;
    }


    // The AI: the target, the path, the animation (each 16 frames).
    if (!(phase & 0xf) && g_IsHost && !(obj->flags & 4) && FIELD(obj, 0x27c, int)) {
        int yaw0;
        int busy;
        int tdist;
        int anim;
        char mode;
        int d;
        int last;
        int stop;
        int seats;
        int half;
        int syaw;
        char stage;
        int p6;
        int p5;
        char side;
        int q;
        int lim;
        int range;
        OBJECT *tg;
        OBJECT *tgt;
        VECTOR *tpos;
        int td;
        OBJECT *aimobj;
        int k;
        int ex;
        int ey;
        int ax;
        int ay;
        int dx;
        int dy;
        int yaw;
        int found;
        int cur;
        int was1, was2, was3, was4, was55;
        int is1, is2, is3, is4, is55;
        int now;
        int turn;
        int cnt;
        int n;
        int adx;
        int ady;
        int adz;
        int dir90, dirm90, dir180, dir45, dirm45, dir135, dirm135;
        int best;
        int score;
        int j;
        VECTOR pt;
        VECTOR dest;
        VECTOR from;
        VECTOR tp;
        VECTOR eyepos;
        char name[4];
        char used[0x20];
        PLACE eye;
        FMATRIX mb;

        yaw0 = obj->wantyaw;
        FIELD(obj, 0x18c, int) = (obj->pathid << 27) >> 4;
        busy = FIELD(obj, 0x213, unsigned char);
        if ((info->flags & 0x40000) || !(obj->flags & 0x2000)) {
            tb = FIELD(FIELD(obj, 0x27c, char *), 0x48, int *);
            tdist = 0x3e80000;
            anim = 1;
            mode = 0;
            d = 0;
            last = 0;
            stop = 0xa0000;
            if (FIELD(obj, 0xfc, int))
                FIELD(obj, 0xfc, int)--;
            if (info->path == 0x7e) {
                mode = 3;
                d = 0xa0000;
                stop = 0xa0000;
            } else if (info->path == 0x7f) {
                // It follows the player.
                obj->flags &= ~0x300000;
                dest = g_PlayerState.player->pos;
                dz = abs(dest.z - obj->pos.z) - 0x10000;
                if (dz < 0)
                    dz = 0;
                d = (unsigned)Distance(abs(dest.x - obj->pos.x), abs(dest.y - obj->pos.y), dz);
                mode = 3;
                stop = 0x40000;
                if (info->target == g_PlayerState.player) {
                    stop = FIELD(info, 0xa8, int);
                    if (stop < 0x40000)
                        stop = 0x40000;
                }
                if (d < stop) {
                    mode = 0;
                    d = 0;
                }
            } else if (info->path == 0x7d) {
                // It goes to the vehicle (the object with the path id info->node)
                // and takes a free seat (the user points "E1".."E8").
                obj->flags &= ~0x300000;
                if (!info->goal || info->goal->pathid != info->node) {
                    info->goal = 0;
                    o = g_Objects;
                    for (i = 0; i < g_NumObjects; i++, o++) {
                        if (o->pathid == info->node) {
                            info->goal = o;
                            break;
                        }
                    }
                    if (!info->goal) {
                        o = g_ObjectsB;
                        for (i = 0; i < g_NumObjectsB; i++, o++) {
                            if (o->pathid == info->node) {
                                info->goal = o;
                                break;
                            }
                        }
                        if (!info->goal) {
                            o = g_Objects2;
                            for (i = 0; i < g_NumObjects2; i++, o++) {
                                if (o->pathid == info->node) {
                                    info->goal = o;
                                    break;
                                }
                            }
                        }
                        if (info->goal) {
                            seats = 0;
                            if (UserPointPlace(o, "E8", 0, 0))
                                seats = 8;
                            else if (UserPointPlace(o, "E7", 0, 0))
                                seats = 7;
                            else if (UserPointPlace(o, "E6", 0, 0))
                                seats = 6;
                            else if (UserPointPlace(o, "E5", 0, 0))
                                seats = 5;
                            else if (UserPointPlace(o, "E4", 0, 0))
                                seats = 4;
                            else if (UserPointPlace(o, "E3", 0, 0))
                                seats = 3;
                            else if (UserPointPlace(o, "E2", 0, 0))
                                seats = 2;
                            else if (UserPointPlace(o, "E1", 0, 0))
                                seats = 1;
                            FIELD(obj, 0x20a, char) = 1;
                            if (seats > 1) {
                                memset(&used[1], 0, seats);
                                o = g_Objects;
                                for (i = 0; i < g_NumObjects; i++, o++) {
                                    if (o->used && !(o->flags & 4) && o->info && o != obj
                                        && ((o->info->node == info->node && o->info->path == 0x7d)
                                            || o->carrier == info->goal)
                                        && FIELD(o, 0x20a, unsigned char) < 0x20)
                                        used[FIELD(o, 0x20a, unsigned char)] = 1;
                                }
                                for (i = seats; i > 0; i--) {
                                    if (!used[i])
                                        FIELD(obj, 0x20a, char) = i;
                                }
                            }
                        }
                    }
                }
                if (info->goal && info->goal->def) {
                    dest = info->goal->pos;
                    stop = info->goal->radius + 0x10000;
                    a = info->goal->def->category;
                    if (a == 1 || a == 6) {
                        name[1] = FIELD(obj, 0x20a, char) + '0';
                        name[2] = 0;
                        if (UserPointPlace(info->goal, "UseGun", &pt, 0)) {
                            dest = pt;
                            stop = 0x10000;
                        } else if (FIELD(obj, 0x209, unsigned char) <= 1) {
                            name[0] = 'E';
                            if (UserPointPlace(info->goal, name, &pt, 0)) {
                                anim = 3;
                                if (TBLANIM(tb, 0x77))
                                    anim = 0x77;
                                dest = pt;
                                FIELD(obj, 0x209, char) = 1;
                                r = info->goal->radius + 0x10000;
                                stop = 0xe000;
                                if (Distance(abs(info->goal->pos.x - obj->pos.x),
                                             abs(info->goal->pos.y - obj->pos.y), 0) < r
                                    && !VisibleParts(obj, obj, &obj->pos, &dest, 0x4000, 1, 0)) {
                                    SinCos2(ANGLE2(obj->pos.y - info->goal->pos.y, obj->pos.x - info->goal->pos.x),
                                            &sn, &stop);
                                    dest = info->goal->pos;
                                    dest.x += FixedMul22(stop, r);
                                    dest.y += FixedMul22(sn, r);
                                    half = r >> 1;
                                    dest.x += FixedMul22(sn, half);
                                    dest.y -= FixedMul22(stop, half);
                                    stop = 0;
                                }
                            }
                        } else if (FIELD(obj, 0x209, unsigned char) <= 4) {
                            name[0] = 'G';
                            if (UserPointPlace(info->goal, name, &pt, 0)) {
                                if (FIELD(obj, 0x209, char) == 2) {
                                    anim = 3;
                                    if (TBLANIM(tb, 0x77))
                                        anim = 0x77;
                                }
                                dest = pt;
                                stop = 0x10000;
                                FIELD(obj, 0x209, char) = 4;
                            } else {
                                name[0] = 'S';
                                if (UserPointPlace(info->goal, name, &pt, &syaw)) {
                                    stage = FIELD(obj, 0x209, char);
                                    if (stage == 2 || stage == 3) {
                                        anim = 3;
                                        if (TBLANIM(tb, 0x77))
                                            anim = 0x77;
                                        dest = pt;
                                        stop = 0x19000;
                                        if (stage == 2) {
                                            FIELD(obj, 0x209, char) = 3;
                                            name[0] = 'E';
                                            if (UserPointPlace(info->goal, name, &pt, 0)) {
                                                obj->pos.x += (pt.x - obj->pos.x) >> 3;
                                                obj->pos.y += (pt.y - obj->pos.y) >> 3;
                                            }
                                        }
                                    } else {
                                        FIELD(obj, 0x209, char) = 4;
                                        obj->wantyaw = syaw;
                                        yaw0 = syaw;
                                        dest = obj->pos;
                                        stop = 0x16000;
                                        if (FIELD(obj, 0x209, char))
                                            FIELD(obj, 0x209, char)--;
                                        anim = 3;
                                        if (TBLANIM(tb, 0x77))
                                            anim = 0x77;
                                        if (abs(obj->wantyaw - FIELD(obj, 0x60, int)) < 0x3fffffc0) {
                                            info->flags |= 2;
                                            if (TBLANIM(tb, 0x55)) {
                                                obj->unknown164 = 0x55;
                                                anim = 0x55;
                                            }
                                            obj->unknown1e0 = (DFINT)obj;
                                            FIELD(obj, 0x1b4, VECTOR) = pt;
                                        }
                                        if (abs(obj->wantyaw - FIELD(obj, 0x60, int)) < 0x2d82d80) {
                                            obj->pos.x = pt.x;
                                            obj->pos.y = pt.y;
                                            if (obj->pos.z < pt.z)
                                                obj->pos.z = pt.z;
                                            obj->unknown1e0 = 0;
                                        }
                                    }
                                }
                            }
                        } else if (FIELD(obj, 0x209, unsigned char) <= 6) {
                            name[0] = 'H';
                            if (UserPointPlace(info->goal, name, &pt, 0)) {
                                dest = pt;
                                stop = 0x10000;
                                FIELD(obj, 0x209, char) = 6;
                            }
                        } else {
                            dest = obj->pos;
                            stop = 0x10000;
                            if (FIELD(obj, 0x209, char))
                                FIELD(obj, 0x209, char)--;
                        }
                    }
                    dz = abs(dest.z - obj->pos.z) - 0x10000;
                    if (dz < 0)
                        dz = 0;
                    d = (unsigned)Distance(abs(dest.x - obj->pos.x), abs(dest.y - obj->pos.y), dz);
                    mode = 3;
                    last = 1;
                    if (obj->pathid == 0x2ee0) {
                        FIELD(obj, 0x18c, int) = 0;
                        stop = 0x14000;
                        if (info->goal->pathid == 0x2af8) {
                            if (d > 0x40000) {
                                SinCos2(info->goal->yaw - 0x3fffffc0, &sn, &cs);
                                if (d > 0x80000) {
                                    dest.x += FixedMul22(cs, 0x40000);
                                    dest.y += FixedMul22(sn, 0x40000);
                                    dest.z -= 0x28000;
                                } else {
                                    dest.x += FixedMul22(cs, 0x20000);
                                    dest.y += FixedMul22(sn, 0x20000);
                                }
                            } else {
                                SinCos2(info->goal->yaw + 0x3fffffc0, &sn, &cs);
                                dest.x += FixedMul22(cs, 0xc000);
                                dest.y += FixedMul22(sn, 0xc000);
                                dest.z -= 0x1c000;
                                d = (unsigned)Distance(abs(dest.x - obj->pos.x), abs(dest.y - obj->pos.y),
                                                       abs(dest.z - obj->pos.z) >> 3);
                                stop = 0x14000;
                            }
                        } else {
                            BoneMatrices(mats, info->goal, 0, 0, &mb);
                            dest.x = (int)(mb.m[14] * 65536.0f);
                            dest.y = (int)(mb.m[12] * -65536.0f);
                            d = (unsigned)Distance(abs(dest.x - obj->pos.x), abs(dest.y - obj->pos.y),
                                                   abs(dest.z - obj->pos.z) >> 3);
                            stop = 0x6000;
                        }
                    }
                    if (obj->pathid == 0x2ee1) {
                        stop = 0x10000;
                        if (info->goal->pathid == 0x2af8) {
                            if (d > 0x40000) {
                                SinCos2(info->goal->yaw - 0x3fffffc0, &sn, &cs);
                                if (d > 0x80000) {
                                    dest.x += FixedMul22(cs, 0x40000);
                                    dest.y += FixedMul22(sn, 0x40000);
                                    dest.z -= 0x28000;
                                } else {
                                    dest.x += FixedMul22(cs, 0x20000);
                                    dest.y += FixedMul22(sn, 0x20000);
                                }
                            } else {
                                dest.z -= 0x18000;
                                if (d < 0x1e000) {
                                    SinCos2(info->goal->yaw, &sn, &cs);
                                    dest.x += FixedMul22(cs, 0x1e000);
                                    dest.y += FixedMul22(sn, 0x1e000);
                                    d = (unsigned)Distance(abs(dest.x - obj->pos.x), abs(dest.y - obj->pos.y),
                                                           abs(dest.z - obj->pos.z) >> 3);
                                    stop = 0x1a000;
                                }
                            }
                        }
                        if (d < stop)
                            obj->wantyaw = info->goal->yaw;
                    }
                    if (d < stop) {
                        mode = 0;
                        d = 0;
                        if (FIELD(obj, 0x209, char))
                            FIELD(obj, 0x209, char)++;
                        if (info->goal->def->flags & 0x20)
                            FIELD(obj, 0xdc, WEAPON *) = TakeNearestGun(obj);
                    }
                }
            } else if (info->mode && !FIELD(obj, 0xfc, int)) {
                // It follows its path.
                obj->flags &= ~0x300000;
                if (info->path && g_Paths[info->path].count) {
                    o = &g_PathObjects[g_Paths[info->path].nodes[info->node]];
                    dest = o->pos;
                    dest.z += 0x4000;
                    dz = abs(dest.z - obj->pos.z) - 0x10000;
                    if (dz < 0)
                        dz = 0;
                    d = (unsigned)Distance(abs(dest.x - obj->pos.x), abs(dest.y - obj->pos.y), dz);
                    stop = o->size;
                    mode = 3;
                    if (info->node >= g_Paths[info->path].count - 1)
                        last = 1;
                    if ((unsigned)d <= o->size) {
                        PathNodeReached(obj->group, info->path, info->node);
                        PathNodeScript(obj->pathid, info->path, info->node);
                        if (FIELD(o, 0x118, int))
                            FIELD(obj, 0xfc, int) = (FIELD(o, 0x118, int) + 8) >> 4;
                        if (++info->node >= g_Paths[info->path].count)
                            info->node = 0;
                        if (!info->node && (g_Paths[info->path].flags & 1)) {
                            info->node = g_Paths[info->path].count - 1;
                            FIELD(obj, 0xfc, int) = 0x14;
                            mode = 0;
                            d = 0;
                        } else {
                            o = &g_PathObjects[g_Paths[info->path].nodes[info->node]];
                            dest = o->pos;
                            dest.z += 0x4000;
                            dz = abs(dest.z - obj->pos.z) - 0x10000;
                            if (dz < 0)
                                dz = 0;
                            d = (unsigned)Distance(abs(dest.x - obj->pos.x), abs(dest.y - obj->pos.y), dz);
                            mode = 4;
                            stop = o->size;
                        }
                    }
                } else {
                    info->mode = 0;
                }
            } else {
                obj->flags &= ~0x300000;
                FIELD(obj, 0x209, char) = 0;
            }
            if (info->flags & 2)
                obj->wantyaw = yaw0;
            p6 = phase & 0x3f;
            if (!p6 && FIELD(obj, 0x1b0, int))
                FIELD(obj, 0x1b0, int)--;

            // The target (each 32 frames).
            p5 = phase & 0x1f;
            if (!p5) {
                side = obj->side;
                q = ((unsigned int)phase >> 5) & 3;
                r = FIELD(info, 0xac, int);
                half = r >> 1;
                lim = 0x60000;
                range = r < lim ? r : lim;
                if (half < range)
                    half = range;
                if (q == 0)
                    range = r;
                else if (q == 2)
                    range = half;
                if ((info->flags & 0x10000) && !side)
                    obj->side = 2;
                tg = SoldierTarget(obj, range);
                obj->side = side;
                if (!tg && (!q || !(tg = info->target))) {
                    o = FIELD(obj, 0x1ac, OBJECT *);
                    if (o && o->side != (char)side && !(obj->info->flags & 1)
                        && VisibleParts(obj, o, &obj->pos, &o->pos, 0, 0, 0))
                        tg = FIELD(obj, 0x1ac, OBJECT *);
                }
                FIELD(obj, 0x1ac, int) = 0;
                if (tg) {
                    FIELD(obj, 0x1c0, VECTOR) = tg->pos;
                    FIELD(obj, 0x1dc, OBJECT *) = tg;
                    if (FIELD(obj, 0x1b0, int) < 0xf)
                        FIELD(obj, 0x1b0, int) += 0xc;
                }
                if (obj->info->target != tg) {
                    obj->info->target = tg;
                    if (g_IsHost && g_Multiplayer) {
                        g_ServerMsgLen = BuildCoded(g_ServerMsgData, 0x400, obj, 1);
                        if (g_ServerMsgLen > 0) {
                            g_SendFlags = 0xc;
                            ServerSend(0x12, 1, 0x50, g_ServerMsgData, g_ServerMsgLen);
                        }
                    }
                }
                obj->flags &= ~0x4000;
            }

            // The animations of the hits.
            if (FIELD(obj, 0x210, char)) {
                if (FIELD(obj, 0x210, char) == 1) {
                    if (TBLANIM(tb, 0x59))
                        anim = 0x59;
                    else
                        FIELD(obj, 0x210, char) = 0;
                }
                if (FIELD(obj, 0x210, char) == 2) {
                    if (TBLANIM(tb, 0x5a))
                        anim = 0x5a;
                    else
                        FIELD(obj, 0x210, char) = 0;
                }
                if (FIELD(obj, 0x210, char) == 3) {
                    if (TBLANIM(tb, 0x5b))
                        anim = 0x5b;
                    else
                        FIELD(obj, 0x210, char) = 0;
                }
                if (FIELD(obj, 0x210, char) == 4) {
                    if (TBLANIM(tb, 0x5c))
                        anim = 0x5c;
                    else
                        FIELD(obj, 0x210, char) = 0;
                }
                if (!FIELD(obj, 0x118, int))
                    FIELD(obj, 0x210, char) = 0;
                else
                    FIELD(obj, 0x118, int)--;
            }
            if (!FIELD(obj, 0x210, char)) {
                // The attack of the target.
                tgt = info->target;
                if (obj->flags & 0x200000) {
                    if (tgt)
                        tdist = (unsigned)Distance(abs(tgt->pos.x - obj->pos.x), abs(tgt->pos.y - obj->pos.y),
                                                   abs(tgt->pos.z - obj->pos.z) >> 1);
                } else if (tgt) {
                    tpos = &tgt->pos;
                    td = (unsigned)Distance(abs(tpos->x - obj->pos.x), abs(tpos->y - obj->pos.y),
                                            abs(tpos->z - obj->pos.z) >> 1);
                    if (td < FIELD(info, 0xa4, unsigned int) && !FIELD(obj, 0x118, int)) {
                        if (TBLANIM(tb, 0x11)) {
                            anim = 0x11;
                            attack = 1;
                        }
                        if (FIELD(obj, 0x213, char) && TBLANIM(tb, 0x4f)) {
                            anim = 0x4f;
                            attack = 1;
                        }
                        if (TBLANIM(tb, 0x14) && obj->health <= (short)(def->maxhealth >> 1)) {
                            anim = 0x14;
                            attack = 1;
                        }
                        if (td < 0x90000 && TBLANIM(tb, 0x13)) {
                            anim = 0x13;
                            attack = 1;
                        }
                        if (td < 0x30000) {
                            if (TBLANIM(tb, 0x12)) {
                                anim = 0x12;
                                attack = 1;
                            }
                            if (FIELD(obj, 0x213, char) && TBLANIM(tb, 0x50)) {
                                anim = 0x50;
                                attack = 1;
                            }
                        }
                        if ((!FIELD(obj, 0x212, char) || FIELD(obj, 0x212, char) == 3 || FIELD(obj, 0x212, char) == 4)
                            && TBLANIM(tb, 0x56)) {
                            anim = 0x56;
                            attack = 1;
                        }
                        if (tgt->health <= 0 && td < 0x30000 && TBLANIM(tb, 0x45)) {
                            anim = 0x45;
                            FIELD(obj, 0x1dc, int) = 0;
                            attack = 1;
                        }
                        FIELD(obj, 0x118, int) = FIELD(info, 0xc0, int) >> 4;
                    }
                    if (!attack && FIELD(info, 0xa8, int) < FIELD(info, 0xac, int) && info->path != 0x7e) {
                        if (td > FIELD(info, 0xa8, unsigned int)) {
                            dest = *tpos;
                            mode = 1;
                            d = td;
                            stop = 0xa0000;
                        } else if (TBLANIM(tb, 3)) {
                            anim = 3;
                            mode = 7;
                            d = 0;
                        } else {
                            dest = obj->pos;
                            mode = 5;
                            d = 0x140000;
                            stop = 0xa0000;
                        }
                        if (FIELD(obj, 0x213, char) && FIELD(obj, 0x1ac, OBJECT *)
                            && FIELD(obj, 0x1ac, OBJECT *)->side != obj->side) {
                            dest = obj->pos;
                            mode = 5;
                            d = 0x140000;
                            stop = 0xa0000;
                        }
                        if (info->flags & 0x10000) {
                            dest = obj->pos;
                            mode = 5;
                            d = 0x140000;
                            stop = 0xa0000;
                        }
                    }
                } else if (FIELD(obj, 0x1b0, int) && FIELD(obj, 0x1dc, OBJECT *)) {
                    if (FIELD(info, 0xa8, int) < FIELD(info, 0xac, int)) {
                        o = FIELD(obj, 0x1dc, OBJECT *);
                        if (o != obj && o->health <= 0) {
                            if (TBLANIM(tb, 0x45))
                                FIELD(obj, 0x1c0, VECTOR) = o->pos;
                            else
                                FIELD(obj, 0x1dc, int) = 0;
                        }
                        td = (unsigned)Distance(abs(FIELD(obj, 0x1c0, int) - obj->pos.x),
                                                abs(FIELD(obj, 0x1c4, int) - obj->pos.y),
                                                abs(FIELD(obj, 0x1c8, int) - obj->pos.z) >> 1);
                        if ((unsigned int)td > 0x20000) {
                            dest = FIELD(obj, 0x1c0, VECTOR);
                            mode = 2;
                            d = td;
                            stop = 0x20000;
                        } else {
                            anim = 2;
                            o = FIELD(obj, 0x1dc, OBJECT *);
                            if (o != obj && o && o->health <= 0 && TBLANIM(tb, 0x45)) {
                                anim = 0x45;
                                FIELD(obj, 0x1dc, int) = 0;
                            }
                            mode = 8;
                            d = 0;
                        }
                        if ((FIELD(obj, 0x213, char) || (info->flags & 0x10000)) && FIELD(obj, 0x1ac, OBJECT *)
                            && FIELD(obj, 0x1ac, OBJECT *)->side != obj->side) {
                            dest = obj->pos;
                            mode = 5;
                            d = 0x140000;
                            stop = 0xa0000;
                        }
                    }
                } else {
                    FIELD(obj, 0x1dc, int) = 0;
                }
                if (FIELD(obj, 0x118, int))
                    FIELD(obj, 0x118, int)--;
                if (!(info->flags & 0x10000) && obj->unknown164 == 3 && FIELD(obj, 0x118, int))
                    FIELD(obj, 0x118, int)--;
                if (!(info->flags & 0x10000)) {
                    if (tdist < 0x30000 && FIELD(obj, 0x118, int))
                        FIELD(obj, 0x118, int)--;
                    if (tdist < 0xa0000 && FIELD(obj, 0x118, int))
                        FIELD(obj, 0x118, int)--;
                }
                SOLDIERDATA(obj)->unknown1a4 = obj->wantyaw;

                // The aim at the target while it moves.
                aimobj = FIELD(obj, 0x1dc, OBJECT *);
                if (aimobj != obj && info->target) {
                    a = obj->unknown164;
                    if (a == 0x2c || a == 0x30 || a == 0x52 || a == 0x24 || a == 0x4e || a == 0x4a || a == 0x49
                        || a == 0x66 || a == 0x67 || a == 0x57 || a == 0x58 || a == 0x63) {
                        k = (FIELD(info, 0x90, int) * 0x123456 + 0xb60b6) >> 5;
                        ex = (0x20 - (((unsigned int)phase >> 5) & 0x3f)) * k;
                        ey = (0x20 - ((((unsigned int)phase >> 9) + ((unsigned int)phase >> 5)) & 0x3f)) * k;
                        from.x = obj->pos.x;
                        from.y = obj->pos.y;
                        PointPlace(&eye, obj, FIELD(obj, 0x20e, unsigned char));
                        if (aimobj) {
                            GetPlace(&tp, aimobj);
                            FIELD(obj, 0x1c0, VECTOR) = tp;
                            FIELD(obj, 0x1c0, int) = aimobj->pos.x * 17 - aimobj->aim.x * 16;
                            FIELD(obj, 0x1c4, int) = aimobj->pos.y * 17 - aimobj->aim.y * 16;
                            FIELD(obj, 0x1c8, int) = aimobj->pos.z * 5 - aimobj->aim.z * 4;
                        }
                        from.z = eye.pos.z;
                        ax = FIELD(obj, 0x1c0, int);
                        dx = ax - from.x;
                        ay = FIELD(obj, 0x1c4, int);
                        dy = ay - from.y;
                        if ((int)sqrt((double)dx * dx + (double)dy * dy) > 0x30000) {
                            from = eye.pos;
                        } else {
                            from.x += (eye.pos.x - from.x) >> 2;
                            from.y += (eye.pos.y - from.y) >> 2;
                        }
                        dx = ax - from.x;
                        dy = ay - from.y;
                        dz = FIELD(obj, 0x1c8, int) - from.z;
                        yaw = ex - NANGLE2(dy, dx);
                        if (abs(yaw - obj->wantyaw) < 0x2e38e360) {
                            SOLDIERDATA(obj)->unknown1a4 = ex + yaw;
                            SOLDIERDATA(obj)->unknown208 = 1;
                            h = (int)sqrt((double)dx * dx + (double)dy * dy);
                            FIELD(obj, 0x18c, int) = ey - NANGLE2(dz, h);
                            look = 1;
                            td = (unsigned)Distance(abs(dx), abs(dy), abs(dz) >> 1);
                            if (abs(SOLDIERDATA(obj)->unknown1a4 - obj->yaw) < 0x38e38e0
                                && FIELD(obj, 0x118, int) < FIELD(info, 0xc0, int) >> 5
                                && td < FIELD(info, 0xa4, unsigned int) && !(def->flags & 4)) {
                                FIELD(obj, 0x118, int) = FIELD(info, 0xc0, int) >> 4;
                                fire = 1;
                            }
                        }
                    }
                }

                // The aim at the target when it shoots.
                aimobj = FIELD(obj, 0x1dc, OBJECT *);
                if (aimobj != obj && !(obj->flags & 0x200000)) {
                    a = obj->unknown164;
                    if (a == 0x11 || a == 0x12 || a == 0x13 || a == 0x14 || a == 0x68 || a == 0x69 || a == 0x6a
                        || a == 0x6b || a == 0x45 || a == 0x4f || a == 0x50 || a == 0x56 || a == 0x4c || a == 4
                        || a == 5 || a == 6 || a == 0x61 || a == 0x62) {
                        k = (FIELD(info, 0x90, int) * 0x123456 + 0xb60b6) >> 5;
                        ex = (0x20 - (((unsigned int)phase >> 5) & 0x3f)) * k;
                        ey = (0x20 - ((((unsigned int)phase >> 9) + ((unsigned int)phase >> 5)) & 0x3f)) * k;
                        from.x = obj->pos.x;
                        from.y = obj->pos.y;
                        if (info->flags & 0x10000)
                            FIELD(obj, 0x118, int) = FIELD(info, 0xc0, int) >> 4;
                        PointPlace(&eye, obj, FIELD(obj, 0x20e, unsigned char));
                        if (aimobj) {
                            GetPlace(&tp, aimobj);
                            FIELD(obj, 0x1c0, VECTOR) = tp;
                            FIELD(obj, 0x1c0, int) = aimobj->pos.x * 17 - aimobj->aim.x * 16;
                            FIELD(obj, 0x1c4, int) = aimobj->pos.y * 17 - aimobj->aim.y * 16;
                            FIELD(obj, 0x1c8, int) = aimobj->pos.z * 5 - aimobj->aim.z * 4;
                        } else if (obj->attach && p6 == 0x20) {
                            FIELD(obj, 0x1c0, VECTOR) = obj->aim;
                            SinCos2(obj->yaw, &p6, &cs);
                            FIELD(obj, 0x1c8, int) += (obj->pos.z - obj->aim.z) << 5;
                            FIELD(obj, 0x1c0, int) += FixedMul22(cs, 0x640000) + ((obj->pos.x - obj->aim.x) << 5);
                            FIELD(obj, 0x1c4, int) += FixedMul22(p6, 0x640000) + ((obj->pos.y - obj->aim.y) << 5);
                        }
                        ax = FIELD(obj, 0x1c0, int);
                        dx = ax - from.x;
                        from.z = eye.pos.z;
                        ay = FIELD(obj, 0x1c4, int);
                        dy = ay - from.y;
                        if ((int)sqrt((double)dx * dx + (double)dy * dy) > 0x30000) {
                            from = eye.pos;
                        } else {
                            from.x += (eye.pos.x - from.x) >> 2;
                            from.y += (eye.pos.y - from.y) >> 2;
                        }
                        dx = ax - from.x;
                        dy = ay - from.y;
                        yaw = ex - NANGLE2(dy, dx);
                        dz = FIELD(obj, 0x1c8, int) - from.z;
                        SOLDIERDATA(obj)->unknown1a4 = yaw;
                        h = (int)sqrt((double)dx * dx + (double)dy * dy);
                        FIELD(obj, 0x18c, int) = ey - NANGLE2(dz, h);
                        SOLDIERDATA(obj)->unknown208 = 1;
                        look = 1;
                        if (abs(yaw - obj->wantyaw) > 0xfa4fa40)
                            obj->wantyaw = yaw;
                        FIELD(obj, 0x211, char) = 0;
                        if (mode != 5 && mode != 1) {
                            mode = 7;
                            d = 0;
                        }
                        if (info->path == 0x7e) {
                            yaw = obj->wantyaw;
                            a = 0x24;
                            if (obj->info->brain)
                                obj->info->brain->Think(&a);
                            obj->wantyaw = yaw;
                        }
                    }
                }
                // It looks at the player.
                a = obj->unknown164;
                if ((a == 0x5d || a == 7 || a == 8 || a == 9 || a == 0xa || a == 0xb || a == 0xc)
                    && g_PlayerState.player) {
                    dx = g_PlayerState.player->pos.x - obj->pos.x;
                    dy = g_PlayerState.player->pos.y - obj->pos.y;
                    dz = g_PlayerState.player->pos.z - obj->pos.z;
                    yaw = ANGLE2(dy, dx);
                    SOLDIERDATA(obj)->unknown1a4 = yaw;
                    d = (int)sqrt((double)dx * dx + (double)dy * dy);
                    FIELD(obj, 0x18c, int) = ANGLE2(dz, d);
                    SOLDIERDATA(obj)->unknown208 = 0;
                    look = 1;
                    if (abs(yaw - obj->wantyaw) > 0x1fffffe0)
                        obj->wantyaw = yaw;
                    mode = 0;
                    d = 0;
                    FIELD(obj, 0x211, char) = 0;
                }
                if (FIELD(obj, 0x212, char) == 5) {
                    dest = obj->pos;
                    mode = 5;
                    d = 0x140000;
                    stop = 0xa0000;
                }
                if (FIELD(def, 0x798, int) && TBLANIM(tb, 0x4b) && FIELD(obj, 0x204, short) <= 0) {
                    anim = 0x4b;
                    mode = 0;
                    d = 0;
                }
                if (obj->unknown164 == 0x4b)
                    FIELD(obj, 0x204, short) = FIELD(def, 0x798, short);
                if (obj->flags & 0x400000) {
                    mode = 0;
                    d = 0;
                }
                if (info->flags & 2) {
                    mode = 0;
                    d = 0;
                    if (TBLANIM(tb, 0x55))
                        anim = 0x55;
                    else
                        info->flags &= ~2;
                    if (busy && TBLANIM(tb, 0x76))
                        anim = 0x76;
                    if (attack && TBLANIM(tb, 0x63)) {
                        anim = 0x63;
                        mode = 7;
                    }
                } else if (TBLANIM(tb, 0x75)) {
                    a = obj->unknown164;
                    if (a == 0x76 || a == 0x55 || a == 0x74 || a == 0x63) {
                        anim = 0x75;
                        mode = 0;
                        d = 0;
                    }
                }
                if (attack) {
                    d = 0;
                    mode = 7;
                }
                if (g_Unknown7c72c4) {
                    anim = g_Unknown7c72c4;
                    obj->unknown164 = g_Unknown7c72c4;
                    mode = 0;
                    d = 0;
                }
                if (obj->unknown1e0 && FIELD(obj, 0x20c, char)) {
                    if (seatdist > 0x10000) {
                        dest.x = seatx;
                        dest.y = seaty;
                        dest.z = seatz;
                        mode = 6;
                        stop = 0x10000;
                    } else {
                        anim = 0x51;
                        yaw = ((OBJECT *)obj->unknown1e0)->yaw;
                        obj->wantyaw = yaw;
                        SOLDIERDATA(obj)->unknown1a4 = yaw;
                        SOLDIERDATA(obj)->unknown1a0 = yaw;
                        SOLDIERDATA(obj)->unknown19c = yaw;
                        FIELD(obj, 0x18c, int) = 0;
                        look = 1;
                        mode = 0;
                        d = 0;
                    }
                }
                if (!d) {
                    FIELD(obj, 0x211, char) = 0;
                    obj->flags &= ~0x100000;
                } else {
                    // It moves to dest.
                    FIELD(obj, 0x1bc, int) = dest.z;
                    anim = 0x2c;
                    if (FIELD(obj, 0x1b0, int) || FIELD(info, 0x108, char) || FIELD(obj, 0x213, char))
                        anim = 0x24;
                    if ((mode == 2 || mode == 3) && last) {
                        if (d <= 0x22000) {
                            if (stop < 0x12000)
                                anim = 0x2c;
                            if (stop < 0x22000)
                                anim = 0x52;
                        } else if (d <= 0x42000 && stop < 0x22000) {
                            anim = 0x52;
                        }
                    }
                    if (FIELD(obj, 0x1ec, OBJECT *) == obj)
                        FIELD(obj, 0x60, int) += 0x80000000;
                    if (!g_9f2f0f && !FIELD(obj, 0x209, char)) {
                        if (mode != 2 && info->path == 0x7e) {
                            anim = 0x24;
                            if (obj->info->brain)
                                obj->info->brain->Think(&anim);
                            found = 1;
                            if (anim == 1) {
                                if (!(obj->flags & 0x100000)) {
                                    anim = 2;
                                    if (info->target)
                                        anim = 3;
                                } else {
                                    anim = 3;
                                    if (TBLANIM(tb, 0x77))
                                        anim = 0x77;
                                }
                            }
                            mode = 3;
                        } else {
                            if (mode == 5) {
                                if (info->flags & 0x10000)
                                    found = FindPath(obj, &dest, FIELD(obj, 0x212, char) == 5, 2,
                                                     FindNearestNode(&dest, 0x80000, 0));
                                else
                                    found = FindPath(obj, &dest, FIELD(obj, 0x212, char) == 5, 1,
                                                     FindNearestNode(&dest, 0x80000, 0));
                            } else {
                                found = FindPath(obj, &dest, FIELD(obj, 0x212, char) == mode, 0,
                                                 FindNearestNode(&dest, 0x80000, 0));
                            }
                            MoveState(obj, &anim);
                            if (abs(obj->wantyaw - FIELD(obj, 0x60, int)) > 0x38e38e00)
                                anim = 1;
                        }
                    } else {
                        TURNTO();
                        found = 1;
                        if (mode == 5)
                            anim = 1;
                        if (abs(obj->wantyaw - FIELD(obj, 0x60, int)) > 0x15555540)
                            anim = 1;
                    }
                    if (anim == 1) {
                        anim = 3;
                        if (TBLANIM(tb, 0x77))
                            anim = 0x77;
                    }
                    if (!found) {
                        switch (mode) {
                        case 1:
                            anim = 3;
                            break;
                        case 2:
                            anim = 2;
                            FIELD(obj, 0x1dc, int) = 0;
                            break;
                        case 3:
                            TURNTO();
                            mode = 0x21;
                            break;
                        case 4:
                            TURNTO();
                        case 6:
                            TURNTO();
                            mode = 0x42;
                            break;
                        case 5:
                            TURNTO();
                            mode = 0x37;
                            break;
                        }
                    }
                    if (FIELD(obj, 0x1ec, OBJECT *) == obj) {
                        FIELD(obj, 0x60, int) += 0x80000000;
                        obj->wantyaw += 0x80000000;
                    }
                    if (anim == 0x52 && !TBLANIM(tb, 0x52))
                        anim = 0x24;
                    if (anim == 0x24 && !TBLANIM(tb, 0x24))
                        anim = TBLANIM(tb, 0x52) ? 0x52 : 0x2c;
                }
                if ((FIELD(obj, 0x1b0, int) || FIELD(info, 0x108, char)) && anim == 1)
                    anim = info->target ? 3 : 2;
                if (mode == 5 && (anim == 0x77 || anim == 3 || anim == 2 || anim == 1) && !(obj->flags & 0x100000)) {
                    mode = 0;
                    FIELD(obj, 0x211, char) = 0;
                }
                FIELD(obj, 0x212, char) = mode;
                if (FIELD(obj, 0x1ec, OBJECT *) == obj) {
                    look = 1;
                    FIELD(obj, 0x18c, int) = 0;
                    if (anim == 0x52 || anim == 0x24 || anim == 0x2c) {
                        if (TBLANIM(tb, 0x6d))
                            anim = 0x6d;
                    } else if (TBLANIM(tb, 0x6c)) {
                        anim = 0x6c;
                    }
                }
                if (obj->flags & 0x20000) {
                    if ((anim == 0x52 || anim == 0x24 || anim == 0x2c) && TBLANIM(tb, 0x47))
                        anim = 0x47;
                    else if ((anim == 1 || anim == 2 || anim == 3) && TBLANIM(tb, 0x46))
                        anim = 0x46;
                    else if ((anim == 0x11 || anim == 0x12) && TBLANIM(tb, 0x4c))
                        anim = 0x4c;
                }
                if (FIELD(obj, 0x213, char)) {
                    if ((anim == 1 || anim == 2) && TBLANIM(tb, 0x4d))
                        anim = 0x4d;
                    else if ((anim == 0x24 || anim == 0x52) && TBLANIM(tb, 0x4e))
                        anim = 0x4e;
                    FIELD(obj, 0x213, char) = 0;
                }
                if (obj->health <= (short)(def->maxhealth >> 1)) {
                    if ((anim == 0x24 || anim == 0x52) && TBLANIM(tb, 0x67))
                        anim = 0x67;
                    else if (anim == 0x2c && TBLANIM(tb, 0x66))
                        anim = 0x66;
                }
                if (mode == 1) {
                    if (anim == 0x24 && TBLANIM(tb, 0x57))
                        anim = 0x57;
                } else if (mode == 5) {
                    if (anim == 0x24 && TBLANIM(tb, 0x58))
                        anim = 0x58;
                }
                if (FindRenderItemNear(&obj->pos, 0xf0000)) {
                    if (anim == 0x2c) {
                        if (TBLANIM(tb, 0x49))
                            anim = 0x49;
                    } else if ((anim == 0x24 || anim == 0x52) && TBLANIM(tb, 0x4a)) {
                        anim = 0x4a;
                    } else if ((anim == 1 || anim == 2) && TBLANIM(tb, 0x48)) {
                        anim = 0x48;
                    }
                }
            }
            if ((obj->flags & 0x2000) && !(info->flags & 2) && TBLANIM(tb, 0x73))
                anim = 0x73;

            // The new animation: now, or after the one that it plays.
            cur = obj->unknown164;
            if (cur != anim) {
                was1 = 0;
                was2 = 0;
                was3 = 0;
                was4 = 0;
                was55 = 0;
                is1 = 0;
                is2 = 0;
                is3 = 0;
                is4 = 0;
                is55 = 0;
                now = 0;
                if (cur == 0x55)
                    was55 = 1;
                if (cur == 0x46)
                    was1 = 1;
                if (cur == 1)
                    was1 = 1;
                if (cur == 0xf)
                    was1 = 1;
                if (cur == 2)
                    was1 = 1;
                if (cur == 0x10)
                    was1 = 1;
                if (cur == 3)
                    was1 = 1;
                if (cur == 0x48)
                    was1 = 1;
                if (cur == 0x47)
                    was2 = 1;
                if (cur == 0x2c)
                    was2 = 1;
                if (cur == 0x30)
                    was2 = 1;
                if (cur == 0x52)
                    was3 = 1;
                if (cur == 0x24)
                    was4 = 1;
                if (cur == 0x49)
                    was2 = 1;
                if (cur == 0x4a)
                    was4 = 1;
                if (cur == 0x4e)
                    was4 = 1;
                if (cur == 0x67)
                    was4 = 1;
                if (cur == 0x66)
                    was2 = 1;
                if (anim == 0x55)
                    is55 = 1;
                else if (anim == 0x46)
                    is1 = 1;
                else if (anim == 1)
                    is1 = 1;
                else if (anim == 0xf)
                    is1 = 1;
                else if (anim == 2)
                    is1 = 1;
                else if (anim == 0x10)
                    is1 = 1;
                else if (anim == 3)
                    is1 = 1;
                else if (anim == 0x48)
                    is1 = 1;
                else if (anim == 0x47)
                    is2 = 1;
                else if (anim == 0x2c)
                    is2 = 1;
                else if (anim == 0x30)
                    is2 = 1;
                else if (anim == 0x24)
                    is4 = 1;
                else if (anim == 0x52)
                    is3 = 1;
                else if (anim == 0x49)
                    is2 = 1;
                else if (anim == 0x4a)
                    is4 = 1;
                else if (anim == 0x67)
                    is4 = 1;
                else if (anim == 0x66)
                    is2 = 1;
                if (was55 && !is55)
                    now = 1;
                if (was4 && !is4)
                    now = 1;
                if (was3 && !is3)
                    now = 1;
                if (was2 && !is2)
                    now = 1;
                if (was1 && !is1)
                    now = 1;
                if (was2) {
                    if (is3)
                        now = 0;
                    if (is4)
                        now = 0;
                }
                if (was3 && is4)
                    now = 0;
                if (cur == 0x73)
                    now = 1;
                if (cur == 0x55)
                    now = 1;
                if (anim == 0x59 || anim == 0x5a || anim == 0x5b || anim == 0x5c || anim == 0x73 || anim >= 0xb2)
                    now = 1;
                if (!cur || now) {
                    obj->unknown164 = anim;
                    obj->speed = 0;
                } else {
                    obj->speed = anim;
                }
            }

            // A soldier that stands keeps away from the others of its side and
            // from the walls.
            a = obj->unknown164;
            if ((a == 0x4d || a == 2 || a == 0x10) && !(def->flags & 0x200) && !(obj->flags & 0x100000)) {
                o = g_Objects;
                turn = 0;
                cnt = 0;
                if (!(def->flags & 0x1000000)) {
                    FIELD(obj, 0x211, char) = 0;
                    n = 1;
                    for (i = 0; i < g_NumObjects; i++, o++) {
                        if (o->used && !(o->flags & 4) && o != obj && o->side == obj->side) {
                            dx = obj->pos.x - o->pos.x;
                            adx = abs(dx);
                            if (adx <= 0x38000) {
                                dy = obj->pos.y - o->pos.y;
                                ady = abs(dy);
                                if (ady <= 0x38000 && abs(o->pos.z - obj->pos.z) <= 0x18000
                                    && Distance(adx, ady, 0) <= 0x38000
                                    && VisibleParts(obj, o, &obj->pos, &o->pos, 0x4000, 0, 0)) {
                                    turn -= (turn - ANGLE2(dy, dx)) / n;
                                    cnt++;
                                    n++;
                                }
                            }
                        }
                    }
                }
                dir90 = turn + 0x3fffffc0;
                dirm90 = turn - 0x3fffffc0;
                dir180 = turn + 0x7fffff80;
                dir45 = turn + 0x1fffffe0;
                dirm45 = turn - 0x1fffffe0;
                dir135 = turn + 0x5fffffa0;
                dirm135 = turn - 0x5fffffa0;
                wall = obj->pos;
                SinCos2(turn, &sn, &cs);
                wall.x += FixedMul22(cs, 0x30000);
                wall.y += FixedMul22(sn, 0x30000);
                wall.z += 0x4000;
                if (!VisibleParts(obj, obj, &obj->pos, &wall, 0x8000, 0, 0)) {
                    turn += 0x7fffff80 / ++cnt;
                    AWAY(dir90);
                    AWAY(dirm90);
                    AWAY(dir180);
                    AWAY(dir45);
                    AWAY(dirm45);
                    AWAY(dir135);
                    AWAY(dirm135);
                }
                if (cnt)
                    obj->wantyaw = turn;
            }

            // The face of its model.
            if (FIELD(obj, 0x15c, unsigned short))
                GRMFACE(FIELD(obj, 0x15c, unsigned short) & 0x7fff) = (unsigned char)g_TokenClass[obj->unknown164];

            // The object that it looks at.
            if (!(phase & 0xff) || (obj == g_SpeechObj2 && !p5)) {
                best = 0;
                range = 0x140000;
                if (FIELD(info, 0xac, int) < 0x140000)
                    range = FIELD(info, 0xac, int);
                eyepos.x = obj->pos.x + FIELD(obj, 0x3c, int);
                eyepos.y = obj->pos.y + FIELD(obj, 0x40, int);
                eyepos.z = obj->pos.z + FIELD(obj, 0x44, int);
                FIELD(obj, 0x1e4, int) = 0;
                o = g_Objects;
                for (i = 0; i < g_NumObjects; i++, o++) {
                    if (!o->used)
                        continue;
                    dx = o->pos.x - obj->pos.x;
                    adx = abs(dx);
                    if (adx > range)
                        continue;
                    dy = o->pos.y - obj->pos.y;
                    ady = abs(dy);
                    if (ady > range)
                        continue;
                    adz = abs(o->pos.z - obj->pos.z);
                    if (adz > range)
                        continue;
                    if (o == obj)
                        continue;
                    score = (unsigned int)(range - Distance(adx, ady, adz)) >> 16;
                    if (score < 0)
                        continue;
                    wall.x = o->pos.x + FIELD(o, 0x3c, int);
                    wall.y = o->pos.y + FIELD(o, 0x40, int);
                    wall.z = o->pos.z + FIELD(o, 0x44, int);
                    if (obj == g_SpeechObj2 && obj->side && o->side && obj->side == o->side
                        && !FIELD(obj, 0x1b0, int)) {
                        score += 4;
                        FIELD(obj, 0x1e8, int) = 0;
                    }
                    if (o == g_PlayerState.player)
                        score += 2;
                    if ((unsigned int)adz < 0x20000 && abs((int)(ANGLE2(dy, dx) - o->yaw - 0x80000000)) < 0x18e38e20) {
                        score += 4;
                        FIELD(obj, 0x1e8, int) = 0;
                    }
                    if (o == FIELD(obj, 0x1e8, OBJECT *))
                        continue;
                    if (!VisibleParts(obj, o, &eyepos, &wall, 0, 1, 0))
                        continue;
                    if ((o->flags & 4) && !FIELD(obj, 0x1b0, int)) {
                        FIELD(obj, 0x1b0, int) = 0x19;
                        score += 4;
                    }
                    if (obj->side && o->side && o->side != obj->side && !FIELD(obj, 0x1b0, int)) {
                        if (!(info->flags & 1)) {
                            FIELD(obj, 0x1c0, VECTOR) = o->pos;
                            FIELD(obj, 0x1dc, OBJECT *) = o;
                            FIELD(obj, 0x1b0, int) = 0xa;
                        }
                        score += 4;
                    }
                    score += (((unsigned int)phase >> 8) - o->pathid + obj->pathid) & 7;
                    if (score > best && abs(-obj->wantyaw - NANGLE2(dy, dx)) <= 0x31c71c40) {
                        best = score;
                        FIELD(obj, 0x1e4, OBJECT *) = o;
                    }
                }
                FIELD(obj, 0x1e8, int) = FIELD(obj, 0x1e4, int);
            }

            // The head turns to it.
            a = obj->unknown164;
            if (a == 0x55 && TBLANIM(tb, 0x74))
                look = 1;
            if (a == 1 && !TBLANIM(tb, 0xf))
                look = 1;
            if (a == 2 && !TBLANIM(tb, 0x10))
                look = 1;
            if (!look && (o = FIELD(obj, 0x1e4, OBJECT *)) != 0) {
                eyepos.x = obj->pos.x + FIELD(obj, 0x3c, int);
                eyepos.y = obj->pos.y + FIELD(obj, 0x40, int);
                eyepos.z = obj->pos.z + FIELD(obj, 0x44, int);
                wall.x = o->pos.x + FIELD(o, 0x3c, int);
                wall.y = o->pos.y + FIELD(o, 0x40, int);
                wall.z = o->pos.z + FIELD(o, 0x44, int);
                j = phase & 0xc0;
                wall.x += j * 8 - 0x400;
                wall.y += j * 8 - 0x200;
                k = phase & 0x180;
                wall.z += k * 4 - 0x400;
                dx = wall.x - eyepos.x;
                dy = wall.y - eyepos.y;
                dz = wall.z - eyepos.z;
                td = (unsigned)Distance(abs(dx), abs(dy), abs(dz));
                if ((unsigned int)td < 0x190000) {
                    yaw = ANGLE2(dy, dx);
                    if (abs(yaw - obj->wantyaw) < 0x35555520) {
                        SOLDIERDATA(obj)->unknown1a4 = yaw;
                        SOLDIERDATA(obj)->unknown208 = 0;
                        h = (int)sqrt((double)dx * dx + (double)dy * dy);
                        a = ANGLE2(dz, h);
                        if (a > 0x15555540)
                            a = 0x15555540;
                        else if (a < (int)0xeaaaaac0)
                            a = 0xeaaaaac0;
                        FIELD(obj, 0x18c, int) = a;
                        if ((unsigned int)td < 0x20000 && abs((int)(yaw - o->yaw - 0x80000000)) < 0x11c71c60
                            && FIELD(obj, 0x15c, unsigned short)) {
                            if (k == 0x100)
                                GRMFACE(FIELD(obj, 0x15c, unsigned short) & 0x7fff) = 5;
                            if (k == 0x180)
                                GRMFACE(FIELD(obj, 0x15c, unsigned short) & 0x7fff) = 7;
                            if (k == 0x80)
                                GRMFACE(FIELD(obj, 0x15c, unsigned short) & 0x7fff) = 6;
                        }
                        if (obj->unknown164 == 0x55 && TBLANIM(tb, 0x74))
                            obj->unknown164 = 0x74;
                        if (obj->speed == 0x55 && TBLANIM(tb, 0x74))
                            obj->speed = 0x74;
                        if (obj->unknown164 == 1 && TBLANIM(tb, 0xf))
                            obj->unknown164 = 0xf;
                        if (obj->unknown164 == 2 && TBLANIM(tb, 0x10))
                            obj->unknown164 = 0x10;
                        if (obj->speed == 1 && TBLANIM(tb, 0xf))
                            obj->speed = 0xf;
                        if (obj->speed == 2 && TBLANIM(tb, 0x10))
                            obj->speed = 0x10;
                    } else {
                        FIELD(obj, 0x1e4, int) = 0;
                    }
                } else {
                    FIELD(obj, 0x1e4, int) = 0;
                }
            }
        }
    }
    FIELD(obj, 0x68, int) -= (FIELD(obj, 0x68, int) + 4) >> 3;
    FIELD(obj, 0x84, int) -= (FIELD(obj, 0x84, int) + 8) >> 4;
    SOLDIERDATA(obj)->unknown200 -= (SOLDIERDATA(obj)->unknown200 + 4) >> 3;
    if (obj->unknown164 == 0xe)
        SOLDIERDATA(obj)->unknown198 -= (SOLDIERDATA(obj)->unknown198 + 0x10) >> 5;
    else
        SOLDIERDATA(obj)->unknown198 -= (SOLDIERDATA(obj)->unknown198 - obj->roll + 0x10) >> 5;

    // The turn of the body, of the head and of the aim.
    if (!inemp) {
        t = (obj->wantyaw - FIELD(obj, 0x60, int) + 2) >> 2;
        LIMITBUG(t, 0x1e00000);
        FIELD(obj, 0x60, int) += t;
        obj->yaw += t;
        if (!(info->flags & 2)) {
            a = obj->unknown164;
            if ((def->flags & 0x200)
                && !(a == 1 || a == 0x77 || a == 0xf || a == 0x46 || a == 0x48 || a == 0x4d || a == 0x5d
                     || a == 2 || a == 0x10 || a == 0x11 || a == 0x12 || a == 0x13 || a == 0x14 || a == 0x68
                     || a == 0x69 || a == 0x6a || a == 0x6b || a == 0x45 || a == 0x4f || a == 0x50 || a == 0x56
                     || a == 0x4c || a == 3 || a == 4 || a == 5 || a == 6 || a == 7 || a == 8 || a == 9
                     || a == 0xa || a == 0xb || a == 0xc || a == 0xe || a == 0xd)) {
                SOLDIERDATA(obj)->unknown190 += (obj->wantyaw - SOLDIERDATA(obj)->unknown190) >> 1;
                SOLDIERDATA(obj)->unknown194 += (obj->wantyaw - SOLDIERDATA(obj)->unknown190) >> 2;
                SOLDIERDATA(obj)->unknown19c = obj->wantyaw;
                SOLDIERDATA(obj)->unknown1a0 = obj->wantyaw;
            } else {
                m = obj->wantyaw + ((FIELD(obj, 0x60, int) - obj->wantyaw) >> 1);
                e = m - SOLDIERDATA(obj)->unknown19c;
                t = abs(m - SOLDIERDATA(obj)->unknown1a0);
                if ((t > 0x15555540 || !((phase - 0x20) & 0x3f)) && t > 0x38e38e0)
                    SOLDIERDATA(obj)->unknown1a0 = m;
                t = abs(e);
                if ((t > 0x15555540 || !(phase & 0x3f)) && t > 0x38e38e0)
                    SOLDIERDATA(obj)->unknown19c = m;
            }
            if (def->flags & 0x200)
                t = (SOLDIERDATA(obj)->unknown19c - SOLDIERDATA(obj)->unknown190 + 8) >> 4;
            else
                t = (SOLDIERDATA(obj)->unknown19c - SOLDIERDATA(obj)->unknown190 + 2) >> 2;
            LIMIT(t, 0x5000000);
            SOLDIERDATA(obj)->unknown190 += t;
            e = SOLDIERDATA(obj)->unknown190 - FIELD(obj, 0x60, int);
            if (e > 0x20000000)
                SOLDIERDATA(obj)->unknown190 = FIELD(obj, 0x60, int) + 0x20000000;
            if (e < (int)0xe0000000)
                SOLDIERDATA(obj)->unknown190 = FIELD(obj, 0x60, int) - 0x20000000;
            if (def->flags & 0x200)
                t = (SOLDIERDATA(obj)->unknown1a0 - SOLDIERDATA(obj)->unknown194 + 8) >> 4;
            else
                t = (SOLDIERDATA(obj)->unknown1a0 - SOLDIERDATA(obj)->unknown194 + 2) >> 2;
            LIMIT(t, 0x5000000);
            SOLDIERDATA(obj)->unknown194 += t;
            e = SOLDIERDATA(obj)->unknown194 - FIELD(obj, 0x60, int);
            if (e > 0x20000000)
                SOLDIERDATA(obj)->unknown194 = FIELD(obj, 0x60, int) + 0x20000000;
            if (e < (int)0xe0000000)
                SOLDIERDATA(obj)->unknown194 = FIELD(obj, 0x60, int) - 0x20000000;
        } else {
            SOLDIERDATA(obj)->unknown190 = FIELD(obj, 0x60, int);
            SOLDIERDATA(obj)->unknown194 = FIELD(obj, 0x60, int);
        }
        if (SOLDIERDATA(obj)->unknown208) {
            t = (SOLDIERDATA(obj)->unknown1a4 - obj->yaw + 2) >> 2;
            LIMITBUG(t, 0x1e00000);
            obj->yaw += t;
            t = (FIELD(obj, 0x18c, int) - obj->pitch + 2) >> 2;
            LIMITBUG(t, 0x1e00000);
            obj->pitch += t;
        } else {
            t = (SOLDIERDATA(obj)->unknown1a4 - obj->yaw + 4) >> 3;
            LIMITBUG(t, 0xe00000);
            obj->yaw += t;
            t = (FIELD(obj, 0x18c, int) - obj->pitch + 4) >> 3;
            LIMITBUG(t, 0xc00000);
            obj->pitch += t;
        }
    } else {
        // It uses an emplaced weapon.
        if (FIELD(obj->attached->def, 0x790, int) == 1) {
            FIELD(obj, 0x60, int) = obj->attached->yaw;
            SOLDIERDATA(obj)->unknown190 = obj->attached->yaw;
            SOLDIERDATA(obj)->unknown194 = obj->attached->yaw;
            SOLDIERDATA(obj)->unknown19c = obj->attached->yaw;
            SOLDIERDATA(obj)->unknown1a0 = obj->attached->yaw;
        } else {
            FIELD(obj, 0x60, int) = obj->yaw;
            SOLDIERDATA(obj)->unknown190 = obj->yaw;
            SOLDIERDATA(obj)->unknown194 = obj->yaw;
            SOLDIERDATA(obj)->unknown19c = obj->yaw;
            SOLDIERDATA(obj)->unknown1a0 = obj->yaw;
        }
        obj->unknown164 = 0x61;
        obj->carrier = obj->attached->carrier;
        obj->speed = 0;
        if (FIELD(obj->attached->def, 0x790, int) == 1 && TBLANIM(tbl, 0x62))
            obj->unknown164 = 0x62;
        t = (SOLDIERDATA(obj)->unknown1a4 - obj->yaw + 2) >> 2;
        LIMIT(t, 0x2000000);
        obj->yaw += t;
        obj->pitch += (FIELD(obj, 0x18c, int) - obj->pitch + 4) >> 3;
        EwepAttach(obj, obj->attached);
    }
    e = obj->yaw - FIELD(obj, 0x60, int);
    if (e > 0x40000000)
        obj->yaw = FIELD(obj, 0x60, int) + 0x40000000;
    if (e < (int)0xc0000000)
        obj->yaw = FIELD(obj, 0x60, int) - 0x40000000;

    // The step of the animation in the direction of the body, and the
    // place of the eyes.
    if (obj->unknown164 == 0x73)
        state[0] = 0x400;
    SinCos2(FIELD(obj, 0x60, int), &sn, &cs);
    t = FixedMul22(cs, state[0]) - FixedMul22(sn, state[1]);
    state[1] = FixedMul22(sn, state[0]) + FixedMul22(cs, state[1]);
    state[0] = t;
    h = state[4] - state[3];
    if (h < 0x9000)
        h = 0x9000;
    SinCos(FIELD(obj, 0x84, int), &cs, &sn);
    ez = FixedMul22(sn, h);
    lat = FixedMul22(cs, h) * 3 >> 2;
    SinCos(obj->yaw, &cs, &sn);
    FIELD(obj, 0x3c, int) = FixedMul22(cs, lat);
    FIELD(obj, 0x40, int) = -FixedMul22(sn, lat);
    FIELD(obj, 0x44, int) = ez;

    if (inemp) {
        o = info->target;
        if (o && !phase3 && !((o->pos.x - o->pos.y + phase) & 0x40)) {
            obj->weapondef = obj->attached->weapondef;
            if ((unsigned)Distance(abs(info->target->pos.x - obj->pos.x), abs(info->target->pos.y - obj->pos.y),
                                   abs(info->target->pos.z - obj->pos.z) >> 1) < FIELD(info, 0xa4, unsigned int)
                && FIELD(obj, 0xdc, char *) && !FIELD(FIELD(obj, 0xdc, char *), 0x2c, int))
                FIELD(FIELD(obj, 0xdc, char *), 0x30, int) = 2;
        }
        if (!(phase & 7)) {
            obj->pos.z -= state[3];
            MoveSoldier(obj, state[3], state[4]);
            obj->pos.z += state[3];
        }
        return;
    }

    // The events of the animation: sounds, steps, shots.
    if ((phase & 1) && g_AnimEvents) {
        if (g_AnimEvents & 0x20)
            PlaySound3(FIELD(def, 0x778, int), &obj->pos, obj);
        if (g_AnimEvents & 0x40)
            PlaySound3(FIELD(def, 0x77c, int), &obj->pos, obj);
        if (g_AnimEvents & 0x80)
            PlaySound3(FIELD(def, 0x780, int), &obj->pos, obj);
        if (g_AnimEvents & 0x100)
            PlaySound3(FIELD(def, 0x784, int), &obj->pos, obj);
        if (g_AnimEvents & 0x200)
            PlaySound3(FIELD(def, 0x788, int), &obj->pos, obj);
        if (g_AnimEvents & 0x400)
            PlaySound3(FIELD(def, 0x78c, int), &obj->pos, obj);
        if (g_AnimEvents & 1) {
            obj->pos.z -= state[3];
            if (obj->pos.z < g_b63374)
                PlaySound3(FIELD(def, 0x774, int), &obj->pos, obj);
            else if (obj->carrier)
                PlaySound3(FIELD(def, 0x76c, int), &obj->pos, obj);
            else
                PlaySound3(FIELD(def, 0x764, int), &obj->pos, obj);
            obj->pos.z += state[3];
        }
        if (g_AnimEvents & 2) {
            obj->pos.z -= state[3];
            if (obj->pos.z < g_b63374)
                PlaySound3(FIELD(def, 0x774, int), &obj->pos, obj);
            else if (obj->carrier)
                PlaySound3(FIELD(def, 0x770, int), &obj->pos, obj);
            else
                PlaySound3(FIELD(def, 0x768, int), &obj->pos, obj);
            obj->pos.z += state[3];
        }
        if (g_AnimEvents & 4) {
            PointPlace(&shot, obj, FIELD(obj, 0x20d, unsigned char));
            obj->weapondef = FIELD(obj, 0x1f0, int);
            if (FIELD(obj, 0x1f0, int)) {
                ShotEffects(&shot, obj, FIELD(obj, 0x1f0, int));
                obj->weapondef = 0;
                obj->flags |= 0x4000;
            }
            FIELD(obj, 0x1a8, OBJECT *) = info->target;
        }
        if (g_AnimEvents & 8)
            fire = 1;
        if (g_AnimEvents & 0x10) {
            PointPlace(&shot, obj, FIELD(obj, 0x20f, unsigned char));
            obj->weapondef = FIELD(obj, 0x1fc, int);
            if (FIELD(obj, 0x1fc, int)) {
                ShotEffects(&shot, obj, FIELD(obj, 0x1fc, int));
                obj->weapondef = 0;
                obj->flags |= 0x4000;
            }
            FIELD(obj, 0x1a8, OBJECT *) = info->target;
        }
    }
    if (fire == 1) {
        PointPlace(&shot, obj, FIELD(obj, 0x20e, unsigned char));
        if (FIELD(obj, 0x1f4, int)) {
            obj->weapondef = FIELD(obj, 0x1f4, int);
            ShotEffects(&shot, obj, FIELD(obj, 0x1f4, int));
            obj->weapondef = 0;
            obj->flags |= 0x4000;
            FIELD(obj, 0x204, short)--;
        }
        if (FIELD(obj, 0x1f8, int) && FIELD(obj, 0x1f8, int) != FIELD(obj, 0x1f4, int)) {
            obj->weapondef = FIELD(obj, 0x1f8, int);
            ShotEffects(&shot, obj, FIELD(obj, 0x1f8, int));
            obj->weapondef = 0;
            obj->flags |= 0x4000;
        }
        FIELD(obj, 0x1a8, OBJECT *) = info->target;
    }

    // The move.
    obj->vel.x = (obj->vel.x * 7 + 4) >> 3;
    obj->vel.y = (obj->vel.y * 7 + 4) >> 3;
    if (abs(obj->vel.x) <= 8)
        obj->vel.x = 0;
    if (abs(obj->vel.y) <= 8)
        obj->vel.y = 0;
    if ((OBJECT *)obj->unknown1e0 == obj) {
        obj->pos.x += (FIELD(obj, 0x1b4, int) - obj->pos.x) >> 3;
        obj->pos.y += (FIELD(obj, 0x1b8, int) - obj->pos.y) >> 3;
        if (obj->pos.z < FIELD(obj, 0x1bc, int))
            obj->pos.z = FIELD(obj, 0x1bc, int);
    } else if (obj->unknown1e0 && FIELD(obj, 0x20c, char) && seatdist < 0x24000) {
        obj->vel.x = 0;
        obj->vel.y = 0;
        if (seatdist < 0x4000) {
            obj->pos.x = seatx;
            obj->pos.y = seaty;
        } else {
            obj->pos.x += (seatx - obj->pos.x + 8) >> 4;
            obj->pos.y += (seaty - obj->pos.y + 8) >> 4;
        }
        if (obj->pos.z > seatz + 0xc000) {
            obj->vel.z -= 0xa7;
            if (obj->vel.z < -0x4000)
                obj->vel.z = -0x4000;
            obj->pos.z += obj->vel.z;
        } else {
            obj->pos.z += (seatz - obj->pos.z + 4) >> 3;
        }
        return;
    }
    if (obj->flags & 0x20000)
        state[2] = 0;
    if (obj->flags & 0x400000) {
        state[1] = 0;
        state[0] = 0;
    }
    obj->pos.x += obj->vel.x + state[0];
    obj->pos.y += obj->vel.y + state[1];
    obj->pos.z += state[2];
    if (!phase3) {
        oldz = obj->pos.z;
        if (info->flags & 0x40000) {
            obj->vel.z = (FIELD(obj, 0x1bc, int) - obj->pos.z + 4) >> 3;
            if (obj->vel.z > 0x10000)
                obj->vel.z = 0x10000;
        } else if (!(obj->flags & 0x420000)) {
            obj->vel.z -= 0xd00;
        }
        if (obj->vel.z < -0x10000)
            obj->vel.z = -0x10000;
        obj->pos.z += obj->vel.z - state[3];
        r = MoveSoldier(obj, state[3], state[4]);
        obj->pos.z += state[3];
        if (r <= 0) {
            obj->pos.z -= r;
            oldz = obj->pos.z;
            obj->vel.z = 0;
            if (obj->flags & 0x2000) {
                PlaySound3((obj->flags & 4) ? FIELD(def, 0x75c, int) : FIELD(def, 0x760, int), &obj->pos, obj);
                obj->flags &= ~0x2000;
            }
        } else if (r > 0xf000 && !(obj->flags & 0x422000)) {
            tb = FIELD(FIELD(obj, 0x27c, char *), 0x48, int *);
            obj->flags |= 0x2000;
            if (!(obj->flags & 4)) {
                if (!(info->flags & 2) && TBLANIM(tb, 0x73))
                    obj->unknown164 = 0x73;
                obj->speed = 0;
            }
        }

        // The ladder.
        if ((obj->flags & 0x400000) && !(obj->flags & 4)) {
            wall = obj->pos;
            obj->vel.z = 0;
            SinCos2(FIELD(obj, 0x60, int), &sn, &cs);
            wall.x += FixedMul22(cs, 0x14000);
            wall.y += FixedMul22(sn, 0x14000);
            if (obj->unknown164 != 0x20) {
                o = g_Objects;
                for (i = 0; i < g_NumObjects; i++, o++) {
                    if (o->used && !(o->flags & 4) && o != obj
                        && abs(wall.x - o->pos.x) <= 0x12000 && abs(wall.y - o->pos.y) <= 0x12000
                        && wall.z + (obj->radius >> 1) >= o->pos.z - (o->radius >> 1) && wall.z <= o->pos.z) {
                        obj->unknown164 = 0x1e;
                        goto ladder;
                    }
                }
            }
            if (!g_965158) {
                SinCos2(g_PartsPitch, &seaty, &seatx);
                obj->pos.x += FixedMul22(seatx, 0x800);
                obj->pos.y += FixedMul22(seaty, 0x800);
            }
            if (TBLANIM(tbl, 0x20) && obj->pos.z > g_PartsPos.z - 0xc000)
                obj->unknown164 = 0x20;
            else
                obj->unknown164 = 0x1f;
        }
ladder:

        // The water.
        lvl = FIELD(obj, 0x44, int) >> 1;
        if ((!(obj->flags & 0x20000)) * (lvl + 0x6000) + obj->pos.z - 0x3000 < g_b63374
            && !(obj->flags & 0x400000)) {
            dz = state[3];
            if (dz > 0)
                dz = 0;
            obj->pos.z = g_b63374
                - (int)(sin((((obj->pos.x + obj->pos.y) >> 12) + g_Frame * 4) * 0.00390625f * 3.1) * -1224.0)
                - lvl - 0x4c9 + dz;
            if (!(obj->flags & 0x20000)) {
                memset(&p, 0, sizeof(p));
                if (obj->flags & 0x2000)
                    p.particle = g_Effect_SmlSplash;
                else
                    p.particle = g_Effect_sboatwake;
                p.pos.z = g_b63374;
                p.pos.x = obj->pos.x;
                p.pos.y = obj->pos.y;
                p.type = 1;
                p.target = obj;
                p.dir.x = 0;
                p.dir.y = 0;
                p.dir.z = 0xffff8000;
                p.name = 0;
                SpawnParticle(&p, 0);
                ServerTextPlace((obj->flags & 0x2000) ? g_Snd_BODYWATER1 : g_Snd_SURFACE_WTR, &obj->pos);
            }
            obj->flags = (obj->flags & ~0x2000) | 0x20000;
        } else {
            obj->flags &= ~0x20000;
        }
        FIELD(obj, 0x80, int) = (obj->pos.z - oldz + 2) >> 2;
        obj->pos.z = oldz;
    }
    obj->pos.z += FIELD(obj, 0x80, int);
}

// 0x47c8b0: the object that obj carries.
DFINT CarriedObject(OBJECT *obj)
{
    return obj->unknown1e0;
}

// 0x47c8c0: obj takes the seat seat (the user point seat - 1 of the
// model of veh), unless it is in a seat already or another object is at
// that place (0x4000 in each direction). 1 if it takes it.
int TakeSeat(OBJECT *obj, OBJECT *veh, char seat)
{
    MODEL *m;
    USERPOINT *pt;
    int i;
    OBJECT *o;
    PLACE p;

    if (!obj)
        return 0;
    if (!obj->info)
        return 0;
    if (obj->unknown1e0)
        return 0;
    if (veh && seat) {
        m = veh->model;
        pt = &m->points[seat - 1];
        UpdateObjMatrix(veh);
        PartPointPlace(&p.pos, OBJMATRIX(veh)->m, 0, veh, pt, m);
        o = g_Objects;
        for (i = 0; i < g_NumObjects; i++, o++) {
            if (o->used && !(o->flags & 4) && o != obj
                && abs(p.pos.x - o->pos.x) <= 0x4000
                && abs(p.pos.y - o->pos.y) <= 0x4000
                && abs(p.pos.z - o->pos.z) <= 0x4000)
                return 0;
        }
    }
    obj->info->flags |= 2;
    obj->unknown1e0 = (DFINT)veh;
    FIELD(obj, 0x20c, char) = seat;
    return 1;
}

// 0x47ca40: obj drops what it carries if it is what.
int DropCarried(OBJECT *obj, int what)
{
    if (!obj)
        return 0;
    if (!obj->info)
        return 0;
    if (!obj->unknown1e0)
        return 0;
    if (obj->unknown1e0 != what)
        return 0;
    obj->info->flags &= ~2;
    obj->unknown1e0 = 0;
    FIELD(obj, 0x20c, char) = 0;
    return 1;
}

// ---- 0x47ca90 PlayerSoldierUpdate and its declarations (u2) ----
extern "C" {
void PlayerSoldierUpdate(OBJECT *obj);
void UseVehicle(OBJECT *obj);                                // 0x430540 (control.cpp)
int IsThirdPerson(void);                                     // 0x52ce00 (shaders.cpp)
OBJECT *RayHit(OBJECT *from, PLACE *a, PLACE *b, int flags); // 0x4c3700 (scan.cpp)
OBJECT *RayHitObject(OBJECT *from, PLACE *a, PLACE *b);      // 0x4c3d80 (scan.cpp)
void PlayerHitFlash(OBJECT *obj, VECTOR *pos);               // 0x4898b0 (player.cpp)
void ObjectGone(OBJECT *obj);                                // 0x4a6010 (srvgame.cpp)
void DropObject(OBJECT *obj);                                // 0x43d420
void FreeObject(OBJECT *obj);                                // 0x4418b0
void StopEffect(EFFECT *effect);                             // 0x55d190
EFFECT *SpawnParticle(PARTICLE *p, EFFECTPARAMS *params);    // 0x55bf40 (ptlfiles.cpp)
int PlaySound3(DFINT soundset, VECTOR *pos, OBJECT *obj);      // 0x4be5d0 (dbf.cpp)
void SetMusicVar(int var, int val);                          // 0x561140
void snd_SetMode(int mode);                                  // 0x56b970
int file_Exists(char *name);                                 // 0x564040
int GetAmmo(int cls, OBJECT *obj);                           // 0x4cd070 (weapon.cpp)
int UseAmmo(int n, int cls, OBJECT *obj);                    // 0x4cd0b0 (weapon.cpp)
int GetCharValue(char id, char attr, int *out);              // 0x418f70 (chardefs.cpp)
int GetUnk680d0c(void);                                      // 0x4072d0 (ainode.cpp)
void GroundSlope(int x, int y, int *dx, int *dy);            // 0x5404c0 (polytrnmp.cpp)
int BuildUnknown423710(int *buf, int size);                  // 0x423710 (clientmsg.cpp)
char *ServerGetPlayer(int i);                                // 0x4b15e0 (units.cpp: a SVRPLAYER)
short NextSeq(char *pl);                                     // 0x4b1340 (units.cpp)
short ResetSeq(char *pl);                                    // 0x4b1360 (units.cpp)
void ServerTextPlace(DFINT rec, VECTOR *pos);                  // 0x4a8000 (srvgame.cpp)
void Ele1Update(OBJECT *obj, int event, int arg);            // 0x467470 (itemdefs.cpp)
}
int ChooseAnim(OBJECT *obj, int kind, int side, int flags);  // 0x43dc00 (dlgitems.cpp)

extern int g_AnimEvents;                                     // 0x683f04 (animmap.c), the events of the frame
extern char g_TokenClass[256];                               // 0x9d7b94 (script.cpp)
#include "camera.h"                                     // g_CamMode .. g_CamHeight
// g_96c768: a field of g_PlayerState (player.h)
// g_96c76c: a field of g_PlayerState (player.h)
extern int g_9f217c;                                         // 0x9f217c, -1: easy, 1: hard
#define g_b63584 (*(int *)((char *)&g_Sky + 0x264)) // 0xb63584, g_Sky.fogdist, the range of the near objects
extern char g_9f1f62[];                                      // 0x9f1f62, the name of the next map
extern int g_9f1fc4;                                         // 0x9f1fc4 (links.cpp)
extern int g_GameState;                                      // 0x9f3704 (gameloop.cpp)
extern "C++" int g_VarTSSN;                                  // (its file)
#define g_9d7b20 (*(int *)((char *)&g_VarTSSN))              // 0x9d7b20
extern int g_Poof;                                           // 0x7c724c (client.cpp)
// A region of the map (script.h's REGION, 0x24 bytes).
struct REGION {
    int x1, y1, z1;                             // +0x00
    int x2, y2, z2;                             // +0x0c
    int type;                                   // +0x18
    int id;                                     // +0x1c
    int unknown20;                              // +0x20
};
extern int g_NumRegions;                                     // 0x70ede8
extern REGION g_Regions[];                                   // 0x70edf0
extern DFINT g_Snd_TO_CROUCH;                                  // 0xa02224
extern DFINT g_Snd_TO_PRONE;                                   // 0xa02228
extern DFINT g_Snd_TO_STAND;                                   // 0xa0222c
extern DFINT g_Snd_BODYWATER1;                                 // 0xa021ec
extern DFINT g_Snd_SURFACE_WTR;                                // 0xa021f0
extern int g_Effect_sboatwake;                               // 0xe91dc4 (ptlfiles.cpp)
extern int g_Effect_SmlSplash;                               // 0xe91e4c (ptlfiles.cpp)
struct GAMESCORE;
extern GAMESCORE g_GameStats;                                // 0x9f72e0 (stats.h)
#define g_GameWinner (*(int *)&g_GameStats)                  // 0x9f72e0
// Fields of g_MapHeader (0x715698, a MAPHEADER of items.cpp: 0x268 bytes).
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698
#define g_MapFlags (*(int *)((char *)&g_MapHeader + 0x88))   // 0x715720
#define g_MapHeal (*(int *)((char *)&g_MapHeader + 0x108))   // 0x7157a0
#define g_MapArmor (*(int *)((char *)&g_MapHeader + 0x10c))  // 0x7157a4
#define g_MapMusic (*(int *)((char *)&g_MapHeader + 0x114))  // 0x7157ac
extern WEAPONDEF g_WeaponDefs[];                             // 0xa05360 (weapon.cpp)

// The fields of a soldier that PlayerSoldierUpdate uses.
#define PS_KEYS(o) FIELD(o, 0x100, int)                     // the keys of the move
#define PS_BODYYAW(o) FIELD(o, 0x60, int)                   // the yaw of the body
#define PS_BODYPITCH(o) FIELD(o, 0x64, int)
#define PS_LEAN(o) FIELD(o, 0x84, int)
#define PS_TIMER(o) FIELD(o, 0x118, int)
#define PS_ANIM(o) FIELD(o, 0x164, int)                     // the animation
#define PS_NEXTANIM(o) FIELD(o, 0x160, int)
#define PS_ANIMOBJ(o) FIELD(o, 0x27c, char *)
// The animation n of the soldier is not the default one.
#define PS_HASANIM(n) (anims[n] != anims[0])
// The soldier leaves the ladder: a step back.
#define PS_OFFLADDER(yaw) { \
    SinCos2(yaw, &s, &c); \
    obj->pos.x -= FixedMul22(c, 0x8000); \
    obj->pos.y -= FixedMul22(s, 0x8000); \
    obj->flags &= ~0x400000; \
}

// The length of (x, y), rounded by the FPU.
inline int FlatLength(int x, int y)
{
#ifdef DFSRC_NOASM
    x = dfsrc_length3(x, y, 0);
#else
    __asm {
        fild x
        fmul st, st(0)
        fild y
        fmul st, st(0)
        faddp st(1), st
        fsqrt
        fistp x
    }
#endif
    return x;
}

// near: the stack slots (retail keeps temporaries in the slot of obj), the
// order of the fixed-point products of the move with the carrier, and the
// loads and stores of the fields of SOLDIER.
// 0x47ca90: the update of the soldier of the player (the type "org2"):
// the turn of the body to the view, the move to the seat that it takes,
// the death, the aim point of the view, the move with the carrier, the
// health, the armour and the music of the regions, the animation of the
// stance and the move, the ladders, the jump, the fall and the water.
void PlayerSoldierUpdate(OBJECT *obj)
{
    OBJDEF *def = obj->def;
    OBJINFO *info = obj->info;
    char *animobj = PS_ANIMOBJ(obj);
    int frame = g_Frame;
    int *anims = FIELD(animobj, 0x48, int *);
    int keys = PS_KEYS(obj);
    int dir = keys & 7;
    int move = (keys >> 19) & 3;
    int crouch = ((unsigned int)keys >> 6) & 1;
    int prone;
    int riding;
    int step[5];
    int s, c;
    int d, h, n;
    int r;
    OBJECT *o;

    prone = !(obj->flags & 0x422000) && (keys & 0x20) ? 1 : 0;
    riding = obj->attach && obj->health > 0 ? 1 : 0;
    step[0] = 0;
    step[1] = 0;
    step[2] = 0;
    step[3] = 0;
    step[4] = 0;
    if (animobj)
        AnimStep(step, (DFINT)animobj, obj);
    if (obj->flags & 0x40) {
        obj->flags &= ~0x40;
        UseVehicle(obj);
        if (obj->info->flags & 2)
            PS_ANIM(obj) = 0x5e;
    }
    obj->aim.x = obj->pos.x;
    obj->aim.y = obj->pos.y;
    obj->aim.z = obj->pos.z;
    if (FIELD(obj, 0x15c, unsigned short))
        GRMINST::all[FIELD(obj, 0x15c, unsigned short) & 0x7fff].unknown34 =
            (unsigned char)g_TokenClass[PS_ANIM(obj)];
    if (obj->weapondef != FIELD(obj, 0x214, unsigned char)) {
        FIELD(obj, 0x214, char) = (char)obj->weapondef;
        FIELD(obj, 0x215, char) = 10;
    }
    if (riding && !obj->attached->def)
        riding = 0;
    if (info) {
        unsigned short node;

        if (riding || (info->flags & 2))
            prone = 0;
        node = FindNearestNode(&obj->pos, 0x80000, 0);
        if (node != 0xffff && node < g_AINodes.count && obj->info->ainode != node) {
            obj->info->lastainode = obj->info->ainode;
            obj->info->ainode = node;
        }
    }
    if (obj == g_PlayerState.player)
#ifdef DFSRC_NOASM
        ;
#else
        __asm nop;
#endif
    else if (g_IsHost)
#ifdef DFSRC_NOASM
        ;
#else
        __asm nop;
#endif
    else
#ifdef DFSRC_NOASM
        ;
#else
        __asm nop;
#endif
    if (obj == g_PlayerState.player && (frame & 1)) {
        PlayerTurnKeys();
        BobView();
    }

    // The yaw of the body.
    if (!riding) {
        if (info && !(info->flags & 2) && !(obj->flags & 0x400000)) {
            int yaw;
            int da;
            int db;

            d = PS_ANIM(obj);
            if (d == 1 || d == 0xf || d == 0x46 || d == 0x48 || d == 0x4d || d == 0x5d || d == 2
                || d == 0x10 || d == 0x11 || d == 0x12 || d == 0x13 || d == 0x14 || d == 0x68
                || d == 0x69 || d == 0x6a || d == 0x6b || d == 0x45 || d == 0x4f || d == 0x50
                || d == 0x56 || d == 0x4c || d == 3 || d == 4 || d == 5 || d == 6 || d == 7
                || d == 8 || d == 9 || d == 0xa || d == 0xb || d == 0xc || d == 0xe || d == 0xd) {
                yaw = obj->yaw;
                da = yaw - SOLDIERDATA(obj)->unknown190;
                db = abs(yaw - SOLDIERDATA(obj)->unknown194);
                if ((db > 0x15555540 || !((frame - 0x20) & 0x3f)) && db > 0x38e38e0)
                    SOLDIERDATA(obj)->unknown1a0 = yaw;
                da = abs(da);
                if ((da > 0x15555540 || !(frame & 0x3f)) && da > 0x38e38e0)
                    SOLDIERDATA(obj)->unknown19c = obj->yaw;
            } else {
                SOLDIERDATA(obj)->unknown19c = obj->yaw;
                SOLDIERDATA(obj)->unknown1a0 = obj->yaw;
            }
            d = (SOLDIERDATA(obj)->unknown19c - SOLDIERDATA(obj)->unknown190 + 2) >> 2;
            if (d > 0x5000000)
                d = 0x5000000;
            else if (d < -0x5000000)
                d = -0x5000000;
            SOLDIERDATA(obj)->unknown190 += d;
            d = SOLDIERDATA(obj)->unknown190 - obj->yaw;
            if (d > 0x30000000)
                SOLDIERDATA(obj)->unknown190 = obj->yaw + 0x30000000;
            if (d < -0x30000000)
                SOLDIERDATA(obj)->unknown190 = obj->yaw - 0x30000000;
            d = (SOLDIERDATA(obj)->unknown1a0 - SOLDIERDATA(obj)->unknown194 + 2) >> 2;
            if (d > 0x5000000)
                d = 0x5000000;
            else if (d < -0x5000000)
                d = -0x5000000;
            SOLDIERDATA(obj)->unknown194 += d;
            d = SOLDIERDATA(obj)->unknown194 - obj->yaw;
            if (d > 0x30000000)
                SOLDIERDATA(obj)->unknown194 = obj->yaw + 0x30000000;
            if (d < -0x30000000)
                SOLDIERDATA(obj)->unknown194 = obj->yaw - 0x30000000;
            PS_BODYYAW(obj) = ((SOLDIERDATA(obj)->unknown190 - SOLDIERDATA(obj)->unknown194) >> 1)
                + SOLDIERDATA(obj)->unknown194;
        } else {
            int body = PS_BODYYAW(obj);
            OBJECT *carried;

            d = obj->yaw - body;
            if (d > 0x50000000)
                obj->yaw = body + 0x50000000;
            if (d < -0x50000000)
                obj->yaw = body - 0x50000000;
            carried = (OBJECT *)obj->unknown1e0;
            SOLDIERDATA(obj)->unknown190 = body;
            SOLDIERDATA(obj)->unknown194 = PS_BODYYAW(obj);
            if (carried && FIELD(obj, 0x20c, unsigned char)) {
                int dist;
                int ang;
                char *pt;
                MODEL *model;
                VECTOR pos;
                VECTOR dirv;

                // The soldier goes to the seat that it takes.
                model = carried->model;
                pt = FIELD(model, 0xb4, char *) + FIELD(obj, 0x20c, unsigned char) * 0x30 - 0x30;
                if (!(carried->flags & 0x80000)) {
                    if (carried->unknown12c)
                        PlaceMatrixEx((MATRIX *)((char *)carried + 0x88), &carried->place, carried->unknown12c);
                    else if (carried->def && carried->def->unknown184)
                        PlaceMatrixEx((MATRIX *)((char *)carried + 0x88), &carried->place, carried->def->unknown184);
                    else
                        PlaceMatrix((MATRIX *)((char *)carried + 0x88), &carried->place);
                }
                PartPointPlace(&pos, (int *)((char *)carried + 0x88), &dirv, carried, (USERPOINT *)pt, model);
                dist = FlatLength(pos.x - obj->pos.x, pos.y - obj->pos.y);
                ang = (int)(atan2((double)dirv.y, (double)dirv.x) * RAD2ANGLE);
                if (dist > 0x1000) {
                    obj->pos.x += (pos.x - obj->pos.x + 8) >> 4;
                    obj->pos.y += (pos.y - obj->pos.y + 8) >> 4;
                    obj->pos.z = pos.z;
                    d = (ang - PS_BODYYAW(obj) + 8) >> 4;
                    PS_BODYYAW(obj) += d;
                    obj->yaw += d;
                    SOLDIERDATA(obj)->unknown190 += d;
                    SOLDIERDATA(obj)->unknown194 += d;
                    SOLDIERDATA(obj)->unknown19c += d;
                    SOLDIERDATA(obj)->unknown1a0 += d;
                } else {
                    FIELD(obj, 0x20c, char) = 0;
                    obj->pos.x = pos.x;
                    obj->pos.y = pos.y;
                    obj->pos.z = pos.z;
                    PS_BODYYAW(obj) = ang;
                }
            }
        }
    } else if (obj->attached->def->delay == 1) {
        PS_BODYYAW(obj) = obj->attached->yaw;
        SOLDIERDATA(obj)->unknown190 = obj->attached->yaw;
        SOLDIERDATA(obj)->unknown194 = obj->attached->yaw;
        SOLDIERDATA(obj)->unknown19c = obj->attached->yaw;
        SOLDIERDATA(obj)->unknown1a0 = obj->attached->yaw;
    } else {
        PS_BODYYAW(obj) = obj->yaw;
        SOLDIERDATA(obj)->unknown190 = obj->yaw;
        SOLDIERDATA(obj)->unknown194 = obj->yaw;
        SOLDIERDATA(obj)->unknown19c = obj->yaw;
        SOLDIERDATA(obj)->unknown1a0 = obj->yaw;
    }

    if (obj->delay <= 0 && obj->func22c)
        obj->func22c(obj, 0, 0);
    obj->delay--;

    // The death.
    if (obj->health <= 0 && !(obj->flags & 4)) {
        if (g_Multiplayer && g_9f2194 && obj == g_PlayerState.player)
            g_96c768 = 0;
        if (obj->hitmask & 1) {
            FIELD(obj, 0x206, short) = 0;
            PS_TIMER(obj) = def->delayrandom - 0x3d;
        } else {
            PS_TIMER(obj) = def->delayrandom;
            n = !(g_MapFlags & 0x100000) ? def->deathsound : FIELD(def, 0x758, int);
            if (n)
                PlaySound3(n, &obj->pos, obj);
        }
        if (!obj->anim) {
            obj->anim = ChooseAnim(obj, 0, 0, 4);
            obj->explosion = 0;
        }
        if (!(obj->flags & 0x20000))
            PS_ANIM(obj) = obj->anim;
        else
            PS_ANIM(obj) = 0xf4;
        PS_NEXTANIM(obj) = 0;
        obj->flags |= 4;
        obj->deathtime = g_Frame;
        info->flags &= ~0x40002;
        obj->anim = 0;
        obj->unknown1e0 = 0;
        if (g_IsHost && g_Multiplayer)
            ObjectGone(obj);
        DropObject(obj);
    }
    if (obj->flags & 4) {
        FIELD(obj, 0x18c, int) = PS_BODYPITCH(obj);
        obj->yaw = PS_BODYYAW(obj);
        if (info)
            info->flags &= ~2;
        if (!(def->flags & 0x400000) || (obj->hitmask & 1)) {
            if (--PS_TIMER(obj) == 0xba && !(obj->hitmask & 1) && def->effect[0]) {
                PARTICLE p;

                memset(&p, 0, sizeof(p));
                if (obj->effect) {
                    if (obj->effect->owner == obj)
                        StopEffect(obj->effect);
                    obj->effect = 0;
                }
                p.pos = obj->pos;
                p.particle = 0;
                p.dir.x = 0;
                p.dir.y = 0;
                p.type = 1;
                p.target = obj;
                p.dir.z = 0xffff8000;
                p.name = def->effect;
                obj->effect = SpawnParticle(&p, 0);
            }
            if (PS_TIMER(obj) <= 0) {
                PS_TIMER(obj) = 0;
                if (obj->hitmask & 1) {
                    FreeObject(obj);
                    return;
                }
            }
        }
    }

    // The point that the player aims at.
    if (!(frame & 0xf) && obj == g_PlayerState.player) {
        PLACE aim;
        PLACE eye;
        OBJECT *t;

        if (!g_CamMode && FIELD(obj, 0xdc, int)) {
            int dyaw;
            int dpitch;

            dpitch = IsThirdPerson() ? -FIELD(FIELD(obj, 0xdc, char *), 8, int) : 0;
            if (g_PlayerState.unknown220) {
                dyaw = g_PlayerState.swayx;
                dpitch = g_PlayerState.swayy;
            } else
                dyaw = 0;
            aim = *(PLACE *)AimTarget(obj, 0x3e80000, dyaw, dpitch);
            EyePlace(&eye, obj, FIELD(obj, 0xdc, char *));
            FIELD(obj, 0x1e4, OBJECT *) = RayHit(g_PlayerState.player, &eye, &aim, 1);
            FIELD(obj, 0x1c0, VECTOR) = aim.pos;
        } else {
            aim = *(PLACE *)AimPoint(obj, 1, 1, 0x2ee0000);
            WaterCross(&g_CamPlace.pos, &aim.pos, &aim.pos);
            if (!(obj->flags & 0x10))
                Unknown543350((PLACE *)&g_CamPlace, (VECTOR *)&aim, (VECTOR *)&aim);
            t = RayHitObject(obj, &g_CamPlace, &aim);
            FIELD(obj, 0x1c0, VECTOR) = aim.pos;
            FIELD(obj, 0x1e4, OBJECT *) = t;
        }
        g_96c76c = VecLength(FIELD(obj, 0x1c0, int) - obj->pos.x, FIELD(obj, 0x1c4, int) - obj->pos.y,
            FIELD(obj, 0x1c8, int) - obj->pos.z);
    }

    // The move with the carrier.
    o = obj->carrier;
    if (o) {
        int dyaw = o->yaw - FIELD(o, 0x60, int);
        int dpitch = o->pitch - FIELD(o, 0x64, int);
        int droll = o->roll - FIELD(o, 0x68, int);
        int sy, cy, sp, cp, sr, cr;
        int ax, ay, az;
        int x1, y1, z1, x2, y2, z2;

        obj->pos.x += o->pos.x - o->aim.x;
        obj->pos.y += o->pos.y - o->aim.y;
        obj->pos.z += o->pos.z - o->aim.z;
        if (droll || dpitch || dyaw) {
            // The place in the carrier at the last frame, then in the world.
            ax = (obj->pos.x - o->pos.x) * 0x100 + 0x7f;
            ay = (obj->pos.y - o->pos.y) * 0x100 + 0x7f;
            az = (obj->pos.z - o->pos.z) * 0x100 + 0x7f;
            SinCos2(FIELD(o, 0x60, int), &sy, &cy);
            SinCos2(FIELD(o, 0x64, int), &sp, &cp);
            SinCos2(FIELD(o, 0x68, int), &sr, &cr);
            sr = -sr;
            sp = -sp;
            sy = -sy;
            x1 = FixedMul22(cy, ax) - FixedMul22(sy, ay);
            y1 = FixedMul22(sy, ax) + FixedMul22(cy, ay);
            x2 = FixedMul22(cp, x1) - FixedMul22(sp, az);
            z1 = FixedMul22(sp, x1) + FixedMul22(cp, az);
            y2 = FixedMul22(cr, y1) - FixedMul22(sr, z1);
            z2 = FixedMul22(sr, y1) + FixedMul22(cr, z1);
            SinCos2(o->roll, &sr, &cr);
            SinCos2(o->pitch, &sp, &cp);
            SinCos2(o->yaw, &sy, &cy);
            y1 = FixedMul22(cr, y2) - FixedMul22(sr, z2);
            z1 = FixedMul22(sr, y2) + FixedMul22(cr, z2);
            x1 = FixedMul22(cp, x2) - FixedMul22(sp, z1);
            z2 = FixedMul22(sp, x2) + FixedMul22(cp, z1);
            obj->pos.x = ((FixedMul22(cy, x1) - FixedMul22(sy, y1)) >> 8) + o->pos.x;
            obj->pos.y = ((FixedMul22(sy, x1) + FixedMul22(cy, y1)) >> 8) + o->pos.y;
            obj->pos.z = (z2 >> 8) + o->pos.z;
            obj->yaw += dyaw;
            PS_BODYYAW(obj) += dyaw;
            SOLDIERDATA(obj)->unknown190 += dyaw;
            SOLDIERDATA(obj)->unknown1a0 += dyaw;
            SOLDIERDATA(obj)->unknown194 += dyaw;
            SOLDIERDATA(obj)->unknown19c += dyaw;
            SinCos2(o->yaw - PS_BODYYAW(obj), &s, &c);
            d = FixedMul22(c, dpitch) - FixedMul22(s, droll);
            PS_BODYPITCH(obj) += d;
            obj->roll += FixedMul22(s, dpitch) + FixedMul22(c, droll);
            obj->pitch += d;
            FIELD(obj, 0x18c, int) += d;
        }
    }

    d = (obj->spin + 4) >> 3;
    obj->spin -= d;
    if (g_9f217c == -1)
        d >>= 4;
    else
        d >>= 2;
    obj->pitch += d;
    PS_LEAN(obj) -= (PS_LEAN(obj) + 8) >> 4;
    if (FIELD(obj, 0x216, char))
        FIELD(obj, 0x216, char)--;
    if (FIELD(obj, 0x215, char)) {
        FIELD(obj, 0x215, char)--;
        FIELD(obj, 0x200, int) -= 0x3000000;
    }
    FIELD(obj, 0x200, int) -= (FIELD(obj, 0x200, int) + 4) >> 3;
    if (PS_ANIM(obj) == 0xe)
        SOLDIERDATA(obj)->unknown198 -= (SOLDIERDATA(obj)->unknown198 + 0x10) >> 5;
    else
        SOLDIERDATA(obj)->unknown198 -= (SOLDIERDATA(obj)->unknown198 - obj->roll + 0x10) >> 5;

    // The health, the armour and the music of the regions.
    if (!(frame & 0xf)) {
        if (obj->health > 0) {
            short heal, armor;
            int mode, var2, var3, var4, var10;
            int i;
            REGION *rg;
            OBJECT *t;

            heal = g_MapHeal;
            armor = g_MapArmor;
            for (i = 0; i < 8; i++)
                if (GetAmmo(i + 0x16, obj)) {
                    UseAmmo(1, i + 0x16, obj);
                    switch (i) {
                    case 0:
                        heal += 10;
                        break;
                    case 1:
                        armor += 10;
                        break;
                    }
                }
            mode = g_MapMusic;
            var2 = 0;
            var3 = 0;
            var4 = 0;
            var10 = 0;
            if (FIELD(obj, 0x234, unsigned int)) {
                OBJDEF *pd = g_Objects2[FIELD(obj, 0x234, unsigned int) >> 20].def;

                if (FIELD(pd, 0x17c, short))
                    mode = FIELD(pd, 0x17c, short);
                var10 = pd->kind;
                if (FIELD(pd, 0x17e, short))
                    var2 = FIELD(pd, 0x17e, short);
            }
            for (i = 0, rg = g_Regions; i < g_NumRegions; i++, rg++)
                if (obj->pos.x > rg->x1 && obj->pos.x < rg->x2 && obj->pos.y > rg->y1 && obj->pos.y < rg->y2
                    && obj->pos.z > rg->z1 && obj->pos.z < rg->z2)
                    switch (rg->type) {
                    case 1:
                        heal = (short)rg->id;
                        break;
                    case 2:
                        armor = (short)rg->id;
                        break;
                    case 3:
                        if (obj == g_PlayerState.player) {
                            *(int *)&g_9f1f62[0] = rg->id;
                            *(int *)&g_9f1f62[4] = rg->unknown20;
                            g_9f1f62[8] = 0;
                            for (n = 0; g_9f1f62[n] && ++n < 8; )
                                ;
                            strcpy(&g_9f1f62[n], ".bms");
                            g_9f1fc4 = 0;
                            if (file_Exists(g_9f1f62))
                                g_9f1fc4 = 1;
                            g_GameState = 8;
                        }
                        break;
                    case 4:
                        mode = rg->id;
                        break;
                    case 5:
                        var3 = rg->id;
                        break;
                    case 6:
                        var4 = rg->id;
                        break;
                    }
            if (g_IsHost) {
                int max = MaxHealth(obj);

                if (heal > 0 && obj->health < max) {
                    obj->health += heal;
                    if (obj->health > max)
                        obj->health = (short)max;
                } else if (heal < 0 && obj->health > 0) {
                    obj->health += heal;
                    obj->explosion = (DFINT)obj;
                }
            }
            if (obj->health <= 0 && !(obj->flags & 4)) {
                obj->anim = ChooseAnim(obj, 0, 0, 4);
                obj->explosion = 0;
                if (obj->func22c)
                    obj->func22c(obj, 1, 0);
                if (obj == g_PlayerState.player)
                    PlayerHitFlash(obj, &obj->pos);
            }
            if ((armor > 0 && FIELD(obj, 0xe4, short) < FIELD(def, 0x15e, short))
                || (armor < 0 && FIELD(obj, 0xe4, short) > 0))
                FIELD(obj, 0xe4, short) += armor;
            if (obj == g_PlayerState.player) {
                t = SoldierTarget(obj, g_b63584);
                if (t && t->info) {
                    int dx, dy, dz;

                    dx = t->pos.x - obj->pos.x;
                    dy = t->pos.y - obj->pos.y;
                    dz = t->pos.z - obj->pos.z;
                    SetMusicVar(5, (FDist((float)dx, (float)dy, (float)dz) >> 16) + 1);
                    SetMusicVar(6, t->info->target == obj);
                    g_9d7b20 = t->pathid;
                } else {
                    SetMusicVar(5, 0);
                    SetMusicVar(6, 0);
                    g_9d7b20 = 0;
                }
                SetMusicVar(2, var2);
                SetMusicVar(3, var3);
                SetMusicVar(4, var4);
                SetMusicVar(10, var10);
                SetMusicVar(7, obj->health * 100 / MaxHealth(obj));
                SetMusicVar(8, g_GameWinner);
                snd_SetMode(mode);
                if (var2)
                    g_PlayerState.location = var2;
                else
                    g_PlayerState.location = var3;
            }
        } else if (obj == g_PlayerState.player) {
            SetMusicVar(7, 0);
            SetMusicVar(8, g_GameWinner);
        }
    }

    // On a seat: the animation of the seat and the move with it.
    if (riding) {
        o = obj->attached;
        obj->carrier = o->carrier;
        PS_ANIM(obj) = 0x61;
        PS_NEXTANIM(obj) = 0;
        if (obj->attached->def->delay == 1 && PS_HASANIM(0x62))
            PS_ANIM(obj) = 0x62;
        obj->pos.z -= step[3];
        MoveSoldier(obj, step[3], step[4]);
        obj->pos.z += step[3];
        return;
    }

    // The pitch and the roll of the body on the ground.
    if ((!(obj->flags & 4) && !prone && !(def->flags & 0x200)) || (obj->flags & 0x422000)) {
        PS_BODYPITCH(obj) -= (PS_BODYPITCH(obj) + 8) >> 4;
        obj->roll -= (obj->roll + 8) >> 4;
    } else if (!(obj->flags & 4) || !(obj->flags & 0x2000)) {
        if (!(frame & 1)) {
            int pitch, roll, lim;
            int gx, gy;

            SinCos(obj->yaw, &s, &c);
            gy = FixedMul22(s, 0x5800);
            gx = FixedMul22(c, 0x5800);
            h = HeightAt(obj, gx, gy, 0x4000, 0x1000, 1);
            h -= HeightAt(obj, -gx, -gy, 0x4000, 0x1000, 1);
            pitch = (int)(atan2((double)h, 45056.0) * RAD2ANGLE);
            h = HeightAt(obj, -(gy >> 2), gx >> 2, 0x4000, 0x1000, 1);
            h -= HeightAt(obj, gy >> 2, -(gx >> 2), 0x4000, 0x1000, 1);
            roll = (int)(atan2((double)h, 11264.0) * RAD2ANGLE);
            lim = (obj->flags & 4) ? 0x22222200 : 0x2aaaaa80;
            if (pitch > lim) {
                obj->vel.x -= FixedMul22(c, 0x200);
                obj->vel.y -= FixedMul22(s, 0x200);
            }
            if (pitch < -lim) {
                obj->vel.x += FixedMul22(c, 0x200);
                obj->vel.y += FixedMul22(s, 0x200);
            }
            if (roll > lim) {
                obj->vel.x += FixedMul22(s, 0x200);
                obj->vel.y -= FixedMul22(c, 0x200);
            }
            if (roll < -lim) {
                obj->vel.x -= FixedMul22(s, 0x200);
                obj->vel.y += FixedMul22(c, 0x200);
            }
            if (obj->flags & 4)
                obj->pitch += (pitch - obj->pitch + 4) >> 3;
            PS_BODYPITCH(obj) += (pitch - PS_BODYPITCH(obj) + 2) >> 2;
            if (PS_ANIM(obj) != 0x5f && PS_ANIM(obj) != 0x60)
                obj->roll += (roll - obj->roll + 2) >> 2;
        }
    } else {
        // Dead in the air: it turns over.
        if (!(frame & 3)) {
            int pitch, roll;

            pitch = (0x20 - (frame & 0x3f)) * 0xffffff;
            roll = (0x20 - (((frame >> 6) - frame) & 0x3f)) * 0xffffff;
            PS_BODYPITCH(obj) += (pitch - PS_BODYPITCH(obj) + 4) >> 3;
            obj->roll += (roll - obj->roll + 4) >> 3;
            FIELD(obj, 0x18c, int) = roll + pitch;
            obj->yaw += roll >> 3;
        }
        d = (FIELD(obj, 0x18c, int) - obj->pitch + 2) >> 2;
        // Retail bug: the test has one zero too many (see RETAIL_BUGS.md).
#ifdef DFSRC_MODERN
        if (d > 0x2800000)
#else
        if (d > 0x28000000)
#endif
            d = 0x2800000;
        else if (d < -0x2800000)
            d = -0x2800000;
        obj->pitch += d;
    }
    if (PS_ANIM(obj) == 0x5f) {
        obj->roll -= 0x4050000;
        SOLDIERDATA(obj)->unknown198 -= 0x4000000;
    }
    if (PS_ANIM(obj) == 0x60) {
        obj->roll += 0x4050000;
        SOLDIERDATA(obj)->unknown198 += 0x4000000;
    }
    if (obj->carrier && obj->carrier->func224 == Ele1Update)
        obj->carrier->carrier = obj;

    // The animation of the player.
    if (g_PlayerState.player == obj) {
        if (!(obj->flags & 0x2000) && !(info->flags & 2) && !(frame & 3) && !(obj->flags & 4)) {
            int old;
            int stance;

            old = PS_ANIM(obj);
            stance = crouch + prone * 2;
            if (stance != FIELD(obj, 0x1bc, int)) {
                if (stance == 0)
                    PlaySound3(g_Snd_TO_STAND, &obj->pos, obj);
                else if (stance == 1)
                    PlaySound3(g_Snd_TO_CROUCH, &obj->pos, obj);
                else if (stance == 2)
                    PlaySound3(g_Snd_TO_PRONE, &obj->pos, obj);
                FIELD(obj, 0x1bc, int) = stance;
            }
            if (FIELD(obj, 0x210, char)) {
                if (FIELD(obj, 0x210, char) == 1 && PS_HASANIM(0x59))
                    PS_ANIM(obj) = 0x59;
                if (FIELD(obj, 0x210, char) == 2 && PS_HASANIM(0x5a))
                    PS_ANIM(obj) = 0x5a;
                if (FIELD(obj, 0x210, char) == 3 && PS_HASANIM(0x5b))
                    PS_ANIM(obj) = 0x5b;
                if (FIELD(obj, 0x210, char) == 4 && PS_HASANIM(0x5c))
                    PS_ANIM(obj) = 0x5c;
                if (!(frame & 0xf)) {
                    if (!PS_TIMER(obj))
                        FIELD(obj, 0x210, char) = 0;
                    else
                        PS_TIMER(obj)--;
                }
            } else {
                if (move) {
                    PS_TIMER(obj) = 0;
                    PS_ANIM(obj) = 0x24;
                    if (prone)
                        PS_ANIM(obj) = 0x3c;
                    else if (crouch)
                        PS_ANIM(obj) = 0x34;
                    switch (dir) {
                    case 1:
                        PS_ANIM(obj) += 7;
                        break;
                    case 2:
                        PS_ANIM(obj) += 6;
                        break;
                    case 3:
                        PS_ANIM(obj) += 5;
                        break;
                    case 4:
                        PS_ANIM(obj) += 4;
                        break;
                    case 5:
                        PS_ANIM(obj) += 3;
                        break;
                    case 6:
                        PS_ANIM(obj) += 2;
                        break;
                    case 7:
                        PS_ANIM(obj) += 1;
                        break;
                    }
                } else {
                    if (prone)
                        PS_ANIM(obj) = 0xe;
                    else if (crouch)
                        PS_ANIM(obj) = 0xd;
                    else
                        PS_ANIM(obj) = (++PS_TIMER(obj) >= 0x3e) + 1;
                }
            }
            if (PS_ANIM(obj) == 0x24) {
                int v;

                n = g_WeaponDefs[obj->weapondef].runanim;
                GetCharValue((char)FIELD(obj, 0x244, int), 0xd, &v);
                n += v;
                if (((FIELD(obj, 0x244, int) != 6 && FIELD(obj, 0x244, int) != 10) || !obj->holder
                        || !obj->holder->def || (obj->holder->def->kind != 0xffd
                        && obj->holder->def->kind != 0xffb && obj->holder->def->kind != 0xfff))
                    && n >= 0) {
                    if (n > 2 || n == 2) {
                        if (PS_HASANIM(0x65))
                            PS_ANIM(obj) = 0x65;
                        else if (PS_HASANIM(100))
                            PS_ANIM(obj) = 100;
                    } else if (n == 1) {
                        if (PS_HASANIM(100))
                            PS_ANIM(obj) = 100;
                    }
                }
            }
            if (old == 0x5f || old == 0x60
                || ((old == 0x15 || old == 0x16 || old == 0x17 || old == 0x18 || old == 0x19
                    || old == 0x1a || old == 0x1b || old == 0x1c || old == 0x1d) && !move)
                || old == 0x59 || old == 0x5a || old == 0x5b || old == 0x5c) {
                PS_NEXTANIM(obj) = PS_ANIM(obj);
                PS_ANIM(obj) = old;
            } else {
                PS_NEXTANIM(obj) = 0;
                if (prone && !(obj->flags & 0x442004)) {
                    if (PS_KEYS(obj) & 0x20000) {
                        PS_NEXTANIM(obj) = PS_ANIM(obj);
                        PS_ANIM(obj) = 0x5f;
                    }
                    if (!(obj->flags & 0x442004) && (PS_KEYS(obj) & 0x40000)) {
                        PS_NEXTANIM(obj) = PS_ANIM(obj);
                        PS_ANIM(obj) = 0x60;
                    }
                }
            }
        }
        if (info->flags & 2) {
            PS_ANIM(obj) = 0x5e;
            PS_NEXTANIM(obj) = 0;
        }
    } else if (!g_IsHost)
#ifdef DFSRC_NOASM
        ;
#else
        __asm nop;
#endif
    if ((obj->flags & 0x20000) && !(obj->flags & 4)) {
        if (move)
            switch (dir) {
            case 0:
                PS_ANIM(obj) = 0x47;
                break;
            case 1:
            case 2:
                PS_ANIM(obj) = 0x70;
                break;
            case 3:
            case 4:
            case 5:
                PS_ANIM(obj) = 0x6f;
                break;
            case 6:
            case 7:
                PS_ANIM(obj) = 0x71;
                break;
            }
        else
            PS_ANIM(obj) = 0x46;
        PS_NEXTANIM(obj) = 0;
    }

    // On a ladder.
    if ((obj->flags & 0x400000) && !(obj->flags & 4)) {
        obj->flags &= ~0x2000;
        obj->vel.z = 0;
        if (obj == g_PlayerState.player) {
            if (move) {
                int up;

                up = 0;
                if (obj->pitch && (unsigned int)obj->pitch < 0x7fffffff)
                    up = 1;
                if ((unsigned int)obj->pitch > 0x80000000 && obj->pitch != -1)
                    up = -1;
                switch (dir) {
                case 0:
                case 1:
                case 7:
                    if (up > 0)
                        PS_ANIM(obj) = 0x1f;
                    else
                        PS_ANIM(obj) = 0x21;
                    PS_NEXTANIM(obj) = 0;
                    break;
                case 2:
                    SinCos2(g_PartsPitch - 0x3fffffc0, &s, &c);
                    obj->pos.x -= FixedMul22(c, 0xe000);
                    obj->pos.y -= FixedMul22(s, 0xe000);
                    obj->pos.z += 0x4000;
                    PS_OFFLADDER(g_PartsPitch);
                    break;
                case 3:
                case 4:
                case 5:
                    PS_OFFLADDER(g_PartsPitch);
                    break;
                case 6:
                    SinCos2(g_PartsPitch + 0x3fffffc0, &s, &c);
                    obj->pos.x -= FixedMul22(c, 0xe000);
                    obj->pos.y -= FixedMul22(s, 0xe000);
                    obj->pos.z += 0x4000;
                    PS_OFFLADDER(g_PartsPitch);
                    break;
                }
            } else {
                PS_ANIM(obj) = 0x1e;
                PS_NEXTANIM(obj) = 0;
            }
        }
    }

    // The step of the animation in the direction of the body.
    {
    int s2, c2;
    int lean;

    SinCos2(PS_BODYYAW(obj), &s, &c);
    d = step[1];
    step[1] = FixedMul22(c, d) + FixedMul22(s, step[0]);
    step[0] = FixedMul22(c, step[0]) - FixedMul22(s, d);
    SinCos(PS_LEAN(obj), &s2, &c2);
    h = step[4] - step[3];
    lean = FixedMul22(s2, h) * 3 >> 2;
    SinCos(obj->yaw, &s, &c);
    FIELD(obj, 0x40, int) = -FixedMul22(c, lean);
    FIELD(obj, 0x3c, int) = FixedMul22(s, lean);
    FIELD(obj, 0x44, int) = FixedMul22(c2, h);
    }

    // The sounds of the events of the animation.
    if (!(frame & 1)) {
        if (g_AnimEvents & 0x20)
            PlaySound3(FIELD(def, 0x778, int), &obj->pos, obj);
        if (g_AnimEvents & 0x40)
            PlaySound3(FIELD(def, 0x77c, int), &obj->pos, obj);
        if (g_AnimEvents & 0x80)
            PlaySound3(FIELD(def, 0x780, int), &obj->pos, obj);
        if (g_AnimEvents & 0x100)
            PlaySound3(FIELD(def, 0x784, int), &obj->pos, obj);
        if (g_AnimEvents & 0x200)
            PlaySound3(FIELD(def, 0x788, int), &obj->pos, obj);
        if (g_AnimEvents & 0x400)
            PlaySound3(FIELD(def, 0x78c, int), &obj->pos, obj);
        if (g_AnimEvents & 1) {
            obj->pos.z -= step[3];
            if (obj->pos.z < g_Sky.water) {
                PlaySound3(FIELD(def, 0x774, int), &obj->pos, obj);
                obj->pos.z += step[3];
            } else {
                PlaySound3(obj->carrier ? FIELD(def, 0x76c, int) : FIELD(def, 0x764, int), &obj->pos, obj);
                obj->pos.z += step[3];
            }
        }
        if (g_AnimEvents & 2) {
            obj->pos.z -= step[3];
            PlaySound3(obj->pos.z < g_Sky.water ? FIELD(def, 0x774, int)
                : obj->carrier ? FIELD(def, 0x770, int) : FIELD(def, 0x768, int), &obj->pos, obj);
            obj->pos.z += step[3];
        }
    }

    // The velocity on the ground and in the air.
    if (!(obj->flags & 0x2000)) {
        obj->vel.x = (obj->vel.x * 7 + 4) >> 3;
        obj->vel.y = (obj->vel.y * 7 + 4) >> 3;
        if (abs(obj->vel.x) < 9)
            obj->vel.x = 0;
        if (abs(obj->vel.y) < 9)
            obj->vel.y = 0;
    } else {
        if (move) {
            double a;

            a = dir * 0.7853975 + (unsigned int)obj->yaw / 65536 * 9.587371826171875e-05;
            obj->vel.x += (int)(cos(a) * 64.0);
            obj->vel.y += (int)(sin(a) * 64.0);
        }
        obj->vel.x = obj->vel.x * 63 >> 6;
        obj->vel.y = obj->vel.y * 63 >> 6;
        step[0] = 0;
        step[1] = 0;
    }

    // The slide down a steep slope.
    if (!(obj->flags & 0x422010) && !obj->carrier) {
        int gx, gy, k;

        gx = 0;
        gy = 0;
        k = 0x66640;
        GroundSlope(obj->pos.x, obj->pos.y, &gx, &gy);
        if (FlatLength(gy, gx) < 0x300)
            obj->flags &= ~0x40000;
        else {
            step[0] = -FixedMul(k, gx);
            step[1] = FixedMul(k, gy);
            if (obj->vel.z > -0xa7)
                obj->vel.z = -0xa7;
            obj->flags |= 0x40000;
        }
    } else
        obj->flags &= ~0x40000;
    if (obj->flags & 0x20000)
        step[2] = 0;
    if (obj->flags & 0x400000) {
        step[1] = 0;
        step[0] = 0;
    }
    if (!(obj->flags & 0x420000))
        obj->vel.z -= 0xd0;
    if (obj->vel.z < -0x4000)
        obj->vel.z = -0x4000;
    if (!g_Poof || obj != g_PlayerState.player) {
        obj->pos.x += obj->vel.x + step[0];
        obj->pos.y += obj->vel.y + step[1];
        obj->pos.z += obj->vel.z + step[2];
    } else {
        obj->pos.x += obj->vel.x + step[0] * 2;
        obj->pos.y += obj->vel.y + step[1] * 2;
        obj->pos.z += obj->vel.z + step[2];
    }

    // The move against the parts; the landing and the fall.
    obj->pos.z -= step[3];
    r = MoveSoldier(obj, step[3], step[4]);
    obj->pos.z += step[3];
    if (r <= 0) {
        obj->pos.z -= r;
        if (obj->vel.z <= -0x3800 && !GetUnk680d0c()) {
            if (g_PlayerState.player == obj)
                PlayerHitFlash(obj, &obj->pos);
            if (g_IsHost) {
                unsigned int dmg = (-0x3800 - obj->vel.z) >> 4;

                if (dmg > (unsigned int)obj->health)
                    dmg = obj->health;
                obj->health -= (short)dmg;
                obj->explosion = (DFINT)obj;
                obj->anim = ChooseAnim(obj, 0, 0, 4);
            }
        }
        obj->vel.z = 0;
    } else if (r > 0xf000 && !(obj->flags & 0x422004)) {
        info->flags &= ~2;
        obj->flags |= 0x2000;
        obj->vel.x += step[0] * 3 >> 2;
        PS_ANIM(obj) = 0x73;
        obj->vel.y += step[1] * 3 >> 2;
        PS_NEXTANIM(obj) = 0;
    }
    if (!prone) {
        if (!(obj->flags & 4) && (PS_KEYS(obj) & 0x20000))
            PS_LEAN(obj) -= 0x3000000;
        if (!(obj->flags & 4) && (PS_KEYS(obj) & 0x40000))
            PS_LEAN(obj) += 0x3000000;
    }

    // The jump.
    if ((unsigned int)obj->wantyaw > 0x20)
        obj->wantyaw = 0x20;
    if ((unsigned int)obj->wantyaw >= 2)
        obj->wantyaw--;
    else if (obj->wantyaw == 1 && !(PS_KEYS(obj) & 0x10000))
        obj->wantyaw = 0;
    if (!obj->wantyaw && !prone && !(obj->flags & 0x62004) && (PS_KEYS(obj) & 0x10000)) {
        if (!(info->flags & 2)) {
            if (g_Multiplayer && g_9f2194 && g_PlayerState.player && g_PlayerState.player == obj
                && (g_MsgLen = BuildUnknown423710((int *)g_MsgData, 0x400)) > 0)
                NetSend(0x37, 1, -1, g_MsgData, g_MsgLen);
            obj->flags |= 0x2000;
            obj->vel.x += step[0] * 3 >> 2;
            PS_ANIM(obj) = 0x72;
            obj->vel.z = 0x1600;
            obj->vel.y += step[1] * 3 >> 2;
            PS_NEXTANIM(obj) = 0x73;
            obj->wantyaw = 0x20;
            if (obj->flags & 0x400000)
                PS_OFFLADDER(PS_BODYYAW(obj));
        }
    } else if (r <= 0) {
        if (obj->flags & 0x2000) {
            PlaySound3((obj->flags & 4) ? FIELD(def, 0x75c, int) : FIELD(def, 0x760, int), &obj->pos, obj);
            obj->flags &= ~0x2000;
        }
        if (r && (obj->flags & 0x400000) && obj->pos.z < g_PartsPos.z)
            PS_OFFLADDER(PS_BODYYAW(obj));
    }

    // In the water.
    if (obj->pos.z - 0x3000 + !(obj->flags & 0x20000) * ((FIELD(obj, 0x44, int) >> 1) + 0x6000) < g_Sky.water
        && !(obj->flags & 0x400000)) {
        int w, tilt;

        w = step[3];
        if (w > 0)
            w = 0;
        n = ((obj->pos.x + obj->pos.y) >> 12) + g_Frame * 4;
        w += -0x4c9 - (int)(sin(n * (1.0f / 256.0f) * 3.1) * -1224.0);
        if (move) {
            n = obj->pitch >> 14;
            tilt = FixedMul(abs(w >> 1) + 0x1000, n);
            if (tilt > 0x800)
                tilt = 0x800;
            else if (tilt < -0x800)
                tilt = -0x800;
        } else
            tilt = 0;
        obj->pos.z += abs(w >> 4) + 0x70 + tilt;
        obj->vel.x -= (obj->vel.x + 0x10) >> 5;
        obj->vel.y -= (obj->vel.y + 0x10) >> 5;
        obj->vel.z -= (obj->vel.z + 0x10) >> 5;
        w = (w >> 1) - (FIELD(obj, 0x44, int) >> 1) + g_Sky.water;
        if (obj->pos.z >= w) {
            obj->pos.z = w;
            obj->flags &= ~0x800000;
        } else if (obj->pos.z < w - 0x2000 && !(obj->flags & 0x800000)) {
            PARTICLE p;

            obj->flags |= 0x800000;
            memset(&p, 0, sizeof(p));
            p.pos.x = obj->pos.x;
            p.pos.y = obj->pos.y;
            p.particle = g_Effect_sboatwake;
            p.pos.z = g_Sky.water;
            p.type = 1;
            p.target = obj;
            p.dir.x = 0;
            p.dir.y = 0;
            p.dir.z = 0xffff8000;
            p.name = 0;
            SpawnParticle(&p, 0);
            ServerTextPlace(g_Snd_SURFACE_WTR, &obj->pos);
        }
        if (!(obj->flags & 0x20000)) {
            PARTICLE p;

            memset(&p, 0, sizeof(p));
            p.particle = (obj->flags & 0x2000) ? g_Effect_SmlSplash : g_Effect_sboatwake;
            p.pos.x = obj->pos.x;
            p.pos.y = obj->pos.y;
            p.dir.x = 0;
            p.dir.y = 0;
            p.name = 0;
            p.pos.z = g_Sky.water;
            p.type = 1;
            p.target = obj;
            p.dir.z = 0xffff8000;
            SpawnParticle(&p, 0);
            ServerTextPlace((obj->flags & 0x2000) ? g_Snd_BODYWATER1 : g_Snd_SURFACE_WTR, &obj->pos);
        }
        obj->flags = (obj->flags & ~0x2000) | 0x20000;
    } else
        obj->flags &= ~0x20000;

    // The sequence of the moves of a player of the server.
    {
    char *pl;

    if (g_IsHost && (obj->flags & 1) && obj != g_PlayerState.player
        && (pl = ServerGetPlayer(FIELD(obj, 0x124, char))) != 0) {
        if (!(obj->flags & 0x2000) || (obj->flags & 0x400000))
            ResetSeq(pl);
        else
            NextSeq(pl);
        if (pl[0xade09])
            ResetSeq(pl);
    }
    }
}
// ---- end of 0x47ca90 (u2) ----

// A function of an object with the object only.
typedef void (*OBJFN1)(OBJECT *obj);

// 0x47f2e0: the spheres pts (n of them, the radii in radius) against the
// convex hulls of the model of obj: the sum of the pushes out of the hulls
// (in the world) goes into push. The result is 1 when a sphere is in a hull.
// near: registers.
int SpheresHitObject(VECTOR4 *pts, int *radius, int n, OBJECT *obj, VECTOR *push)
{
    int i;
    int r;
    MODEL *model;
    MESH *mesh;
    MATRIX *m;
    MODELMATRIXFN fn;
    int hit;
    MESHPART *part;
    int k;
    int sx;
    int h;
    PARTHULL *hull;
    int p;
    int best;
    int bi;
    int d;
    int lx, ly, lz;
    int hx, hy, hz;
    VECTOR acc;
    VECTOR t;
    VECTOR v;
    MATRIX inv;

    push->x = 0;
    push->y = 0;
    push->z = 0;
    if (!obj)
        return 0;
    if (!SpheresNear(pts, radius, n, obj))
        return 0;
    if (!(obj->flags & 8) || !(model = FIELD(obj, 0x2c, MODEL *)))
        model = obj->model;
    if (!model)
        return 0;
    mesh = model->mesh;
    if (!mesh)
        return 0;
    if (!FIELD(mesh, 0x60, int))
        return 0;
    fn = model->matrix;
    m = fn(mesh, obj, 0);
    if (!m)
        return 0;
    hit = 0;
    part = mesh->parts;
    for (i = 0; i < mesh->numparts; i++, part++, m++) {
        if (!PART_NUMHULLS(part) || (m->m[15] & 1))
            continue;
        InvertMatrix(m, &inv);
        acc.x = 0;
        acc.y = 0;
        acc.z = 0;
        for (k = 0; k < n; k++) {
            r = radius[k];
            v.x = pts[k].x + inv.m[3];
            v.y = pts[k].y + inv.m[7];
            v.z = inv.m[11] + pts[k].z;
            t.x = RowDot22(inv.m, &v);
            t.y = RowDot22(inv.m + 4, &v);
            t.z = RowDot22(inv.m + 8, &v);
            hx = t.x + r;
            hy = t.y + r;
            hz = t.z + r;
            lx = t.x - r;
            ly = t.y - r;
            lz = t.z - r;
            hull = PART_HULLS(part);
            for (h = 0; h < PART_NUMHULLS(part); h++, hull++) {
                if (hull->kind != 1 || lx > hull->maxx || hx < hull->minx
                    || ly > hull->maxy || hy < hull->miny || lz > hull->maxz || hz < hull->minz)
                    continue;
                best = 0xc0000000;
                bi = 0;
                for (p = 0; p < hull->numplanes; p++) {
                    d = hull->planes[p].d - r + FixedDot(&hull->planes[p].n, &t);
                    if (d >= 0)
                        goto outside;
                    if (d > best) {
                        bi = p;
                        best = d;
                    }
                }
                hit = 1;
                acc.x += FixedMul(best, hull->planes[bi].n.x);
                acc.y += FixedMul(best, hull->planes[bi].n.y);
                acc.z += FixedMul(best, hull->planes[bi].n.z);
outside:        ;
            }
        }
        if (hit) {
            TransformDir(m, &acc, &acc);
            push->x += acc.x;
            push->y += acc.y;
            push->z += acc.z;
        }
    }
    return hit;
}

// 0x47f770: the spheres pts (n of them, all of the radius r) against the
// convex hulls of the model of obj, from the first sphere that is near obj.
// A hit in an earlier sphere replaces the push of the later ones; out is
// the place where the last hit sphere stops (pts[last] less the push, with
// z also less r). An object of the kind 5 skips the parts of its definition
// (OBJDEF+0x791, the count +0x790). The result is 1 when a sphere hits.
// near: registers and the test of first (retail: inc, test, dec).
int PartsHit(VECTOR4 *pts, int r, int n, OBJECT *obj, VECTOR4 *out)
{
    int skip;
    int i;
    int rr;
    int first;
    MODEL *model;
    MESH *mesh;
    MATRIX *m;
    OBJDEF *def;
    int last;
    int prev;
    int found;
    int count;
    int start;
    int j;
    MESHPART *part;
    int any;
    int k;
    int sx;
    VECTOR4 *pt;
    int *box;
    int h;
    PARTHULL *hull;
    int p;
    int best;
    int bi;
    int d;
    int z;
    VECTOR acc;
    VECTOR t;
    VECTOR v;
    MATRIX inv;

    skip = 0;
    out->z = 0;
    out->y = 0;
    out->x = 0;
    if (!obj)
        return 0;
    first = -1;
    rr = obj->radius + r;
    for (i = 0; i < n; i++) {
        if (abs(pts[i].x - obj->pos.x) <= rr && abs(pts[i].y - obj->pos.y) <= rr
            && abs(pts[i].z - obj->pos.z) <= rr) {
            first = i;
            break;
        }
    }
    if (first == -1)
        return 0;
    if ((!(obj->flags & 8) || !(model = FIELD(obj, 0x2c, MODEL *))) && !(model = obj->model))
        return 0;
    mesh = model->mesh;
    if (!mesh)
        return 0;
    if (!FIELD(mesh, 0x60, int))
        return 0;
    m = model->matrix(mesh, obj, 0);
    if (!m)
        return 0;
    def = obj->def;
    last = prev = n - 1;
    found = 0;
    if (FIELD(def, 0x38, int) == 5 && (count = FIELD(def, 0x790, char)) != 0) {
        start = FIELD(def, 0x791, char);
        skip = 1;
    }
    part = mesh->parts;
    for (j = 0; j < mesh->numparts; j++, part++, m++) {
        if (!PART_NUMHULLS(part))
            continue;
        if (skip && j - start >= 0 && j - start < count)
            continue;
        if (m->m[15] & 1)
            continue;
        InvertMatrix(m, &inv);
        any = 0;
        acc.z = 0;
        acc.y = 0;
        acc.x = 0;
        pt = &pts[first];
        for (k = first; k <= last; k++, pt++) {
            v.x = pt->x + inv.m[3];
            v.y = pt->y + inv.m[7];
            v.z = pt->z + inv.m[11];
            t.x = RowDot22(inv.m, &v);
            t.y = RowDot22(inv.m + 4, &v);
            t.z = RowDot22(inv.m + 8, &v);
            box = PART_BOX(part);
            if (t.x > box[1] + r || t.x < box[0] - r || t.y > box[3] + r || t.y < box[2] - r
                || t.z > box[5] + r || t.z < box[4] - r)
                continue;
            hull = PART_HULLS(part);
            for (h = 0; h < PART_NUMHULLS(part); h++, hull++) {
                if (hull->kind != 1 || t.x > hull->maxx + r || t.x < hull->minx - r
                    || t.y > hull->maxy + r || t.y < hull->miny - r
                    || t.z > hull->maxz + r || t.z < hull->minz - r)
                    continue;
                best = 0xc0000000;
                bi = 0;
                for (p = 0; p < hull->numplanes; p++) {
                    d = hull->planes[p].d - r + FixedDot(&hull->planes[p].n, &t);
                    if (d >= 0)
                        goto outside;
                    if (d > best) {
                        bi = p;
                        best = d;
                    }
                }
                any = 1;
                if (k < last) {
                    last = k;
                    acc.x = FixedMul(best, hull->planes[bi].n.x);
                    acc.y = FixedMul(best, hull->planes[bi].n.y);
                    acc.z = FixedMul(best, hull->planes[bi].n.z);
                    out->z = 0;
                    out->y = 0;
                    out->x = 0;
                } else {
                    z = FixedMul(best, hull->planes[bi].n.z);
                    if (z > acc.z) {
                        acc.x += FixedMul(best, hull->planes[bi].n.x);
                        acc.y += FixedMul(best, hull->planes[bi].n.y);
                        acc.z += z;
                    }
                }
outside:        ;
            }
        }
        if (any) {
            found = 1;
            TransformDir(m, &acc, &acc);
            if (prev == last) {
                out->x += acc.x;
                out->y += acc.y;
                if (acc.z < out->z)
                    out->z = acc.z;
            } else {
                prev = last;
                out->x = acc.x;
                out->y = acc.y;
                out->z = acc.z;
            }
        }
    }
    out->x = pts[last].x - out->x;
    out->y = pts[last].y - out->y;
    out->z = pts[last].z - r - out->z;
    return found;
}

// 0x47ff30: the best target of the soldier obj in range (and in half of it,
// at most 40 units, around him); none when the class of obj is blind
// (OBJINFO flag 1). The triggers of the sight of one group or path by
// another are set.
OBJECT *SoldierTarget(OBJECT *obj, int range)
{
    OBJINFO *info = obj->info;
    int close;
    OBJECT *t;
    SCAN scan;

    close = range >> 1;
    if (close > 0x280000)
        close = 0x280000;
    if (info->flags & 2)
        close = 0;
    if (info->flags & 1)
        return 0;
    scan.place = &obj->place;
    scan.range1 = range;
    scan.range10 = close;
    scan.self = obj;
    scan.fov4 = 0x7fffff80;
    scan.range2 = 0;
    scan.fov2 = 0;
    scan.fov1 = 0x31c71c40;
    scan.side = obj->side;
    scan.kind = (obj->def->flags & 0x400) ? 8 : 7;
    if (obj->attach)
        scan.kind = 9;
    scan.flags = 0x1f1;
    t = ScanTargets(&scan, 0, 0);
    if (t && g_IsHost) {
        SetTrigBit4449c0(obj->group, t->group);
        SetTrigBit444a50(obj->pathid, t->group);
        SetTrigBit444ae0(obj->group, t->pathid);
        SetTrigBit444b70(obj->pathid, t->pathid);
        SetTrigBit444a20(obj->group, t->group);
        SetTrigBit444ab0(obj->pathid, t->group);
        SetTrigBit444b40(obj->group, t->pathid);
        SetTrigBit444bf0(obj->pathid, t->pathid);
    }
    return t;
}

// 0x47fd80: the height of the ground at dx, dy from obj, or of the
// highest part of obj (+0x21c, +0x220: the parts of the definition flag
// 0x200, or all) that the vertical segment from up above obj down by len
// for each of 33 steps hits (it is turned by g_PartsYaw and g_PartsPitch
// for an object of flag 0x400000). OBJECT+0x13c gets that part. The
// points are ints in fours (`i` steps by 4: retail's `sar $2`).
// near: the registers of the arguments of GroundHeight (retail: dy in
// ebx, dx in edx) and of the first SinCos (retail: the angle in ecx).
// Found: s1 and c1 in the block (retail's slots). Tried: other names, the
// operands of the adds the other way, new locals for the loop of the parts.
int HeightAt(OBJECT *obj, int dx, int dy, int up, int len, int all)
{
    int s2;
    int stepx;
    int best;
    int stepz;
    int t;
    OBJECT **parts;
    int stepy;
    int i;
    int k;
    int sx;
    VECTOR4 hit;
    int pts[0x84];

    obj->carrier = 0;
    if (!(obj->flags & 0x10))
        best = GroundHeight(dx + obj->pos.x, dy + obj->pos.y);
    else
        best = 0;
    if (FIELD(obj, 0x220, int)) {
        parts = FIELD(obj, 0x21c, OBJECT **);
        stepy = 0;
        stepx = 0;
        stepz = len;
        if (obj->flags & 0x400000) {
            int s1;
            int c1;

            SinCos(g_PartsYaw, &s1, &c1);
            SinCos(g_PartsPitch, &s2, &stepy);
            t = FixedMul22(len, s1);
            stepz = FixedMul22(len, c1);
            stepx = FixedMul22(stepy, t);
            stepy = FixedMul22(s2, t);
        }
        for (i = 0; i < 0x84; i += 4) {
            k = i >> 2;
            pts[i] = k * stepx + obj->pos.x + dx;
            pts[i + 1] = k * stepy + obj->pos.y + dy;
            pts[i + 2] = up + (obj->pos.z - k * stepz);
            if (pts[i + 2] < best) {
                i += 4;
                break;
            }
        }
        dy = i >> 2;
        for (dx = 0; dx < FIELD(obj, 0x220, int); dx++, parts++) {
            OBJECT *o = *parts;

            if (o->used && o->def && !(o->def->flags & 2) && (all || (o->def->flags & 0x200))) {
                if (PartsHit((VECTOR4 *)pts, len, dy, o, &hit) && hit.z >= best) {
                    best = hit.z;
                    obj->carrier = *parts;
                }
            }
        }
    }
    return best;
}

// 0x480090: the pitch and the roll of the ground under obj (from the
// heights 0x58000 in front, behind, at 0x16000 left and right); returns
// the mean height, less the height of the model of obj.
int GroundTilt(OBJECT *obj, int *pitch, int *roll, int all)
{
    int c;
    int s;
    int dx;
    int dy;
    int h1;
    int h2;
    int h3;
    int h4;
    int lift;
    char *model;

    SinCos(obj->yaw, &s, &c);
    dy = FixedMul22(0x58000, s);
    dx = FixedMul22(0x58000, c);
    h1 = HeightAt(obj, dx, dy, 0x10000, 0x10000, all);
    h2 = HeightAt(obj, -dx, -dy, 0x10000, 0x10000, all);
    *pitch = h1 - h2;
    if (*pitch > 0xa0000)
        *pitch = 0xa0000;
    if (*pitch < -0xa0000)
        *pitch = -0xa0000;
    *pitch <<= 10;
    dy >>= 2;
    dx >>= 2;
    h3 = HeightAt(obj, -dy, dx, 0x10000, 0x10000, all);
    h4 = HeightAt(obj, dy, -dx, 0x10000, 0x10000, all);
    *roll = h3 - h4;
    if (*roll > 0x28000)
        *roll = 0x28000;
    if (*roll < -0x28000)
        *roll = -0x28000;
    *roll <<= 12;
    lift = 0;
    if (!(obj->flags & 8))
        model = FIELD(obj, 0x28, char *);
    else
        model = FIELD(obj, 0x2c, char *);
    if (model)
        lift = FIELD(FIELD(model, 0x84, char *), 0x28, int) * 240 >> 8;
    return ((h1 + h2 + h3 + h4 + 2) >> 2) - lift;
}

// 0x4801f0: the place (pos) and the yaw of the user point name of the
// model of obj (OBJECT+0x2c with the flag 8, else OBJECT+0x28); without
// it, the place of obj and 0.
// near: m and pt are in the other registers (retail: m, fn and mats in edi,
// pt in esi). Tried: no fn local, the order of the declarations,
// register, the forms of the loop (index, pt++ in the body, both in the
// for).
int UserPointPlace(OBJECT *obj, char *name, VECTOR *pos, int *yaw)
{
    MODEL *m;
    USERPOINT *pt;
    int i;
    MATRIX *mats;
    VECTOR dir;

    if (pos) {
        pos->x = obj->pos.x;
        pos->y = obj->pos.y;
        pos->z = obj->pos.z;
    }
    if (!(obj->flags & 8) || (m = (MODEL *)obj->unknown2c) == 0) {
        m = obj->model;
        if (!m)
            return 0;
    }
    pt = m->points;
    for (i = 0; i < m->numpoints; i++, pt++)
        if (!_stricmp(pt->name, name))
            break;
    if (i == m->numpoints)
        return 0;
    if (pos) {
        if (!m->mesh)
            return 0;
        if (!FIELD(m->mesh, 0x60, int))
            return 0;
        MODELMATRIXFN fn = m->matrix;
        mats = fn(m->mesh, obj, 0);
        if (!mats)
            return 0;
        pos->x = pt->pos.x;
        pos->y = pt->pos.y;
        pos->z = pt->pos.z;
        TransformPoint(&mats[FIELD(pt, 0x18, int)], pos, pos);
        if (yaw) {
            TransformDir(&mats[FIELD(pt, 0x18, int)], (VECTOR *)((char *)pt + 0x0c), &dir);
            *yaw = (int)(atan2((double)dir.y, (double)dir.x) * 683565275.57643158);
        }
    }
    return 1;
}

// 0x480340: the late update of each object (OBJECT+0x228; the player's
// only in a network game), the move of its effect and of its positions
// for the renderer (OBJECT+0x15a with shadows, +0x15c).
void UpdateObjectsLate(void)
{
    OBJECT *o;
    int i;
    OBJFN1 fn;

    if (g_Unknown7c72bc || !g_PlayerState.player)
        return;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o == g_PlayerState.player && !g_9f2194)
            continue;
        fn = FIELD(o, 0x228, OBJFN1);
        if (fn == ObjectNop || !fn)
            continue;
        fn(o);
        if (o->effect)
            MoveObjectEffect(o);
        if (g_ShadowDetail > 0 && FIELD(o, 0x15a, unsigned short))
            UpdateShadow(FIELD(o, 0x15a, unsigned short), o);
        if (FIELD(o, 0x15c, unsigned short))
            SetInstPos(FIELD(o, 0x15c, unsigned short), o);
    }
}

// 0x480410: the place and the target of obj (OBJINFO+0x5c).
// near: registers. Retail loads target into ecx and the chain obj->info->
// target into eax for the last store; ours the other way round. Tried: an
// OBJINFO local, a local for the target, nested ifs, an early return for
// info, memcpy for the place, target != 0, target[0].
MATRIX *TargetPlace(OBJECT *obj, int unused, PLACE *place, OBJECT **target)
{
    if (!obj)
        return 0;
    if (obj->info) {
        if (place && obj->info->target)
            *place = obj->info->target->place;
        if (target)
            *target = obj->info->target;
    }
    return &g_AimMatrix2;
}

// The square root of v (rounded as the FPU rounds).
inline int IntSqrt(int v)
{
#ifdef DFSRC_NOASM
    v = dfsrc_isqrt(v);
#else
    __asm {
        fild v
        fsqrt
        fistp v
    }
#endif
    return v;
}

// 0x480460: the state of obj (the player) for the view in s: its stance,
// its health, its target and the name of the target, the place where it
// aims and the distance to it, the number of the object that the player
// selected, its weapon and the rounds and the clips of it, its speed and
// the air strikes that are left. (Our name: ObjectStatus; main.cpp and
// waypoint.cpp call it Unknown480460.)
void Unknown480460(char *s, OBJECT *obj)
{
    int n = FIELD(obj, 0xf4, short);
    int max;
    int i;
    int vx;
    int vy;
    int k;
    int sx;
    OBJECT *o;
    char *w;
    char *def;

    FIELD(s, 0x158, OBJECT *) = obj;
    FIELD(s, 0x170, char) = 0;
    if (FIELD(obj, 0x100, int) & 0x40)
        FIELD(s, 0x50, char) = 1;
    else if (FIELD(obj, 0x100, int) & 0x20)
        FIELD(s, 0x50, char) = 2;
    else
        FIELD(s, 0x50, char) = 0;
    if (obj->attached && (obj->attached->def->flags & 0x20))
        FIELD(s, 0x50, char) = 4;
    FIELD(s, 0x14, int) = RoomPending();
    if (obj->info && (obj->info->flags & 2))
        FIELD(s, 0x50, char) = 3;
    FIELD(s, 0x172, char) = obj->side;
    if (!obj->def || !(max = MaxHealth(obj)))
        max = 1;
    FIELD(s, 0x54, unsigned int) = FixedDiv(obj->health, max);
    if (FIELD(s, 0x54, unsigned int) > 0x10000)
        FIELD(s, 0x54, unsigned int) = 0x10000;
    FIELD(s, 0, int) = 0;
    FIELD(s, 8, int) = 0;
    if (obj->info) {
        FIELD(s, 0x164, OBJECT *) = obj->info->target;
        if (FIELD(obj->info, 0x38, unsigned int) & 1)
            FIELD(s, 0, int) = 1;
        FIELD(s, 0xc, int) = (FIELD(obj->info, 0x38, unsigned int) >> 1) & 1;
    }
    if (!FIELD(s, 0x164, OBJECT *))
        FIELD(s, 0x164, int) = FIELD(obj, 0x1e4, int);
    else
        FIELD(s, 8, int) = 1;
    FIELD(s, 0x174, VECTOR) = FIELD(obj, 0x1c0, VECTOR);
    FIELD(s, 0x168, int) = VecLength(FIELD(s, 0x174, int) - obj->pos.x, FIELD(s, 0x178, int) - obj->pos.y,
        FIELD(s, 0x17c, int) - obj->pos.z);
    FIELD(s, 0x171, char) = 0;
    for (i = 0; i < g_PlayerState.unknown23c; i++) {
        if ((OBJECT *)g_PlayerState.unknown240 == g_PlayerState.objects[i]) {
            FIELD(s, 0x171, char) = i + 1;
            FIELD(s, 0x18c, int) = ((OBJECT *)g_PlayerState.unknown240)->pos.x;
            FIELD(s, 0x190, int) = ((OBJECT *)g_PlayerState.unknown240)->pos.y;
            FIELD(s, 0x194, int) = ((OBJECT *)g_PlayerState.unknown240)->pos.z;
            break;
        }
    }
    o = FIELD(s, 0x164, OBJECT *);
    if (o) {
        if (o->flags & 1)
            FIELD(s, 0x16c, char *) = (char *)o + 0xc8;
        else {
            if (o->def && strlen((char *)o->def + 0x364))
                FIELD(s, 0x16c, char *) = MenuText("item", (char *)o->def + 0x364);
            if (!FIELD(s, 0x16c, char *))
                FIELD(s, 0x16c, char *) = MenuText("item", "text_default");
        }
        if (!strlen(FIELD(s, 0x16c, char *)))
            FIELD(s, 0x16c, char *) = MenuText("item", "text_default");
    }
    w = FIELD(obj, 0xdc, char *);
    if (w && FIELD(w, 0x38, char *)) {
        FIELD(s, 0x228, char *) = w;
        FIELD(s, 0x15c, int) = FIELD(w, 0x38, int);
        FIELD(s, 0x160, int) = n - 1;
        FIELD(s, 0x3c, int) = FIELD(FIELD(w, 0x38, char *), 0xc, int);
        k = FIELD(w, 0x2c, int);
        if (k == 6 || k == 7 || k == 8)
            FIELD(s, 0x34, int) = FIELD(s, 0x38, int) = -1;
        else {
            def = FIELD(w, 0x38, char *);
            if (FIELD(def, 0x60, int))
                FIELD(s, 0x34, int) = AmmoCount(FIELD(def, 0x58, int), obj) / FIELD(FIELD(w, 0x38, char *), 0x60, int);
            else
                FIELD(s, 0x34, int) = AmmoCount(FIELD(def, 0x58, int), obj);
            if (FIELD(FIELD(w, 0x38, char *), 0xc, int) != -1) {
                def = FIELD(w, 0x38, char *);
                if (FIELD(def, 0x5c, int))
                    FIELD(s, 0x38, int) = GetSlotAmmo(FIELD(def, 0x5c, int), obj);
                else
                    FIELD(s, 0x38, int) = FIELD(w, 0x18, int);
                if (FIELD(FIELD(w, 0x38, char *), 0xc, int) == 1)
                    FIELD(s, 0x34, int) = FIELD(s, 0x38, int) + FIELD(s, 0x34, int);
            } else
                FIELD(s, 0x38, int) = -1;
        }
        FIELD(s, 0x173, char) = FIELD(FIELD(w, 0x38, char *), 0x1e2, char);
    }
    vy = obj->vel.y >> 8;
    vx = obj->vel.x >> 8;
    FIELD(s, 0x44, int) = IntSqrt(vx * vx + vy * vy) * 300 / 585;
    FIELD(s, 0x52, short) = 0;
    FIELD(s, 0x1a8, int) = g_StrikesLeft;
    FIELD(s, 0x19c, int) = 0;
    FIELD(s, 0x1a4, int) = 0;
    FIELD(s, 0x1a0, int) = 0;
}

#pragma auto_inline(off)
// 0x480820: the point at dist in the direction of the eye of obj; unless
// keep, it is moved to what blocks the line. Retail does not inline it
// into Unknown480990 (0x480990).
VECTOR *AimPoint(OBJECT *obj, int keep, int b, int dist)
{
    PLACE eye;
    VECTOR v;

    EyePlace(&eye, obj, FIELD(obj, 0xdc, char *));
    PlaceMatrix(&g_AimMatrix, &eye);
    g_AimPoint2.x = 0;
    g_AimPoint2.y = 0;
    g_AimPoint2.z = 0;
    v.x = dist;
    v.y = 0;
    v.z = 0;
    MatrixToPlace(&g_AimMatrix2, &g_AimMatrix);
    TransformPoint(&g_AimMatrix, &v, &g_AimPoint);
    if (!keep) {
        WaterCross(&eye.pos, &g_AimPoint, &g_AimPoint);
        Unknown543350(&eye, &g_AimPoint, &g_AimPoint);
    }
    return &g_AimPoint;
}

// 0x4808d0: the point at dist in the direction of the eye of obj (turned
// by dyaw and dpitch). Retail does not inline it into PlayerSoldierUpdate
// (0x47ca90).
VECTOR *AimTarget(OBJECT *obj, int dist, int dyaw, int dpitch)
{
    PLACE eye;
    VECTOR v;

    EyePlace(&eye, obj, FIELD(obj, 0xdc, char *));
    eye.angle.x += dyaw;
    eye.angle.y += dpitch;
    PlaceMatrix(&g_AimMatrix, &eye);
    g_AimPoint2.x = 0;
    g_AimPoint2.y = 0;
    g_AimPoint2.z = 0;
    v.x = dist;
    v.y = 0;
    v.z = 0;
    MatrixToPlace(&g_AimMatrix2, &g_AimMatrix);
    TransformPoint(&g_AimMatrix, &v, &g_AimPoint);
    WaterCross(&eye.pos, &g_AimPoint, &g_AimPoint);
    if (!(obj->flags & 0x10))
        Unknown543350(&eye, &g_AimPoint, &g_AimPoint);
    return &g_AimPoint;
}
#pragma auto_inline(on)

// 0x480990
void Unknown480990(OBJECT *obj, int a, int b)
{
    AimPoint(obj, a, b, 0x2ee0000);
}

// 0x4809b0: 186 steps of the animation of obj (OBJECT+0x27c).
void SkipAnimation(OBJECT *obj)
{
    int i;
    char state[0x14];

    if (obj && FIELD(obj, 0x27c, int)) {
        for (i = 0xba; i; i--)
            AnimStep(state, FIELD(obj, 0x27c, int), obj);
    }
}

// The animation n of the table tbl of an animation map: 1 when it is not
// the default one (tbl[0]).
#define HASANIM(tbl, n) ((tbl) && (tbl)[n] != (tbl)[0])

// 0x4809f0: the start of a soldier (the function 1 of the types "org0",
// "org1" and the other soldiers): its yaws, its home, its gun, the ammunition
// of its definition (OBJDEF+0x519, +0x539, +0x559, +0x579), the user points
// of its model (+0x599, +0x5a9, +0x5b9), its first animation (OBJECT+0x164)
// from its state and its path, the steps of the animation that the flags
// of +0x4c give, and the point that it aims at (3 m before it).
// The soldier data is read through the local s: VC6 then reads the yaw
// again after the copy of the home, and keeps def in ebx. The names s1 and
// c1 give retail's order of the two stack slots.
void SoldierStart(OBJECT *obj)
{
    SOLDIER *s;
    OBJINFO *info;
    OBJDEF *def;
    int *tbl;
    MODEL *model;
    USERPOINT *p;
    int i;
    int state[5];

    s = SOLDIERDATA(obj);
    info = obj->info;
    def = obj->def;
    tbl = 0;
    if (FIELD(obj, 0x27c, int))
        tbl = FIELD(FIELD(obj, 0x27c, int), 0x48, int *);
    model = obj->model;
    s->unknown1a4 = obj->wantyaw = obj->yaw;
    s->unknown19c = obj->yaw;
    s->unknown1a0 = obj->yaw;
    s->unknown190 = obj->yaw;
    s->unknown194 = obj->yaw;
    s->unknown198 = 0;
    s->unknown217 = 0;
    FIELD(obj, 0x84, int) = 0;
    obj->roll = 0;
    obj->spin = 0;
    obj->pitch = 0;
    FIELD(obj, 0x64, int) = 0;
    s->unknown200 = 0;
    FIELD(obj, 0x209, char) = 0;
    s->unknown215 = 0;
    FIELD(obj, 0x60, int) = obj->yaw;
    s->unknown1ec = 0;
    FIELD(obj, 0x1e4, int) = 0;
    FIELD(obj, 0x1e8, int) = 0;
    s->home = obj->pos;
    s->homeyaw = obj->yaw;
    if (info)
        FIELD(obj, 0x206, short) = FIELD(info, 0xb0, int) >> 6;
    FIELD(obj, 0x1bc, int) = obj->pos.z;
    FIELD(obj, 0x204, short) = FIELD(def, 0x798, short);
    if (!g_7fab10 && HASANIM(tbl, 0x61))
        FIELD(obj, 0xdc, WEAPON *) = TakeNearestGun(obj);
    if (FIELD(def, 0x519, char))
        FIELD(obj, 0x1f0, int) = FindAmmoDef(&FIELD(def, 0x519, char));
    if (FIELD(def, 0x539, char))
        FIELD(obj, 0x1fc, int) = FindAmmoDef(&FIELD(def, 0x539, char));
    if (FIELD(def, 0x559, char))
        FIELD(obj, 0x1f4, int) = FindAmmoDef(&FIELD(def, 0x559, char));
    if (FIELD(def, 0x579, char))
        FIELD(obj, 0x1f8, int) = FindAmmoDef(&FIELD(def, 0x579, char));
    if (FIELD(def, 0x599, char) && (p = FindUserPoint(model, &FIELD(def, 0x599, char))) != 0)
        FIELD(obj, 0x20d, char) = p - model->points + 1;
    else
        FIELD(obj, 0x20d, char) = 0;
    if (FIELD(def, 0x5a9, char) && (p = FindUserPoint(model, &FIELD(def, 0x5a9, char))) != 0)
        FIELD(obj, 0x20e, char) = p - model->points + 1;
    else
        FIELD(obj, 0x20e, char) = 0;
    if (FIELD(def, 0x5b9, char) && (p = FindUserPoint(model, &FIELD(def, 0x5b9, char))) != 0)
        FIELD(obj, 0x20f, char) = p - model->points + 1;
    else
        FIELD(obj, 0x20f, char) = 0;
    FIELD(obj, 0x164, int) = 1;
    if (info && info->mode)
        FIELD(obj, 0x164, int) = 0x2c;
    if ((obj->flags & 0x40) && HASANIM(tbl, 0x5e))
        FIELD(obj, 0x164, int) = 0x5e;
    if ((info->flags & 2) && HASANIM(tbl, 0x55))
        FIELD(obj, 0x164, int) = 0x55;
    if (info->path == 0x7e)
        FIELD(obj, 0x164, int) = 2;
    if (info->path == 0x7f)
        FIELD(obj, 0x164, int) = 1;
    if (FindRenderItemNear(&obj->pos, 0xf0000)) {
        if (FIELD(obj, 0x164, int) == 0x2c && tbl[0x49] != tbl[0])
            FIELD(obj, 0x164, int) = 0x49;
        if ((FIELD(obj, 0x164, int) == 0x24 || FIELD(obj, 0x164, int) == 0x52) && tbl[0x4a] != tbl[0])
            FIELD(obj, 0x164, int) = 0x4a;
        if ((FIELD(obj, 0x164, int) == 1 || FIELD(obj, 0x164, int) == 2) && tbl[0x48] != tbl[0])
            FIELD(obj, 0x164, int) = 0x48;
    }
    if (obj->attached) {
        obj->carrier = obj->attached->carrier;
        FIELD(obj, 0x164, int) = 0x61;
        FIELD(obj, 0x160, int) = 0;
        if (FIELD(obj->attached->def, 0x790, int) == 1 && tbl[0x62] != tbl[0])
            FIELD(obj, 0x164, int) = 0x62;
    }
    if (FIELD(obj, 0x27c, int)) {
        for (i = 0; i < ((obj->pathid & 0xc) + ((obj->pathid & 2) + (obj->pathid & 1) * 4) * 8) * 8 + 10; i++) {
            AnimStep(state, FIELD(obj, 0x27c, int), obj);
            if (!obj->attached)
                obj->pos.z += state[2];
        }
        if (!obj->attached)
            obj->pos.z += state[3];
    }
    if (!obj->attached)
        AnimMove(obj);
    {
        VECTOR *t = &FIELD(obj, 0x1c0, VECTOR);
        int s1;
        int c1;

        *t = obj->aim;
        SinCos2(obj->yaw, &s1, &c1);
        FIELD(obj, 0x1c0, int) += FixedMul22(c1, 0x30000);
        FIELD(obj, 0x1c4, int) += FixedMul22(s1, 0x30000);
    }
}

// 0x480eb0: the start of a player soldier (the function 1 of the type
// "plyr"): the weapon CAR15AUTO, the full health, the yaw of the object
// for its views; the steps of the animation that the flags of +0x48 give.
void PlayerInit(OBJECT *obj, int event, int arg)
{
    int i;
    SOLDIER *s;
    int state[5];

    s = SOLDIERDATA(obj);
    FIELD(obj, 0x100, int) &= ~0x60;
    if (g_IsHost)
        FindPlayer(obj);
    SetupObject(obj);
    if (g_PlayerState.player == obj) {
        FIELD(&g_PlayerState, 0x190, int) = 0;
        FIELD(&g_PlayerState, 0x1a0, int) = 0;
        if (!obj->unknown15a)
            obj->unknown15a = AddShadow(obj, 1);
    }
    FIELD(obj, 0xf4, short) = 3;
    obj->weapondef = FindWeaponIndex(g_DefLoadout[0]);   // "WPN_CAR15AUTO"
    if (!g_Multiplayer)
        g_PlayerState.player = obj;
    HealObject(obj);
    FIELD(obj, 0xe4, short) = FIELD(obj->def, 0x15e, short);
    if (g_Multiplayer && !g_IsHost && g_9f2194 && obj == g_PlayerState.player) {
        g_MsgLen = BuildObjState(g_MsgData, 0x400, g_PlayerState.player, 3);
        if (g_MsgLen > 0)
            NetSend(10, 1, -1, g_MsgData, g_MsgLen);
    }
    QueueRadio(obj, -1);
    FIELD(obj, 0x164, int) = 1;
    FIELD(obj, 0x160, int) = 0;
    obj->pathid = FIELD(obj, 0x48, int) + 10000;
    s->unknown215 = 0;
    s->unknown200 = 0;
    s->unknown19c = obj->yaw;
    s->unknown1a0 = obj->yaw;
    s->unknown190 = obj->yaw;
    s->unknown194 = obj->yaw;
    s->unknown217 = 0;
    FIELD(obj, 0x60, int) = obj->yaw;
    s->unknown198 = 0;
    FIELD(obj, 0x84, int) = 0;
    obj->spin = 0;
    obj->roll = 0;
    FIELD(obj, 0x64, int) = 0;
    obj->pitch = 0;
    if (FIELD(obj, 0x27c, int)) {
        for (i = 0; i < ((FIELD(obj, 0x48, int) & 0xc) + ((FIELD(obj, 0x48, int) & 2)
                         + (FIELD(obj, 0x48, int) & 1) * 4) * 8) * 8 + 10; i++)
            AnimStep(state, FIELD(obj, 0x27c, int), obj);
    }
}

// Retail calls it from SoldierStart (0x4809f0).
#pragma auto_inline(off)
// 0x481090: one step of the animation of obj (OBJECT+0x27c) that moves it
// up and down; it stays on what is under it.
// The pointer z keeps retail's store of the add and the sub in memory
// (with obj->pos.z VC6 joins them).
void AnimMove(OBJECT *obj)
{
    int h;
    int step[5];
    int *z = &obj->pos.z;

    if (obj->info && FIELD(obj, 0x27c, int)) {
        AnimStep(step, FIELD(obj, 0x27c, int), obj);
        *z += step[2];
        FIELD(obj, 0x217, char) = 0;
        *z -= step[3];
        h = MoveSoldier(obj, step[3], step[4]);
        *z += step[3];
        FIELD(obj, 0x217, char) = 0;
        if (h < 0x10000)
            *z -= h;
    }
}
#pragma auto_inline(on)

// The weapon in the hands of an object.
#define CURWEAPON(obj) FIELD(obj, 0xdc, WEAPON *)

// 0x481100: the matrix m and the place out of the user point point of the
// weapon of obj: the eye in a vehicle (without a first-person model of
// the weapon); the bones of the model of obj (not firstperson); else the
// bones of the first-person model of the weapon in the matrix of the
// weapon of the player (that matrix itself for no point); without that
// model, the place and the matrix (OBJECT+0x88) of obj.
void ObjectMatrix(OBJECT *obj, USERPOINT *point, MATRIX *m, PLACE *out, int firstperson)
{
    MODEL *model;
    GMODEL *gm;
    int part;
    FMATRIX fm[64];
    FMATRIX root;
    FMATRIX f;

    part = point ? FIELD(point, 0x18, int) : 0;
    memset(out, 0, sizeof(PLACE));
    if (obj->attached && (obj->attached->def->flags & 0x20) && !CURWEAPON(obj)->def->fpmodel) {
        VehicleEye(out, 0, m, obj->attached, 0, (DFINT)point);
        return;
    }
    if (!firstperson && obj->model) {
        BoneMatrices(fm, obj, &root, 0, 0);
        MatrixFromF(m, &root);
        MatrixToPlace((MATRIX *)out, m);
        return;
    }
    if (CURWEAPON(obj)->def->fpmodel) {
        model = CURWEAPON(obj)->def->fpmodel;
        gm = FIELD(model, 0x90, GMODEL *);
        ResetWeaponSway();
        FMatrixFrom(&f, &g_PlayerState.weaponmatrix);
        BoneMatricesAt(fm, &f, gm, (DFINT)CURWEAPON(obj)->def->animobj);
        if (part > 0 && part <= FIELD(model, 0x90, GMODEL *)->numparts) {
            MatrixFromF(m, &fm[part]);
            MatrixToPlace((MATRIX *)out, m);
            return;
        }
        *m = g_PlayerState.weaponmatrix;
    } else {
        *out = obj->place;
        *m = FIELD(obj, 0x88, MATRIX);
    }
    MatrixToPlace((MATRIX *)out, m);
}

// 0x481320
int SoldierFlag212(OBJECT *obj)
{
    return FIELD(obj, 0x212, unsigned char);
}

// The place of obj relative to its carrier (OBJECT+0x13c): the difference
// turned back by the yaw, the pitch and the roll of the carrier.
#define CARRIER_LOCAL(c, dx, dy, dz, ox, oy, oz) { \
    int sy, cy, sp, cp, sr, cr, x1, y1, z1; \
    SinCos2((c)->yaw, &sy, &cy); \
    SinCos2((c)->pitch, &sp, &cp); \
    SinCos2((c)->roll, &sr, &cr); \
    sr = -sr; \
    sp = -sp; \
    sy = -sy; \
    x1 = FixedMul22(cy, dx) - FixedMul22(sy, dy); \
    y1 = FixedMul22(cy, dy) + FixedMul22(sy, dx); \
    z1 = FixedMul22(cp, dz) + FixedMul22(sp, x1); \
    ox = FixedMul22(cp, x1) - FixedMul22(sp, dz); \
    oy = FixedMul22(cr, y1) - FixedMul22(sr, z1); \
    oz = FixedMul22(cr, z1) + FixedMul22(sr, y1); \
}

// The place in the world of the point x, y, z relative to the carrier c.
#define CARRIER_WORLD(c, px, py, pz, ox, oy, oz) { \
    int sy, cy, sp, cp, sr, cr, y1, z1, x1, x0; \
    SinCos2((c)->roll, &sr, &cr); \
    SinCos2((c)->pitch, &sp, &cp); \
    SinCos2((c)->yaw, &sy, &cy); \
    x0 = px; \
    z1 = FixedMul22(cr, pz) + FixedMul22(sr, py); \
    x1 = FixedMul22(cp, x0) - FixedMul22(sp, z1); \
    y1 = FixedMul22(cr, py) - FixedMul22(sr, pz); \
    ox = FixedMul22(cy, x1) - FixedMul22(sy, y1); \
    oy = FixedMul22(sy, x1) + FixedMul22(cy, y1); \
    oz = FixedMul22(cp, z1) + FixedMul22(sp, x0); \
    ox += (c)->pos.x; \
    oy += (c)->pos.y; \
    oz += (c)->pos.z; \
}

// 0x481330: the save (op 1) and the load (op 2) of a soldier ("org0",
// "org1", "ewep", "ele0", "flag"): kind 1 its target; kind 11 its place
// (relative to its carrier, if it has one), the low byte of its flags, the
// yaw it wants, +0x1a4, +0x18c and +0x164; kind 12 its place only. Not
// for an object with the flag 4, and only in a replay.
// near: 116 bytes less (the order of the products and of the reads).
int OrgFn4(OBJIO *io)
{
    OBJECT *obj;
    OBJECT *c;
    unsigned short id;
    int x, y, z;
    int dx, dy, dz;
    unsigned char f, b1, b2, b3, b4;

    obj = io->obj;
    switch (io->op) {
    case 1:
        if (!obj->info || !g_IsHost || (obj->flags & 4))
            return -1;
        switch (io->kind) {
        case 1:
            IOWRITE(io, int, obj->info->target ? OBJINDEX(obj->info->target) : -1);
            break;
        case 11:
            dx = obj->pos.x;
            dy = obj->pos.y;
            dz = obj->pos.z;
            c = obj->carrier;
            if (c) {
                dx -= c->pos.x;
                dy -= c->pos.y;
                dz -= c->pos.z;
                CARRIER_LOCAL(c, dx, dy, dz, x, y, z);
                IOWRITE(io, short, (short)OBJINDEX(c) + 1);
                IOPACK(io, x);
                IOPACK(io, y);
                IOPACK(io, z);
            } else {
                IOWRITE(io, short, 0);
                IOPACK(io, dx - g_ServerCounts.a);
                IOPACK(io, dy - g_ServerCounts.b);
                IOPACK(io, dz - g_ServerCounts.c);
            }
            IOWRITE(io, char, (char)obj->flags);
            IOWRITE(io, char, (unsigned int)obj->wantyaw >> 24);
            IOWRITE(io, char, (unsigned int)FIELD(obj, 0x1a4, int) >> 24);
            IOWRITE(io, char, (unsigned int)obj->unknown18c >> 24);
            IOWRITE(io, char, (char)obj->unknown164);
            break;
        case 12:
            dx = obj->pos.x;
            dy = obj->pos.y;
            dz = obj->pos.z;
            c = obj->carrier;
            if (c) {
                dx -= c->pos.x;
                dy -= c->pos.y;
                dz -= c->pos.z;
                CARRIER_LOCAL(c, dx, dy, dz, x, y, z);
                IOWRITE(io, short, (short)OBJINDEX(c) + 1);
                IOPACK(io, x);
                IOPACK(io, y);
                IOPACK(io, z);
            } else {
                IOWRITE(io, short, 0);
                IOPACK(io, dx - g_ServerCounts.a);
                IOPACK(io, dy - g_ServerCounts.b);
                IOPACK(io, dz - g_ServerCounts.c);
            }
            break;
        default:
            return -1;
        }
        break;
    case 2:
        switch (io->kind) {
        case 1:
            x = IOREAD(io, int);
            if (obj->info) {
                if (x == -1)
                    obj->info->target = 0;
                else
                    obj->info->target = &g_Objects[x];
            }
            break;
        case 11:
            id = IOREAD(io, unsigned short);
            if (!id) {
                x = UnpackInt(IOREAD(io, short)) + g_ClientCounts.a;
                y = UnpackInt(IOREAD(io, short)) + g_ClientCounts.b;
                z = UnpackInt(IOREAD(io, short)) + g_ClientCounts.c;
            } else {
                x = UnpackInt(IOREAD(io, short));
                y = UnpackInt(IOREAD(io, short));
                z = UnpackInt(IOREAD(io, short));
            }
            f = IOREAD(io, unsigned char);
            b1 = IOREAD(io, unsigned char);
            b2 = IOREAD(io, unsigned char);
            b3 = IOREAD(io, unsigned char);
            b4 = IOREAD(io, unsigned char);
            if (!id) {
                obj->carrier = 0;
            } else {
                c = &g_Objects[id - 1];
                obj->carrier = c;
                CARRIER_WORLD(c, x, y, z, x, y, z);
            }
            if (!(obj->flags & 4)) {
                obj->flags &= ~2;
                obj->pos.x = x;
                obj->pos.y = y;
                obj->pos.z = z;
                obj->aim.x = x;
                obj->aim.y = y;
                obj->aim.z = z;
                if (obj->def && obj->def->category == 3) {
                    obj->wantyaw = b1 << 24;
                    FIELD(obj, 0x1a4, int) = b2 << 24;
                    obj->unknown18c = b3 << 24;
                    obj->unknown164 = b4;
                    obj->speed = 0;
                    FindObjectPlane(obj);
                }
                if (!g_IsHost)
                    obj->flags = obj->flags & ~0xff | f;
            }
            break;
        case 12:
            id = IOREAD(io, unsigned short);
            if (!id) {
                x = UnpackInt(IOREAD(io, short)) + g_ClientCounts.a;
                y = UnpackInt(IOREAD(io, short)) + g_ClientCounts.b;
                z = UnpackInt(IOREAD(io, short)) + g_ClientCounts.c;
                obj->carrier = 0;
            } else {
                x = UnpackInt(IOREAD(io, short));
                y = UnpackInt(IOREAD(io, short));
                z = UnpackInt(IOREAD(io, short));
                c = &g_Objects[id - 1];
                obj->carrier = c;
                CARRIER_WORLD(c, x, y, z, x, y, z);
            }
            if (!(obj->flags & 4)) {
                obj->flags &= ~2;
                obj->pos.x = x;
                obj->pos.y = y;
                obj->pos.z = z;
                obj->aim.x = x;
                obj->aim.y = y;
                obj->aim.z = z;
                if (obj->def && obj->def->category == 3)
                    FindObjectPlane(obj);
            }
            break;
        default:
            return -1;
        }
        break;
    default:
        return -1;
    }
    return 0;
}

// 0x481fd0: the save (op 1) and the load (op 2) of a seagull ("sgul"):
// kind 11 its place, yaw, the low byte of its flags (not in a replay),
// speed, +0x16c, +0x198, +0x19c, target yaw and +0x194 (its velocity
// comes from the speed and the yaw); kind 12 its place only.
int SgulFn4(OBJIO *io)
{
    OBJECT *obj;
    int c;
    int s;

    obj = io->obj;
    switch (io->op) {
    case 1:
        switch (io->kind) {
        case 11:
            IOPACK(io, obj->pos.x - g_ServerCounts.a);
            IOPACK(io, obj->pos.y - g_ServerCounts.b);
            IOPACK(io, obj->pos.z - g_ServerCounts.c);
            IOWRITE(io, char, (unsigned int)obj->yaw >> 24);
            IOWRITE(io, char, (char)obj->flags);
            IOWRITE(io, short, obj->speed >> 8);
            IOWRITE(io, short, obj->wantspeed >> 8);
            IOWRITE(io, int, obj->counter);
            IOWRITE(io, short, obj->state >> 4);
            IOWRITE(io, char, (unsigned int)obj->wantyaw >> 24);
            IOWRITE(io, char, (char)obj->unknown194);
            break;
        case 12:
            IOPACK(io, obj->pos.x - g_ServerCounts.a);
            IOPACK(io, obj->pos.y - g_ServerCounts.b);
            IOPACK(io, obj->pos.z - g_ServerCounts.c);
            break;
        default:
            return -1;
        }
        break;
    case 2:
        switch (io->kind) {
        case 11:
            obj->pos.x = UnpackInt(IOREAD(io, short)) + g_ClientCounts.a;
            obj->pos.y = UnpackInt(IOREAD(io, short)) + g_ClientCounts.b;
            obj->pos.z = UnpackInt(IOREAD(io, short)) + g_ClientCounts.c;
            obj->yaw = IOREAD(io, char) << 24;
            {
                char f;

                f = IOREAD(io, char);
                IOTRACE(&f);
                if (!g_IsHost)
                    obj->flags = obj->flags & ~0xff | (unsigned char)f;
            }
            obj->speed = IOREAD(io, short) << 8;
            obj->wantspeed = IOREAD(io, short) << 8;
            obj->counter = IOREAD(io, int);
            obj->state = IOREAD(io, short) << 4;
            obj->wantyaw = IOREAD(io, char) << 24;
            obj->unknown194 = IOREAD(io, char);
            SinCos(obj->yaw, &s, &c);
            obj->motion[0] = FixedMul22(obj->speed, c) >> 6;
            obj->motion[1] = FixedMul22(obj->speed, s) >> 6;
            break;
        case 12:
            obj->pos.x = UnpackInt(IOREAD(io, short)) + g_ClientCounts.a;
            obj->pos.y = UnpackInt(IOREAD(io, short)) + g_ClientCounts.b;
            obj->pos.z = UnpackInt(IOREAD(io, short)) + g_ClientCounts.c;
            break;
        }
        break;
    default:
        return -1;
    }
    return 0;
}

// 0x482470: the save (op 1) and the load (op 2) of a boat ("prnh"): kind
// 11 its place, yaw, the low byte of its flags (not in a replay), its
// rocking (+0x18c, +0x190) and its throttle (+0x19c); kind 12 its place
// only.
int PrnhFn4(OBJIO *io)
{
    OBJECT *obj;
    char f;

    obj = io->obj;
    switch (io->op) {
    case 1:
        switch (io->kind) {
        case 11:
            IOPACK(io, obj->pos.x - g_ServerCounts.a);
            IOPACK(io, obj->pos.y - g_ServerCounts.b);
            IOPACK(io, obj->pos.z - g_ServerCounts.c);
            IOWRITE(io, char, (unsigned int)obj->yaw >> 24);
            IOWRITE(io, char, (char)obj->flags);
            IOWRITE(io, short, (short)obj->unknown18c);
            IOWRITE(io, short, (short)obj->unknown190);
            IOWRITE(io, char, (char)obj->state);
            break;
        case 12:
            IOPACK(io, obj->pos.x - g_ServerCounts.a);
            IOPACK(io, obj->pos.y - g_ServerCounts.b);
            IOPACK(io, obj->pos.z - g_ServerCounts.c);
            break;
        default:
            return -1;
        }
        break;
    case 2:
        switch (io->kind) {
        case 11:
            obj->pos.x = UnpackInt(IOREAD(io, short)) + g_ClientCounts.a;
            obj->pos.y = UnpackInt(IOREAD(io, short)) + g_ClientCounts.b;
            obj->pos.z = UnpackInt(IOREAD(io, short)) + g_ClientCounts.c;
            obj->yaw = IOREAD(io, char) << 24;
            f = IOREAD(io, char);
            IOTRACE(&f);
            if (!g_IsHost)
                obj->flags = obj->flags & ~0xff | (unsigned char)f;
            obj->unknown18c = IOREAD(io, short);
            obj->unknown190 = IOREAD(io, short);
            obj->state = IOREAD(io, char);
            break;
        case 12:
            obj->pos.x = UnpackInt(IOREAD(io, short)) + g_ClientCounts.a;
            obj->pos.y = UnpackInt(IOREAD(io, short)) + g_ClientCounts.b;
            obj->pos.z = UnpackInt(IOREAD(io, short)) + g_ClientCounts.c;
            break;
        }
        break;
    default:
        return -1;
    }
    return 0;
}

// 0x482820: the save (op 1) and the load (op 2) of a searchlight ("slgt";
// kind 11): its place (packed, from the place of the counts), its yaw,
// the low byte of its flags (not in a replay), its target yaw, +0x19c and
// +0x198.
int SlgtFn4(OBJIO *io)
{
    OBJECT *obj;
    char f;

    obj = io->obj;
    switch (io->op) {
    case 1:
        if (io->kind != 11)
            return -1;
        IOPACK(io, obj->pos.x - g_ServerCounts.a);
        IOPACK(io, obj->pos.y - g_ServerCounts.b);
        IOPACK(io, obj->pos.z - g_ServerCounts.c);
        IOWRITE(io, char, (unsigned int)obj->yaw >> 24);
        IOWRITE(io, char, (char)obj->flags);
        IOWRITE(io, char, (unsigned int)obj->wantyaw >> 24);
        IOWRITE(io, char, obj->state >> 24);
        IOWRITE(io, short, obj->counter >> 8);
        break;
    case 2:
        if (io->kind != 11)
            break;
        obj->pos.x = UnpackInt(IOREAD(io, short)) + g_ClientCounts.a;
        obj->pos.y = UnpackInt(IOREAD(io, short)) + g_ClientCounts.b;
        obj->pos.z = UnpackInt(IOREAD(io, short)) + g_ClientCounts.c;
        obj->yaw = IOREAD(io, char) << 24;
        f = IOREAD(io, char);
        IOTRACE(&f);
        if (!g_IsHost)
            obj->flags = obj->flags & ~0xff | (unsigned char)f;
        obj->wantyaw = IOREAD(io, char) << 24;
        obj->state = IOREAD(io, char) << 24;
        obj->counter = IOREAD(io, short) << 8;
        break;
    default:
        return -1;
    }
    return 0;
}

// 0x482a90: the save (op 1) and the load (op 2) of a penguin ("peng"):
// kind 11 its place, yaw, the low byte of its flags (not in a replay),
// target yaw and +0x19c; kind 12 its place only.
// Retail bug: the save writes +0x19c as one byte, the load reads four.
int PengFn4(OBJIO *io)
{
    OBJECT *obj;
    char f;

    obj = io->obj;
    switch (io->op) {
    case 1:
        switch (io->kind) {
        case 11:
            IOPACK(io, obj->pos.x - g_ServerCounts.a);
            IOPACK(io, obj->pos.y - g_ServerCounts.b);
            IOPACK(io, obj->pos.z - g_ServerCounts.c);
            IOWRITE(io, char, (unsigned int)obj->yaw >> 24);
            IOWRITE(io, char, (char)obj->flags);
            IOWRITE(io, char, (unsigned int)obj->wantyaw >> 24);
            IOWRITE(io, char, (char)obj->state);
            break;
        case 12:
            IOPACK(io, obj->pos.x - g_ServerCounts.a);
            IOPACK(io, obj->pos.y - g_ServerCounts.b);
            IOPACK(io, obj->pos.z - g_ServerCounts.c);
            break;
        default:
            return -1;
        }
        break;
    case 2:
        switch (io->kind) {
        case 11:
            obj->pos.x = UnpackInt(IOREAD(io, short)) + g_ClientCounts.a;
            obj->pos.y = UnpackInt(IOREAD(io, short)) + g_ClientCounts.b;
            obj->pos.z = UnpackInt(IOREAD(io, short)) + g_ClientCounts.c;
            obj->yaw = IOREAD(io, char) << 24;
            f = IOREAD(io, char);
            IOTRACE(&f);
            if (!g_IsHost)
                obj->flags = obj->flags & ~0xff | (unsigned char)f;
            obj->wantyaw = IOREAD(io, char) << 24;
#ifdef DFSRC_MODERN
            // one byte, as the save writes it (retail reads four bytes:
            // RETAIL_BUGS.md)
            obj->state = IOREAD(io, char);
#else
            obj->state = IOREAD(io, int);
#endif
            break;
        case 12:
            obj->pos.x = UnpackInt(IOREAD(io, short)) + g_ClientCounts.a;
            obj->pos.y = UnpackInt(IOREAD(io, short)) + g_ClientCounts.b;
            obj->pos.z = UnpackInt(IOREAD(io, short)) + g_ClientCounts.c;
            break;
        }
        break;
    default:
        return -1;
    }
    return 0;
}

// The place of a point relative to the carrier c, with the sines
// negated in the products (the network form of the player).
#define CARRIER_LOCAL2(c, dx, dy, dz, ox, oy, oz) { \
    int sy, cy, sp, cp, sr, cr, x1, y1, z1; \
    SinCos2((c)->yaw, &sy, &cy); \
    SinCos2((c)->pitch, &sp, &cp); \
    SinCos2((c)->roll, &sr, &cr); \
    x1 = FixedMul22(cy, dx) - FixedMul22(-sy, dy); \
    y1 = FixedMul22(cy, dy) + FixedMul22(-sy, dx); \
    z1 = FixedMul22(cp, dz) + FixedMul22(-sp, x1); \
    ox = FixedMul22(cp, x1) - FixedMul22(-sp, dz); \
    oy = FixedMul22(cr, y1) - FixedMul22(-sr, z1); \
    oz = FixedMul22(cr, z1) + FixedMul22(-sr, y1); \
}

// The object of a network number (0: none).
#define OBJBYID(id) ((id) ? &g_Objects[(id) - 1] : 0)

// 0x482e10: the save (op 1, 3) and the load (op 2, 4) of a player soldier
// ("plyr"): kind 11 its place (relative to its carrier), its angles, +0x74,
// the byte 2 of +0x100, the low byte of its flags, +0x164, its weapon and
// the object it is attached to (or its health state and its character);
// kind 12 its place only; kind 10 (op 3, 4) the place with the time
// g_7c7250 for the player of the session io->player.
// near: 76 bytes less (registers, the order of the products).
int PlyrFn4(OBJIO *io)
{
    OBJECT *obj;
    OBJECT *c;
    char *player;
    unsigned short id;
    unsigned short a;
    int n;
    int t;
    unsigned char f, b1, b2;
    PLACE p;
    OBJDEF *def;

    obj = io->obj;
    player = io->player;
    switch (io->op) {
    case 1:
        switch (io->kind) {
        case 11:
            p = obj->place;
            c = obj->carrier;
            if (c) {
                p.pos.x -= c->pos.x;
                p.pos.y -= c->pos.y;
                p.pos.z -= c->pos.z;
                CARRIER_LOCAL(c, p.pos.x, p.pos.y, p.pos.z, p.pos.x, p.pos.y, p.pos.z);
            }
            f = (char)obj->flags;
            if (!c) {
                IOWRITE(io, short, 0);
                IOPACK(io, p.pos.x - g_ServerCounts.a);
                IOPACK(io, p.pos.y - g_ServerCounts.b);
                IOPACK(io, p.pos.z - g_ServerCounts.c);
            } else {
                IOWRITE(io, short, (short)OBJINDEX(c) + 1);
                IOPACK(io, p.pos.x);
                IOPACK(io, p.pos.y);
                IOPACK(io, p.pos.z);
            }
            IOWRITE(io, char, (unsigned int)(obj->yaw + 0x800000) >> 24);
            IOWRITE(io, char, (unsigned int)(obj->pitch + 0x800000) >> 24);
            IOWRITE(io, short, FIELD(obj, 0x74, int));
            IOWRITE(io, char, FIELD(obj, 0x100, int) >> 16);
            IOWRITE(io, char, f);
            IOWRITE(io, char, (char)obj->unknown164);
            IOWRITE(io, char, (char)obj->weapondef);
            if (!obj->attach) {
                IOWRITE(io, short, (HealthState(obj) & 3) * 16 + (FIELD(obj, 0x244, unsigned char) & 0xf) | 0x8000);
            } else {
                IOWRITE(io, short, (short)OBJINDEX(obj->attached) + 1);
            }
            break;
        case 12:
            p = obj->place;
            c = obj->carrier;
            if (!c) {
                IOWRITE(io, short, 0);
                IOPACK(io, p.pos.x - g_ServerCounts.a);
                IOPACK(io, p.pos.y - g_ServerCounts.b);
                IOPACK(io, p.pos.z - g_ServerCounts.c);
                break;
            }
            p.pos.x -= c->pos.x;
            p.pos.y -= c->pos.y;
            p.pos.z -= c->pos.z;
            CARRIER_LOCAL(c, p.pos.x, p.pos.y, p.pos.z, p.pos.x, p.pos.y, p.pos.z);
            IOWRITE(io, short, (short)OBJINDEX(c) + 1);
            IOPACK(io, p.pos.x);
            IOPACK(io, p.pos.y);
            IOPACK(io, p.pos.z);
            break;
        default:
            return -1;
        }
        break;
    case 2:
        if (io->kind == 11) {
            id = IOREAD(io, unsigned short);
            if (!OBJBYID(id)) {
                obj->pos.x = UnpackInt(IOREAD(io, short)) + g_ClientCounts.a;
                obj->pos.y = UnpackInt(IOREAD(io, short)) + g_ClientCounts.b;
                obj->pos.z = UnpackInt(IOREAD(io, short)) + g_ClientCounts.c;
            } else {
                obj->pos.x = UnpackInt(IOREAD(io, short));
                obj->pos.y = UnpackInt(IOREAD(io, short));
                obj->pos.z = UnpackInt(IOREAD(io, short));
            }
            obj->yaw = IOREAD(io, unsigned char) << 24;
            obj->pitch = IOREAD(io, unsigned char) << 24;
            FIELD(obj, 0x74, int) = IOREAD(io, short);
            FIELD(obj, 0x100, int) = IOREAD(io, unsigned char) << 16 | FIELD(obj, 0x100, int) & 0xffff;
            f = IOREAD(io, unsigned char);
            b1 = IOREAD(io, unsigned char);
            b2 = IOREAD(io, unsigned char);
            a = IOREAD(io, unsigned short);
            obj->wantyaw = obj->yaw;
            obj->flags = obj->flags & ~0xff | f;
            obj->unknown164 = b1;
            obj->speed = 0;
            obj->weapondef = b2 & 0x3f;
            if (!id) {
                obj->carrier = 0;
            } else {
                c = &g_Objects[id - 1];
                obj->carrier = c;
                CARRIER_WORLD(c, obj->pos.x, obj->pos.y, obj->pos.z, obj->pos.x, obj->pos.y, obj->pos.z);
            }
            if (!(a & 0x8000)) {
                obj->attached = &g_Objects[a - 1];
                FindObjectPlane(obj);
                return 0;
            }
            obj->attach = 0;
            FIELD(obj, 0x244, int) = a & 0xf;
            if (!g_IsHost && g_PlayerState.player != obj)
                obj->health = HealthLevel(obj, (unsigned char)a >> 4 & 3);
            n = FindObjDef(GetCammo(FIELD(obj, 0x244, unsigned char), 10));
            if (n != obj->used) {
                def = OBJDEFAT(n);
                obj->def = def;
                obj->used = n;
                obj->model = def->model;
                FIELD(obj, 0x2c, int) = FIELD(def, 0xc0, int);
                FIELD(obj, 0x30, int) = FIELD(def, 0xc4, int);
                SetModelFns(def->model);
                SetModelFns(FIELD(def, 0xc8, void *));
                FindObjectPlane(obj);
                return 0;
            }
            FindObjectPlane(obj);
        } else if (io->kind == 12) {
            id = IOREAD(io, unsigned short);
            if (!OBJBYID(id)) {
                obj->pos.x = UnpackInt(IOREAD(io, short)) + g_ClientCounts.a;
                obj->pos.y = UnpackInt(IOREAD(io, short)) + g_ClientCounts.b;
                obj->pos.z = UnpackInt(IOREAD(io, short)) + g_ClientCounts.c;
            } else {
                obj->pos.x = UnpackInt(IOREAD(io, short));
                obj->pos.y = UnpackInt(IOREAD(io, short));
                obj->pos.z = UnpackInt(IOREAD(io, short));
            }
            if (!id) {
                obj->carrier = 0;
                FindObjectPlane(obj);
                return 0;
            }
            c = &g_Objects[id - 1];
            obj->carrier = c;
            CARRIER_WORLD(c, obj->pos.x, obj->pos.y, obj->pos.z, obj->pos.x, obj->pos.y, obj->pos.z);
            FindObjectPlane(obj);
        }
        break;
    case 3:
        if (io->kind != 10)
            return -1;
        p = obj->place;
        c = obj->carrier;
        if (c) {
            p.pos.x -= c->pos.x;
            p.pos.y -= c->pos.y;
            p.pos.z -= c->pos.z;
            CARRIER_LOCAL2(c, p.pos.x, p.pos.y, p.pos.z, p.pos.x, p.pos.y, p.pos.z);
        }
        IOWRITE(io, int, g_7c7250);
        IOWRITE(io, int, p.pos.x);
        IOWRITE(io, int, p.pos.y);
        IOWRITE(io, int, p.pos.z);
        IOWRITE(io, short, (unsigned int)obj->yaw >> 16);
        IOWRITE(io, short, (unsigned int)obj->pitch >> 16);
        IOWRITE(io, short, FIELD(obj, 0x74, int));
        IOWRITE(io, char, FIELD(obj, 0x100, int) >> 16);
        IOWRITE(io, char, (char)obj->unknown164);
        IOWRITE(io, char, (char)obj->weapondef);
        if (!c) {
            IOWRITE(io, short, 0);
        } else {
            IOWRITE(io, short, (short)OBJINDEX(c) + 1);
        }
        break;
    case 4:
        if (io->kind != 10)
            break;
        p = obj->place;
        if (g_9dae04) {
            if (obj->health > 0) {
                obj->health = 0;
                obj->explosion = 0;
            }
            break;
        }
        t = IOREAD(io, int);
        p.pos.x = IOREAD(io, int);
        p.pos.y = IOREAD(io, int);
        p.pos.z = IOREAD(io, int);
        p.angle.x = IOREAD(io, short) << 16;
        p.angle.y = IOREAD(io, short) << 16;
        FIELD(obj, 0x74, int) = IOREAD(io, short);
        FIELD(obj, 0x100, int) = IOREAD(io, unsigned char) << 16 | FIELD(obj, 0x100, int) & 0xffff;
        b1 = IOREAD(io, unsigned char);
        b2 = IOREAD(io, unsigned char);
        id = IOREAD(io, unsigned short);
        if (!id) {
            obj->carrier = 0;
        } else {
            c = &g_Objects[id - 1];
            obj->carrier = c;
            CARRIER_WORLD(c, p.pos.x, p.pos.y, p.pos.z, p.pos.x, p.pos.y, p.pos.z);
        }
        if (obj->flags & 4 || g_9f3710 || FIELD(player, 0x68e8, int) != 8 || g_9dae04)
            break;
        obj->place = p;
        t = FIELD(player, 0xada4c, int);
        FIELD(player, 0xada4c, int) = p.pos.z;
        FIELD(player, 0xada50, int) = t;
        obj->weapondef = b2;
        obj->unknown164 = b1;
        obj->speed = 0;
        FindObjectPlane(obj);
        break;
    default:
        return -1;
    }
    return 0;
}

extern "C" {
void BeforeOrg(OBJECT *obj);                                 // 0x48de10 (effects.cpp)
void ComputeBones(void *s, float *out);                      // 0x418060 (animmap.c)
void FIdentity(FMATRIX *m);                                  // 0x55d650 (fixmath.cpp)
void FTranslation(FMATRIX *m, float x, float y, float z);    // 0x55d680 (fixmath.cpp)
void FPlaceMatrix(FMATRIX *m, PLACE *place);                 // 0x55db60 (fixmath.cpp)
extern int g_Unknown60a928;                                  // 0x60a928 (an object of _text, not known)
}
extern WEAPONDEF g_WeaponDefs[];                             // 0xa05360 (weapon.cpp)
extern OBJECT *g_SpeechObj2;                                 // 0x9dadd0 (script.cpp)

// The pivot of the bone n of gm turned by the matrix of the bone (the
// place of the output out, else a copy of base).
#define BONEPOINT(out, n, dx, dy, dz) { \
    char *bn = FIELD(gm, 0x14, char *) + (n) * 0x48; \
    float vx = FIELD(bn, 0x1c, float) + (dx); \
    float vy = FIELD(bn, 0x20, float) - (dy); \
    float vz = FIELD(bn, 0x24, float) + (dz); \
    neck.m[12] = vz * m[n].m[8] + vy * m[n].m[4] + vx * m[n].m[0] + m[n].m[12]; \
    neck.m[13] = vz * m[n].m[9] + vy * m[n].m[5] + vx * m[n].m[1] + m[n].m[13]; \
    neck.m[14] = vz * m[n].m[10] + vy * m[n].m[6] + vx * m[n].m[2] + m[n].m[14]; \
    *(out) = neck; \
}

// 0x484150: the matrices m of the bones of the soldier obj (its animation
// OBJECT+0x27c, then the bones of the body turned by the aim of the body
// +0x60..+0x68, the lean +0x84, the hits +0x216, the parts that are gone
// +0x104); the places of the head (a), of the bone 15 (b) and of the bone
// 5 (c) when they are given. Without a model, only the places.
// near: the order of the float stores and of the copies of the matrices.
void BoneMatrices(FMATRIX *m, OBJECT *obj, FMATRIX *a, FMATRIX *b, FMATRIX *c)
{
    OBJINFO *info;
    int inveh;
    int crouch;
    GMODEL *gm;
    void *anim;
    int n;
    int i;
    int yaw0, pitch0, roll0, roll1;
    int sway;
    int bob;
    float f;
    float *s;
    FMATRIX *src;
    char *bone;
    int k;
    int sx;
    float px, py, pz;
    float x, y, z;
    FMATRIX body;
    FMATRIX lower;
    FMATRIX neck;
    FMATRIX legs;
    FMATRIX tmp;
    FMATRIX t;
    FMATRIX hips;
    FMATRIX spine;
    FMATRIX arms;
    FMATRIX feet;
    FMATRIX root;
    FMATRIX legl;
    FMATRIX legr;
    float bones[0x4e0];

    inveh = (obj->attach && obj->health > 0) ? 1 : 0;
    info = obj->info;
    if (!obj->model) {
        if (a)
            FPlaceMatrix(a, &obj->place);
        if (b)
            FPlaceMatrix(b, &obj->place);
        if (c)
            FPlaceMatrix(c, &obj->place);
        return;
    }
    if (inveh && !obj->attached->def)
        inveh = 0;
    crouch = FIELD(obj, 0x100, int) & 0x20;
    if (info && (inveh || (info->flags & 2)))
        crouch = 0;
    BeforeOrg(obj);
    gm = FIELD(obj->model, 0x90, GMODEL *);
    anim = FIELD(obj, 0x27c, void *);
    ComputeBones(anim, bones);
    n = 0;
    s = bones;
    for (i = 0; i < FIELD(FIELD(anim, 0x40, char *), 0x14, int); i++, s += 16) {
        m[i].m[0] = s[0];
        m[i].m[1] = -s[4];
        m[i].m[2] = -s[8];
        m[i].m[4] = -s[1];
        m[i].m[5] = s[5];
        m[i].m[6] = s[9];
        m[i].m[8] = -s[2];
        m[i].m[9] = s[6];
        m[i].m[10] = s[10];
        m[i].m[12] = 0;
        m[i].m[13] = 0;
        m[i].m[14] = 0;
        m[i].m[3] = 0;
        n++;
        m[i].m[7] = 0;
        m[i].m[11] = 0;
        m[i].m[15] = 1.0f;
    }
    yaw0 = obj->yaw;
    pitch0 = obj->pitch;
    roll0 = roll1 = obj->roll;
    if (FIELD(obj, 0x164, int) == 0x5f || FIELD(obj, 0x164, int) == 0x60)
        roll1 = 0;
    obj->roll = (FIELD(obj, 0x84, int) >> 1) + FIELD(obj, 0x198, int);
    if (g_SpeechObj2 == obj)
        obj->pitch = (g_Unknown60a928 << 17) + pitch0;
    FPlaceMatrix(&root, &obj->place);
    obj->roll = roll1;
    obj->pitch = FIELD(obj, 0x64, int);
    obj->yaw = FIELD(obj, 0x60, int);
    FPlaceMatrix(&body, &obj->place);
    obj->yaw = FIELD(obj, 0x190, int);
    FPlaceMatrix(&legl, &obj->place);
    obj->yaw = FIELD(obj, 0x194, int);
    FPlaceMatrix(&legr, &obj->place);
    if (inveh) {
        obj->yaw = FIELD(obj, 0x60, int) - ((yaw0 - FIELD(obj, 0x60, int)) >> 2);
        obj->roll = FIELD(obj, 0x84, int) + roll1;
        obj->pitch = (FIELD(obj, 0x68, int) >> 1) - ((pitch0 - FIELD(obj, 0x64, int)) >> 1) + FIELD(obj, 0x64, int);
        FPlaceMatrix(&lower, &obj->place);
        obj->yaw = FIELD(obj, 0x60, int) - ((yaw0 - FIELD(obj, 0x60, int)) >> 4);
        obj->roll = (FIELD(obj, 0x84, int) >> 1) + roll1;
        obj->pitch = (FIELD(obj, 0x68, int) >> 1) + FIELD(obj, 0x64, int);
        FPlaceMatrix(&spine, &obj->place);
        hips = body;
        neck = lower;
        legs = lower;
        arms = lower;
        feet = root;
    } else {
        obj->roll = FIELD(obj, 0x84, int) + roll1;
        obj->yaw = ((FIELD(obj, 0x60, int) - yaw0) >> 2) + yaw0;
        obj->pitch = FIELD(obj, 0x68, int) + pitch0;
        FPlaceMatrix(&lower, &obj->place);
        if (!crouch && !(obj->flags & 0x420000)) {
            obj->roll = (FIELD(obj, 0x84, int) >> 1) + roll1;
            obj->yaw = ((FIELD(obj, 0x60, int) - yaw0) >> 1) + yaw0;
            obj->pitch = ((pitch0 - FIELD(obj, 0x64, int)) >> 2) + FIELD(obj, 0x64, int) + (FIELD(obj, 0x68, int) >> 1);
            FPlaceMatrix(&hips, &obj->place);
            spine = lower;
            arms = lower;
            feet = lower;
            sway = FIELD(obj, 0x200, int);
            bob = 0;
            if (FIELD(obj, 0x216, unsigned char)) {
                f = FIELD(obj, 0x216, unsigned char) * 0.07853975f;
                sway -= abs((int)(sin(f * 3.0f) * 178956960.0));
                bob = (int)(sin(f) * -238609280.0);
                if (bob > 0)
                    bob >>= 1;
                if (sway < 0)
                    sway <<= 1;
            }
            if (abs(sway) > 0x100) {
                obj->roll = FIELD(obj, 0x84, int) + roll1;
                obj->yaw = ((FIELD(obj, 0x60, int) - yaw0) >> 2) + bob + yaw0;
                obj->pitch = (pitch0 >> 1) + FIELD(obj, 0x68, int) + sway;
                FPlaceMatrix(&lower, &obj->place);
            }
            legs = lower;
            neck = lower;
            if (FIELD(obj, 0x216, char)) {
                obj->roll = FIELD(obj, 0x84, int) + roll1;
                obj->yaw = ((FIELD(obj, 0x60, int) - yaw0) >> 2) + yaw0 + bob * 2;
                obj->pitch = (pitch0 >> 1) + sway * 4 + FIELD(obj, 0x68, int);
                FPlaceMatrix(&neck, &obj->place);
            }
            if (g_WeaponDefs[obj->weapondef].specialhold == 1) {
                obj->roll = FIELD(obj, 0x84, int) + roll1 + 0xfa4fa40;
                obj->yaw = ((FIELD(obj, 0x60, int) - yaw0) >> 2) + yaw0;
                obj->pitch = (pitch0 >> 1) + FIELD(obj, 0x68, int) - 0xfa4fa40;
                FPlaceMatrix(&legs, &obj->place);
            }
        } else {
            hips = body;
            spine = body;
            arms = body;
            feet = body;
            neck = lower;
            if (obj->flags & 0x400000)
                lower = body;
            legs = lower;
        }
    }
    if (obj->def && (obj->def->flags & 0x200)) {
        root = body;
        lower = body;
        legs = body;
        spine = body;
        arms = body;
        feet = body;
        hips = body;
        neck = body;
        legl = body;
        legr = body;
    }
    obj->yaw = yaw0;
    obj->pitch = pitch0;
    obj->roll = roll0;
    for (i = n; i < gm->numparts; i++)
        FIdentity(&m[i]);
    bone = FIELD(gm, 0x14, char *);
    for (i = 0; i < gm->numparts; i++, bone += 0x48) {
        if (obj->hitmask & (1 << i)) {
            memset(&m[i], 0, sizeof(FMATRIX));
            m[i].m[15] = 1.0f;
        }
        switch (i) {
        case 1:
            src = &hips;
            break;
        case 2:
            src = &spine;
            break;
        case 3:
        case 4:
            src = &arms;
            break;
        case 5:
        case 9:
            src = &lower;
            break;
        case 6:
        case 10:
        case 15:
            src = &legs;
            break;
        case 7:
        case 11:
        case 17:
            src = &legl;
            break;
        case 8:
        case 12:
        case 18:
            src = &legr;
            break;
        case 13:
            src = &feet;
            break;
        case 14:
            src = &root;
            break;
        case 16:
            if ((inveh && !(obj->flags & 1)) || ((obj->flags & 4) && FIELD(obj, 0x1ec, int))) {
                memset(&m[i], 0, sizeof(FMATRIX));
                m[i].m[15] = 1.0f;
            }
            src = &lower;
            break;
        default:
            src = &body;
            break;
        }
        m[i] = *FMulMatrix(&m[i], src);
        if (i == n)
            m[i] = m[14];
        k = FIELD(bone, 0x0c, int);
        px = FIELD(bone, 0x1c, float);
        py = FIELD(bone, 0x20, float);
        pz = FIELD(bone, 0x24, float);
        tmp = m[i];
        tmp.m[12] = 0;
        tmp.m[13] = 0;
        tmp.m[14] = 0;
        FTranslation(&t, -px, -py, -pz);
        t = *FMulMatrix(&t, &tmp);
        x = pz * m[k].m[8] + py * m[k].m[4] + px * m[k].m[0] + m[k].m[12];
        y = pz * m[k].m[9] + py * m[k].m[5] + px * m[k].m[1] + m[k].m[13];
        z = pz * m[k].m[10] + py * m[k].m[6] + px * m[k].m[2] + m[k].m[14];
        t.m[12] += x;
        t.m[13] += y;
        t.m[14] += z;
        m[i] = t;
    }
    if (a)
        BONEPOINT(a, 16, 0.05f, 0.05f, 0.051f);
    if (b)
        BONEPOINT(b, 15, 0.05f, 0.05f, 0.051f);
    if (c)
        BONEPOINT(c, 5, 0, 0, 0);
}

// 0x484f90: the goal of obj.
void SetSoldierGoal(OBJECT *obj, VECTOR *goal)
{
    FIELD(obj, 0x1dc, int) = 0;
    FIELD(obj, 0x1c0, VECTOR) = *goal;
}

// 0x484e20: the matrices of the bones of model in the animation anim, in
// the place f.
void BoneMatricesAt(FMATRIX *m, FMATRIX *f, GMODEL *model, DFINT anim)
{
    int n;
    int i;

    n = BoneAnim(anim, m, model);
    for (i = n; i < model->numparts; i++)
        m[i] = *f;
    for (i = 0; i < model->numparts; i++)
        m[i] = *FMulMatrix(&m[i], f);
}

// 0x484eb0: the place of the user point point (its index + 1) of the
// model of obj, with the angles of obj; the eye in a vehicle; or the
// place of obj.
void PointPlace(PLACE *out, OBJECT *obj, unsigned char point)
{
    char *up;
    MODEL *model;
    MATRIX m;
    MATRIX m2;
    FMATRIX fm[64];

    if (obj->attached) {
        VehicleEye(out, 0, &m2, obj->attached, 0, 0);
        return;
    }
    model = obj->model;
    if (point && model && model->points) {
        up = (char *)&model->points[point - 1];
        BoneMatrices(fm, obj, 0, 0, 0);
        MatrixFromF(&m, &fm[FIELD(up, 0x18, int)]);
        out->pos.x = FIELD(up, 0, int);
        out->pos.y = FIELD(up, 4, int);
        out->pos.z = FIELD(up, 8, int);
        TransformPoint(&m, &out->pos, &out->pos);
        out->angle.x = obj->yaw;
        out->angle.y = obj->pitch;
        out->angle.z = obj->roll;
        return;
    }
    *out = obj->place;
}


// 0x484fc0: 1 when the point x, y (from z + 0x1000 up to z + 0x11000)
// hits a part of obj (the list +0x21c, the count +0x220) that is solid
// (flag 1). Flag 0x400000 of obj turns the segment with the angles +0x60
// and +0x64 of obj. Retail gives the addresses of the parameters x and y
// to the calls when it does not need them any more (their home slots).
int PointInParts(OBJECT *obj, int x, int y, int z)
{
    int flat;
    int turned;
    int *parts;
    int i;
    int t;
    int s1;
    PARTRAY ray;
    char hit[0x10];
    int scale[2];

    turned = ((unsigned)obj->flags >> 22) & 1;
    flat = obj->flags & 1;
    if (FIELD(obj, 0x220, int)) {
        parts = FIELD(obj, 0x21c, int *);
        ray.from.x = x;
        ray.from.y = y;
        ray.from.z = 0x1000;
        scale[0] = 0x10000;
        ray.to.x = x;
        ray.to.y = y;
        ray.to.z = 0x11000;
        scale[1] = 0x10000;
        if (turned) {
            int c2;

            SinCos(FIELD(obj, 0x64, int), &s1, &y);
            SinCos(FIELD(obj, 0x60, int), &x, &c2);
            t = FixedMul22(ray.from.z, s1);
            ray.from.z = FixedMul22(ray.from.z, y);
            ray.from.x += FixedMul22(c2, t);
            ray.from.y += FixedMul22(x, t);
        }
        ray.from.z += z;
        ray.to.z += z;
        for (i = 0; i < FIELD(obj, 0x220, int); i++) {
            if (Unknown474330((VECTOR4 *)&ray, scale, 2, (OBJECT *)parts[i], (VECTOR4 *)hit, &x, turned + flat * 2) && (x & 1))
                return 1;
        }
    }
    return 0;
}
