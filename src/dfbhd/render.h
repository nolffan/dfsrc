// render.h -- renderer 2 (package P10, 0x50c000..0x538900): the dynamic
// lights, the models (GPM), the score screens, the ocean, the render
// lists, the scorch marks, the shaders and the shadows. The functions of
// the game have C linkage (docs/DFBHD.md).

#ifndef RENDER_H
#define RENDER_H

#include "dfint.h"
#include "glib.h"
#include <d3dx8math.h>
#include "object.h"

// lights.cpp: a dynamic light (0x54 bytes, 4096 at 0xbf6f48). A light is
// named by its index | 0x8000.
#define LIGHT_ID 0x8000
#define MAX_LIGHTS 0x1000

struct LIGHT {
    unsigned int flags;                         // +0x00, 1: used, 2: off
    VECTOR pos;                                 // +0x04
    VECTOR min;                                 // +0x10, pos - radius
    VECTOR max;                                 // +0x1c, pos + radius
    int radius;                                 // +0x28
    float r, g, b;                              // +0x2c
    float intensity;                            // +0x38
    int mode;                                   // +0x3c, 1..5: the fade
    int time;                                   // +0x40, the frames left
    int duration;                               // +0x44
    int flicker;                                // +0x48
    DFINT owner;                                  // +0x4c
    int owner2;                                 // +0x50
};

// The camera of the render (g_Camera, 0x715930: client.h's VIEW,
// terrain.h's VIEWCAM): only the place.
struct RCAMERA {
    int unknown00;
    VECTOR pos;                                 // +0x04
};

extern "C" {
void SetLightScale(int i, int on);                           // 0x50c010
void GetLightScales(int *out);                               // 0x50c040
void SetLightScales(int *in);                                // 0x50c070
void FillLightTexture(unsigned int *bits, int size, int kind); // 0x50c0a0
void InitLightShaders(void);                                 // 0x50c2b0
void InitLights(void);                                       // 0x50c7f0
void ResetLights(void);                                      // 0x50c840
void FreeLights(void);                                       // 0x50c8c0
void FreeLightShaders(void);                                 // 0x50c950
void RestoreLightShaders(void);                              // 0x50c9a0
void SaveLightScales(void);                                  // 0x50c9b0
void EndLightFades(void);                                    // 0x50c9f0
int AddLight(VECTOR *pos, int radius, int color, int mode, int time); // 0x50ca40
void RemoveLight(int id);                                    // 0x50cbb0
void SetLightIntensity(int id, float v);                     // 0x50cbf0
void SetLightFlags(int id, int set, int mask);               // 0x50cc40
void SetLightFlicker(int id, int flicker);                   // 0x50cc80
void SetLightFade(int id, int mode, int time);               // 0x50ccb0
void SetLightOwner(int id, int owner, int owner2);           // 0x50ccf0
void MoveLight(int id, VECTOR *pos);                         // 0x50cd30
void UpdateLights(void);                                     // 0x50cdb0
int *FindLights(VECTOR *min, VECTOR *max, int *count, int max_count); // 0x50ce70
int GetD3DLight(int i, D3DLIGHT8 *out);                      // 0x50d030
void SetAllLights(void);                                     // 0x50d1a0
void SetLightView(DFINT owner, int owner2);                    // 0x50d1f0
void SetLightView2(DFINT owner, int owner2);                   // 0x50d210
int LightVisible(int id);                                    // 0x50d230
int GetLightConsts(int id, float *pos, float *color, float *atten); // 0x50d2a0
void DisableAllLights(void);                                 // 0x50d3f0
void DisableFoundLights(void);                               // 0x50d430
void SetBoxLights(VECTOR *min, VECTOR *max);                 // 0x50d4a0
int EnableFoundLights(void);                                 // 0x50d6c0
void SetLightsOff(int off);                                  // 0x50dd90
void EnableLight(int id);                                    // 0x50dda0
void SetLightColor(int color);                               // 0x50ddd0
void DrawLightHalos(int masked);                             // 0x50de30

// Of other packages (P9, P11): the colour of a flickering light, and a
// position in the coordinates of Direct3D.
D3DCOLORVALUE FlickerColor(DFINT flicker);                     // 0x4fc2c0
void VecToD3D(D3DVECTOR *out, VECTOR *v);                   // 0x55d5d0
}

// gpm.cpp: a model of the GPM format ("GPM CModel"); the models are in a
// list (g_ModelList). It is the MODEL of model.h with its methods.
// The geometry of a GPM model.
struct GPMPART {
    char unknown00[0x04];
    int num04;                                  // +0x04
    char *list08;                               // +0x08, 8 bytes each (in GPMMESH's list34)
    int num0c;                                  // +0x0c
    char *list10;                               // +0x10, 0x2c bytes each (list44)
    int num14;                                  // +0x14
    char *list18;                               // +0x18, 8 bytes each (list3c)
    int numvolumes;                             // +0x1c
    struct GPMVOLUME *volumes;                  // +0x20 (vols)
    char unknown24[0x40 - 0x24];
    int box[6];                                 // +0x40, the bounds of the volumes: x min, max, y, z
    char unknown58[0x80 - 0x58];
};

// A volume of a part (0x60 bytes): +0x00 is the kind (4: ladder).
struct GPMVOLUME {
    int kind;                                   // +0x00
    char unknown04[0x30 - 0x04];
    int box[6];                                 // +0x30, x min, max, y, z
    int num48;                                  // +0x48
    char *list4c;                               // +0x4c, 0x10 bytes each (list5c)
    char unknown50[0x60 - 0x50];
};

// The mesh of a model (0x88 bytes in the file); the lists are in data.
struct GPMMESH {
    char unknown00[0x04];
    int size;                                   // +0x04, of data
    void *data;                                 // +0x08 (fmem)
    char unknown0c[0x30 - 0x0c];
    int num30;                                  // +0x30
    char *list34;                               // +0x34
    int num38;                                  // +0x38
    char *list3c;                               // +0x3c
    int num40;                                  // +0x40
    char *list44;                               // +0x44
    int numparts;                               // +0x48
    GPMPART *parts;                             // +0x4c
    int num50;                                  // +0x50
    char *list54;                               // +0x54, 0x0c bytes each
    int num58;                                  // +0x58
    char *list5c;                               // +0x5c
    int bounds;                                 // +0x60, the number of the volumes
    GPMVOLUME *vols;                            // +0x64
    char unknown68[0x88 - 0x68];
};

// A surface of an object of a model (0xe8 bytes).
struct GPMSURF {
    char unknown00[0x80];
    char *texinfo;                              // +0x80, +0x74 points to its name - 0x10
    GTexture *tex;                              // +0x84
    GMaterial *mat;                             // +0x88
    GMaterial *mat2;                            // +0x8c
    char unknown90[0xe8 - 0x90];
};

struct GPMOBJ {
    char unknown00[0x04];
    void *data;                                 // +0x04 (fmem)
    int numdescs;                               // +0x08
    char *descs;                                // +0x0c, 0x98 bytes each (GPMSURFDESC); one with env
                                                // set (+0x3d) takes the next one too
    int numgroups;                              // +0x10
    char *groups;                               // +0x14, 0x48 bytes each: +0x00 points to a GPMRECLIST
    char unknown18[0x50 - 0x18];
    int flags;                                  // +0x50, 1: the records are in reclist
    struct GPMRECLIST **reclist;                // +0x54
    char unknown58[0x60 - 0x58];
    int numrecs;                                // +0x60
    char *recs;                                 // +0x64, a count at +0x38, the indices at +0x58

    int numsurf;                                // +0x68
    GPMSURF *surf;                              // +0x6c
};

// Two lists of the records of the surfaces of an object. A record has a
// count of indices at +0x08 (unsigned short) and a flag at +0x0c; its
// indices (two bytes each) follow it.
struct GPMRECLIST {
    char *a;                                    // +0x00
    int numa;                                   // +0x04
    char *b;                                    // +0x08
    int numb;                                   // +0x0c
};
#define GPMREC_COUNT(r) (*(unsigned short *)((r) + 0x08))
#define GPMREC_FLAG(r) (*(int *)((r) + 0x0c))

// An animation of a model (0x18 bytes, two at CModel+0x13c).
struct GPMANIM {
    DFINT a;                                      // +0x00
    DFINT c;                                      // +0x04
    int b;                                      // +0x08
    int d;                                      // +0x0c
    int e;                                      // +0x10
    int loop;                                   // +0x14
};

class CModel {
public:
    CModel *next;                               // +0x00
    char unknown04[0x20 - 0x04];
    int numobjs;                                // +0x20
    char unknown24[0x88 - 0x24];
    GPMMESH *mesh;                              // +0x88
    int numverts;                               // +0x8c
    char *verts;                                // +0x90 (fmem), 0x28 bytes each
    GPMOBJ *objs[7];                            // +0x94
    int numpoints;                              // +0xb0
    USERPOINT *points;                          // +0xb4
    void *bufb8;                                // +0xb8 (delete)
    void *bufbc;                                // +0xbc (fmem)
    int unknownc0;
    void *bufc4;                                // +0xc4 (fmem)
    int unknownc8;
    void *bufcc;                                // +0xcc (fmem)
    void *bufd0;                                // +0xd0 (fmem)
    int unknownd4;
    void *bufd8;                                // +0xd8 (fmem)
    char unknowndc[0xf0 - 0xdc];
    void *buff0;                                // +0xf0 (delete)
    int unknownf4;
    int unknownf8;                              // +0xf8
    int unknownfc;                              // +0xfc
    int unknown100;
    int unknown104;
    int numindices;                             // +0x108
    char name[0x12c - 0x10c];                   // +0x10c
    int drawn;                                  // +0x12c
    int copy;                                   // +0x130, not 0: the model shares the data of another
    unsigned int flagsor;                       // +0x134, set in the flags of each surface
    unsigned int flagsand;                      // +0x138, kept of the flags of each surface
    GPMANIM anim[2];                            // +0x13c
    int animarg;                                // +0x16c
    DFINT animtime;                               // +0x170
    int frame;                                  // +0x174
    int animid[2];                              // +0x178
    int id[4];                                  // +0x180
    CModel() { memset(this, 0, sizeof(*this)); }
    ~CModel();                                                  // 0x510c90
    int Load(char *file);                                       // 0x510e10, 0: loaded
    void CountRecords(int *a, int *b);                          // 0x511b10
    unsigned int SurfFlags(struct GPMSURFDESC *s);              // 0x5163f0
    void Restore();                                             // 0x511c50
    GMaterial *MakeSurfBuffers(struct GPMSURFDESC *s);          // 0x5164b0, the last material
    GMaterial *MakeSurfBuffers2(struct GPMSURFDESC *s);         // 0x516e70, the last material
    void Release();                                             // 0x511de0
    void SetAnim(DFINT a, int b, DFINT c, int d, int e, int arg, int id); // 0x511eb0
    GPMMESH *ReadMesh();                                        // 0x514d70
    struct GPMOCC *ReadOccluders();                             // 0x514fb0
    GPMOBJ *ReadObject();                                       // 0x5157f0
    void GetIndices(unsigned short *out, int *count);           // 0x515e30
};

// The description of a surface in a .3DI file.
struct GPMSURFDESC {
    char unknown00[0x10];
    unsigned int flags;                         // +0x10
    char unknown14[0x38 - 0x14];
    unsigned char blend;                        // +0x38
    unsigned char alpha;                        // +0x39
    char unknown3a[2];
    unsigned char light;                        // +0x3c
    unsigned char env;                          // +0x3d
    char unknown3e[0x60 - 0x3e];
    unsigned char format;                       // +0x60
    char unknown61[0xa8 - 0x61];
    unsigned char flagsa8;                      // +0xa8
};

// The states of a stage of a material that a surface gives.
struct GPMSTAGEDESC {
    char unknown00[0x20];
    unsigned char op[3];                        // +0x20
    unsigned char b23;                          // +0x23
    unsigned char b24;                          // +0x24
    unsigned char b25;                          // +0x25
    unsigned char b26;                          // +0x26
    unsigned char b27;                          // +0x27
    unsigned char b28;                          // +0x28
    unsigned char b29;                          // +0x29
    unsigned char b2a;                          // +0x2a
    unsigned char b2b;                          // +0x2b
};

// The six kinds of models of the vertex buffers (the "Model Count" and
// "Created VB" texts of gpm.cpp).
class CSegmented1;
class CSegmented2;
class CSegTangent;
class CSkinned;
class CSkinTangent;
class CSkinnedOld;

// A material of the models (0xb4 bytes, 0x1000 at 0xc52018): up to four
// stages.
struct GPMSTAGE {
    GMaterial *mat;                             // +0x00
    char unknown04[0x2c - 0x04];
};

struct GPMMATERIAL {
    GPMSTAGE stage[4];                          // +0x00
    char unknownb0;
    unsigned char numstages;                    // +0xb1
    char unknownb2[2];
};

// A vertex buffer of the models and its index buffer (0x18 bytes, at
// 0xc51930).
struct MODELVB {
    IDirect3DVertexBuffer8 *vb;                 // +0x00
    IDirect3DIndexBuffer8 *ib;                  // +0x04
    int size;                                   // +0x08, of the vertices
    int isize;                                  // +0x0c, of the indices
    int vid;                                    // +0x10, 1: in video memory
    int kind;                                   // +0x14, 1: no tangents, 2: tangents
};

// The static vertices of a function (shaders.cpp, vshaders.cpp): one
// object with an empty destructor, whose atexit function is only ret
// (0x52d290). GVERTEX (glib.h) with its own destructor makes an array
// that is destroyed by ??_M.
struct RVERTEX {
    float x, y, z, rhw;
    DWORD diffuse;
    DWORD specular;
    float u0, v0;
    float u1, v1;
};

template <int N> struct RVERTS {
    RVERTEX v[N];
    ~RVERTS() {}
};

// rstream1.cpp: a stream of bits in memory (0x20 bytes).
struct BITPOS {
    int pos;
    int bit;
};

class CBitStream {
public:
    char *data;                                 // +0x00
    int size;                                   // +0x04
    int owned;                                  // +0x08, not 0: the stream frees data
    int unknown0c;                              // +0x0c
    int pos;                                    // +0x10, the byte
    int bit;                                    // +0x14, the bit of the byte
    int unknown18[2];
    CBitStream(int n);                                          // 0x5372d0
    void SetData(char *p, int n);                               // 0x537310
    void Seek(int byte, int bits);                              // 0x537350
    BITPOS *Tell();                                             // 0x537390
    void AlignByte();                                           // 0x5373b0
    void AlignDword();                                          // 0x5373d0
    void Read(void *dst, int n);                                // 0x537400
};

extern "C" {
void ClearRipples(void);                                     // 0x536f60
void SetRippleMode(int mode);                                // 0x536f80
void SetSun(int elev, int dist);                             // 0x5370e0
void RandomSun(void);                                        // 0x5371d0
void SetStreamKeys(struct RKEYS *keys);                      // 0x5374e0
unsigned char StreamKeyMask(char c);                         // 0x537500
void InitStreams(int size, int unused, unsigned short *heights); // 0x537580
void SetStreamColors(CColor fog, CColor ambient);            // 0x5379f0
void FindStreamTiles(int i, int *ids, int n);                // 0x5380b0
int GetStreamTile(int i, int id, int unused, struct RTILEINFO *out); // 0x538100
void FreeStreams(void);                                      // 0x5381c0
void ResetStreams(void);                                     // 0x538230
void SetLodDetail(float detail);                             // 0x5382f0
int FindLod(int i, int *ids, int n, int max);                // 0x538720
int GetLodTile(int i, int id, int detail, struct LODINFO *out); // 0x538770
void FreeLodStreams(void);                                   // 0x538830
void RestoreLodStreams(void);                                // 0x538880
void ReportModels(void);                                     // 0x511f70
void MakeModelIds(void);                                     // 0x512020
void GetIdList(int **list, unsigned int *count);             // 0x514d40
void SetMapHeader(int header);                               // 0x518630
void SetLoadFlags(int flags, int mask);                      // 0x518640
void SetLodScale(int mode);                                  // 0x518660
void ResetGpmModels(int flags);                                 // 0x518690
void FreeModels(void);                                       // 0x518730
void ResetModelLight(void);                                  // 0x518770
void SetNoShadowMask(int mask);                              // 0x518780
void SetModelDetail(int detail);                             // 0x518790
void RestoreModels(void);                                    // 0x518950
void ReleaseModels(void);                                    // 0x518980
void InitModelVB(void);                                      // 0x518a40
void ClearModelFrames(void);                                 // 0x518a90
USERPOINT *FindUserPoint(MODEL *model, char *name);          // 0x518ab0
void DrawModel(DFINT a, DFINT b, DFINT c, DFINT d, DFINT e, DFINT f, DFINT g); // 0x518b20
void SetModelDrawn(CModel *m);                               // 0x518b50

void PrintVBStats(void);                                     // 0x512b00
void FreeModelLists(void);                                   // 0x514c80
void PortalPlanes(struct GPMPORTAL *part, D3DXMATRIX *m, D3DXVECTOR3 *eye, D3DXVECTOR4 *back, int *nback,
                  D3DXVECTOR4 *front, int *nfront);           // 0x515280
void MakeStageDesc(struct GPMSTAGEDESC *d, struct GPMSURFDESC *s); // 0x517c60
void RestoreModelShaders(void);                              // 0x517d20
void FreeModelBuffers(void);                                 // 0x518080
void RebuildModels(void);                                    // 0x518090

// models.cpp
void LoadWeatherModels(void);                                // 0x50e6f0
void ClearWeatherModels(void);                               // 0x50e7d0
void InitWeather(void);                                      // 0x50e7f0
void DrawRain(void);                                         // 0x50ea20
int SunOnWater(int depth, VECTOR *out);                      // 0x50edd0
void DrawSnow(void);                                         // 0x50f190
void DrawSunGlare(void);                                     // 0x50f490
void DrawLightGlares(OBJECT *obj, CModel *model);            // 0x50f760
CModel *LoadGpmModel(char *name, int *size);                 // 0x5187a0 (gpm.cpp)

// scores.cpp
void InitScores(void);                                       // 0x519180
int CountSavedGames(void);                                   // 0x5192f0
void SlotInfo(int player, int slot, char *out);              // 0x519360
void ScoreSlot(int a, DFINT b);                                // 0x519460
void DrawSlots(struct VIEWPORT *view, int load);             // 0x519480
void DrawTimeBar(struct VIEWPORT *view, int x, int y);       // 0x519940
void DrawStatHeader(int y, int color);                       // 0x519ca0
void StartScores(void);                                      // 0x519a40
void InitScoreScroll(void);                                  // 0x51a2b0
char *GameTypeName(int type);                                // 0x51b020
void DrawQuitBox(struct VIEWPORT *view);                     // 0x51b120
void DrawAskBox(struct VIEWPORT *view, int x, int y);        // 0x51b1b0
void BriefingPage(int d);                                    // 0x51b240
void DrawBriefing(void);                                     // 0x51b2f0
void DrawTextLog(struct VIEWPORT *view, int x, int unused, int y); // 0x51c580
void ShowScoreText(char *text);                              // 0x51c630
void SetStatsTitle(char *title, int mode);                   // 0x51c660
void SetStatsName(char *name);                               // 0x51c6a0
void ShowObjective(int i, int win, int show);                // 0x51c6d0
void DrawDirectives(struct VIEWPORT *view);                  // 0x51c7b0
void ToggleMarks(void);                                      // 0x51d360
void ScrollScores(int n);                                    // 0x51dc30
void DrawGameOverlays(struct VIEWPORT *view);                // 0x51cc20
void DrawTeamScores(void);                                   // 0x51a530
void DrawMPBriefing(void);                                   // 0x51b5b0
void DrawZoneMeter(struct VIEWPORT *view, int x, int y);     // 0x51dc70
void GetScoreTab(int i, int *a, int *b);                     // 0x51de20
void FreeScoreIcons(void);                                   // 0x51de40

// ocean.cpp
void DrawMarks(int a, int b, int c, int d, int e, int f);    // 0x51dea0
void UpdateMarks(int dt);                                    // 0x51e030
void ClearMarks(void);                                       // 0x51e070
void CreateOceanTarget(void);                                // 0x51ea30
void InitOceanMaterials(void);                               // 0x51e650
void FreeOceanTarget(void);                                  // 0x51eb60
void FreeOceanMaterials(void);                               // 0x51ea70
void FreeOceanVB(void);                                      // 0x51eb80
void InitOceanVB(void);                                      // 0x51eb90
void DrawOcean(void);                                        // 0x520f80
void DrawOceanFrom(PLACE *p);                                // 0x520fd0

// scorch.cpp
void FindVisibleScars(void);                                 // 0x5284c0

// render.cpp
void DrawAlphaQuad(void *cam, DWORD color, int alpha);       // 0x521620
void DrawObjectNames(void);                                  // 0x521760
void DrawObjectLod(OBJECT *obj, int dist, int a);            // 0x5218a0
float SetFadeRegs(OBJECT *obj);                              // 0x521ad0
void DrawObject(OBJECT *obj, int a, int b);                  // 0x521d80
void DrawPlayerIn(OBJECT *obj);                              // 0x5220c0
void DrawViewQuad(DFINT a, int b, int c, DWORD color, int mode); // 0x5240b0
void SetObjectLights(OBJECT *obj);                           // 0x523b50
void PrepareRender(void);                                    // 0x523370
void MarkVehicleParts(void);                                 // 0x523380
void LinkVehicleParts(void);                                 // 0x523450
void FindVehicleParts(void);                                 // 0x523690
void SetObjectLightAt(OBJECT *obj, int light);               // 0x524200
void SetObjectLight(void);                                   // 0x5244a0
void SetWorldLight(void);                                    // 0x524670
void DrawWorld(struct RCAMERA *cam, int a);                  // 0x5247f0
void RenderViews(int a);                                     // 0x5249f0
void DrawReflection(void);                                   // 0x524b50
int ObjectMask(OBJECT *obj, int bit);                        // 0x524c10
void RenderFrame(void);                                      // 0x5253f0
void SetObjectBounds(OBJECT *obj);                           // 0x525640
void ClearRenderItems(void);                                 // 0x526060
int AddRenderItem(DFINT a, int b, int c, int d);               // 0x526070
void MoveRenderItem(int id, DFINT a, MATRIX *m, int radius, int d); // 0x5260f0
int FindRenderItemAxis(VECTOR *p, int *strength, VECTOR *dir); // 0x526550
void RenderItemForce(int id, VECTOR *p, VECTOR *force, int *strength); // 0x526d20

// scorch.cpp
void InitScorch(void);                                       // 0x527050
void LoadScorchTextures(void);                               // 0x5270b0
void InitScorchBuffers(void);                                // 0x527110
void FreeScorchBuffers(void);                                // 0x527160
void ResetScorch(void);                                      // 0x527190
void DiscardScorchBuffers(void);                             // 0x5271d0
float NormalizeVec(D3DXVECTOR3 *out, D3DXVECTOR3 *v);        // 0x5271f0
int HitGlass(char *name, OBJECT *obj, int part, int x, int y, int z, int kind); // 0x527240
void BlastGlass(OBJECT *obj, VECTOR *pos, int r, char *name); // 0x527850
void AddScar(OBJECT *obj, DFINT part, int x, int y, int z, int a, int b); // 0x527e10
void ImpactMark(OBJECT *obj, DFINT part, int x, int y, int z, int kind); // 0x5283d0
void DrawVisibleScars(void);                                 // 0x528660
int RemoveObjectScars(OBJECT *obj);                          // 0x528be0
void FreeObjectScars(OBJECT *obj);                           // 0x528e50
int BreakGlass(OBJECT *obj, DFINT part, int x, int y, int z, int kind, int a); // 0x529a00
void DrawObjectScars(OBJECT *obj, int lod);                  // 0x52a510

// shaders.cpp
int GetShaderVersion(void);                                  // 0x52a900
void InitShaderCaps(void);                                   // 0x52a910
void FreeShaderTargets(void);                                // 0x52a970
void InitShaderMaterials(void);                              // 0x52a9d0
void FreeShaderMaterials(void);                              // 0x52aef0
void DrawCameraView(void);                                   // 0x52b0d0
void DrawSightView(PLACE *p, int a, int b);                  // 0x52b160
void DrawZoomView(PLACE *p, int a);                          // 0x52b250
void DrawWideView(PLACE *p, int a);                          // 0x52b320
void DrawShaderGlow(void);                                   // 0x52b3e0
void DrawShaderBlur(int a);                                  // 0x52b5b0
void DrawWorldView(PLACE *place, int fov, float aspect, int a, int b, int c, DWORD color); // 0x52b7e0
void DrawShaderTargets(void);                                // 0x52bdb0
void DrawShaderPass0(void);                                  // 0x52bf30
void DrawShaderPass1(void);                                  // 0x52bf40
void DrawShaderPass(int a);                                  // 0x52c630
void CreateShaderTargets(void);                              // 0x52afd0
void DrawShaderRect(void);                                   // 0x52b050
int IsThirdPerson(void);                                     // 0x52ce00

// vshaders.cpp
struct VIEWPORT;

// A circle that DrawViewCircle draws (0x18 bytes; terrain.cpp's
// MAPCIRCLE).
struct VIEWCIRCLE {
    int x;                                      // +0x00
    int y;                                      // +0x04
    int a;                                      // +0x08
    int radius;                                 // +0x0c
    int color;                                  // +0x10, of the outline
    int fill;                                   // +0x14
};
#include "gamefont.h"
void ViewPoint(struct VIEWPORT *view, int *x, int *y);       // 0x52ced0
void ViewPointInv(struct VIEWPORT *view, int *x, int *y);    // 0x52cf20
void DrawViewText(struct VIEWPORT *view, int x, int y, int a, char *text, struct GAMEFONT *font, int color, int align); // 0x52dd90
void DrawMenuText(struct VIEWPORT *view, int x, int y, int a, char *text, struct GAMEFONT *font, int color, int align); // 0x52de40
void DrawViewTextFlags(struct VIEWPORT *view, int x, int y, int a, char *text, struct GAMEFONT *font, int color, int align, int flags); // 0x52dec0
void DrawMenuTextFlags(struct VIEWPORT *view, int x, int y, int a, char *text, struct GAMEFONT *font, int color, int align, int flags); // 0x52df70
void DrawViewTextA(struct VIEWPORT *view, int x, int y, int a, char *text, struct GAMEFONT *font, int color, int align); // 0x52dff0
void DrawViewLineB(struct VIEWPORT *view, int x1, int y1, int a1, int x2, int y2, int a2, int color); // 0x52cf50
void DrawViewLine(struct VIEWPORT *view, int x1, int y1, int a1, int x2, int y2, int a2, int color); // 0x52d600
void DrawViewLineA(struct VIEWPORT *view, int x0, int y0, int x1, int y1, int color, int alpha); // 0x52d2a0
void DrawViewLineD(struct VIEWPORT *view, int x0, int y0, int x1, int y1, int color, int alpha); // 0x52daa0
void DrawViewLineC(struct VIEWPORT *view, int x1, int y1, int a1, int x2, int y2, int a2, int color); // 0x52d850
void DrawViewCircle(struct VIEWPORT *view, struct VIEWCIRCLE *c); // 0x52e0a0
void ResetViewClip(struct VIEWPORT *view);                   // 0x52e250
void SetViewClip(struct VIEWPORT *view, int x0, int y0, int x1, int y1); // 0x52e290
void DrawFrame(struct VIEWPORT *view, int x1, int y1, int x2, int y2, int a, int color); // 0x52e2c0
void FillFrame(struct VIEWPORT *view, int x1, int y1, int x2, int y2, int a, int color, int fill); // 0x52e340
void FillBox(struct VIEWPORT *view, int x1, int y1, int x2, int y2, int a, int color); // 0x52e440
void DrawDiamond(struct VIEWPORT *view, int x, int y, int a, int size, int color); // 0x52e4e0
void DrawOctagon(struct VIEWPORT *view, int x, int y, int a, int size, int color); // 0x52e580
void DrawTriangle(struct VIEWPORT *view, int x, int y, int a, int size, int color); // 0x52e6c0
void DrawPlus(struct VIEWPORT *view, int x, int y, int a, int size, int color); // 0x52e730
void DrawCross(struct VIEWPORT *view, int x, int y, int a, int size, int color); // 0x52e780

// shadow.cpp
void InitShadowStates(void);                                 // 0x534610
void ReleaseShadowBuffers(void);                             // 0x5347c0
void InitShadowDepth(void);                                  // 0x534800
void InitShadowLight(void);                                  // 0x534810
GMaterial *LoadShadowMaterial(char *name);                   // 0x534af0
void RestoreShadowStates(void);                              // 0x534b50
void CreateShadowTargets(void);                              // 0x534b60
void FreeShadowTargets(void);                                // 0x534ba0
void RemoveShadow(OBJECT *obj);                              // 0x534bd0
int AddShadow(OBJECT *obj, int kind);                        // 0x534c20
void DrawShadows(void);                                      // 0x5354a0
int FindLitShadows(VECTOR *pos, int range);                  // 0x535990
int NextLitShadow(OBJECT **obj, int lit);                    // 0x535c20
void ShadowLightsOff(void);                                  // 0x536070
void ShadowLightsOn(void);                                   // 0x5360b0
void SetShadowTime(int t, int n);                            // 0x536100
void CreateShadowTarget2(void);                              // 0x536170
void FreeShadowTarget2(void);                                // 0x536190

// shaders.cpp, vshaders.cpp, shadow.cpp
void InitShaders(int flags);                                 // 0x52e7e0
void InitVertexShaders(void);                                // 0x52e830
void FreePixelShaders(void);                                 // 0x533350
void FreeVertexShaders(void);                                // 0x532fb0
void FreePixelShaders(void);                                      // 0x533350
void InitPixelShaders(void);                                 // 0x5334c0
void RestoreShaderMaterials(void);                           // 0x533940

// rstream3.cpp: an empty function; the link folds the empty functions of
// the game into it.
void Nothing(void);                                          // 0x5382e0

// Of package P7 (gameloop.cpp) and of the C library (nlib.h, which
// cannot be included with glib.h).
void LoadProgressNow(void);                                  // 0x4b8f30
void *fmem_Alloc(int size, int unused1, int unused2);        // 0x5638f0
void *fmem_Free(void *p);                                    // 0x563a20
void *fmem_AllocAlign(int size, int unused1, int unused2, char *name, int align); // 0x563930
int file_ReadEx(void *buf, int size);                        // 0x564610
}

#endif
