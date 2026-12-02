// render1.h -- renderer 1 (package P9, 0x4ea570..0x50c000): the box
// images, the wakes, the DXT and image files, the cinematics, LOD, the
// sky, the models (GRM), GSys and the texture cache. The functions of
// the game have C linkage (docs/DFBHD.md).

#ifndef RENDER1_H
#define RENDER1_H

#include <string.h>

#include "glib.h"
#include "vecmath.h"

// boxes.cpp: an image of a box (a frame drawn from parts of a texture;
// 0x178 bytes, eight at 0xaa82e0).
struct BOXIMAGE {
    char name[0x20];                            // +0x00
    GTexture *tex[4];                           // +0x20
    GMaterial *mat[3];                          // +0x30
    char unknown3c[0x178 - 0x3c];
};

extern "C" {
BOXIMAGE *NewImage(char *name);                              // 0x4ea580
BOXIMAGE *FindImage(char *name);                             // 0x4ea5d0
void FreeImages(void);                                       // 0x4ea620
}

// cinema.cpp: an actor of a cut scene (actor.cpp has the same class; the
// list 0xb5a478 is cinema.cpp's).
class CActor {
public:
    CActor();                                                    // 0x4f03f0
    ~CActor();                                                   // 0x4f04b0
    virtual void Load() = 0;                    // +0x00
    virtual void Start() = 0;                   // +0x04, at its first time
    virtual void Update() = 0;                  // +0x08, each frame
    virtual void Draw() = 0;                    // +0x0c
    virtual void End() = 0;                     // +0x10, at its last time
    virtual void Free() = 0;                    // +0x14
    virtual void Save() = 0;                    // +0x18
    virtual void v1c() {}                       // +0x1c (folded into 0x55bf30)
    virtual void Reset();                       // +0x20, 0x4ed700
    virtual int Type() = 0;                     // +0x24
    virtual void SaveFlags();                   // +0x28, 0x4f0630

    int time;                                   // +0x04, when it starts
    int length;                                 // +0x08
    float frac;                                 // +0x0c, the part of its time that is done
    int scene;                                  // +0x10, 1: of the current scene
    unsigned int flags;                         // +0x14, 1: drawn in the second pass
    CActor *prev;                               // +0x18
    CActor *next;                               // +0x1c
};
struct CINECAMERA {
    PLACE place;                                // +0x00
    char unknown18[0x58 - 0x18];
};
extern "C" {
void InitCinemaTarget(void);                                 // 0x4ed720
void FreeCinemaTarget(void);                                 // 0x4ed760
void UpdateCinema(void);                                     // 0x4eef70
void ResetCinemaTime(void);                                  // 0x4eefa0
int CinemaRunning(void);                                     // 0x4eefb0 (dialog.h: Unknown4eefb0)
void GetCinemaPlace(PLACE *place);                           // 0x4ef050 (dialog.h: Unknown4ef050)
int CinemaCameraOn(void);                                    // 0x4ef0b0
void StepCinema(void);                                       // 0x4ef0d0
int CinemaKey(int key);                                      // 0x4ef390
void Unknown4ef9b0(void);                                    // 0x4ef9b0
void UpdateActors(void);                                     // 0x4f0500
void Unknown4f0bf0(void);                                    // 0x4f0bf0
void Unknown4f2cd0(void);                                    // 0x4f2cd0
void DrawActors(void);                                       // 0x4f05b0
void FreeCinema(void);                                       // 0x4ed5f0
void LoadCinema(char *name);                                 // 0x4f06a0
void SetLetterbox(void);                                     // 0x4f07f0
void SetCinemaCamera(int camera, int target, int fov);       // 0x4f08c0
void SetCinemaColors(void);                                  // 0x4f0ba0
void DrawCinema(void);                                       // 0x4ef150
void DrawCinemaOver(void);                                   // 0x4ef1e0
void RenderCinema(int target);                               // 0x4f0970
void ShowCinemaImage(char *file);                            // 0x4f0d70
void AddLoadScreen(void);                                    // 0x4f0eb0
}
void AddLocaleText();                                        // 0x4f1010 (C++ linkage)

// lod.cpp: the levels of detail (0x6c bytes, 0xb5ba88).
class CLod {
public:
    IDirect3DVertexBuffer8 *m_pVB;              // +0x00
    IDirect3DIndexBuffer8 *m_pIB;               // +0x04
    GTexture *m_Tex;                            // +0x08
    GTexture *m_Tex2;                           // +0x0c
    GMaterial *m_Mat;                           // +0x10
    float m_Dist;                               // +0x14
    char unknown18[0x40 - 0x18];
    GVertexBuffer m_VB;                         // +0x40
    char unknown5c[0x6c - 0x5c];
    CLod();                                                      // 0x4f3170
    void Restore();                                              // 0x4f31b0
    void LoadTextures();                                         // 0x4f3200
    void FreeTextures();                                         // 0x4f3290
    void Release();                                              // 0x4f32c0
    void Fill();                                                 // 0x4f3300
    void SetDist(float d);                                       // 0x4f34d0
    void Draw();                                                 // 0x4f34f0
};
extern CLod g_Lod;                                           // 0xb5ba88

extern "C" {
void DrawLod(void);                                          // 0x4f3740
int FindCtrlReg(char *name);                                 // 0x4f3770
void ClearCtrlRegs(void);                                    // 0x4f37c0
}

// hull.cpp: the hull types (0x50 bytes; "HULL", .data 0x64ae78), the
// repeated sounds of the objects (HULLSOUND, 128 at 0xb5bf00) and the
// hulls (0xb4 bytes, 128 at 0xb5c908).
struct SOUNDFILE;
struct OBJECT;
struct HULLTYPE {
    char name[0x50];
};
struct HULLSOUND {
    int min;                                    // +0x00, frames / 62
    int max;                                    // +0x04
    int time;                                   // +0x08, frames to the next play
    OBJECT *owner;                              // +0x0c
    SOUNDFILE *sound;                           // +0x10
    void Clear() { memset(this, 0, sizeof(*this)); }
};
// The model of a hull and its levels of detail.
struct MESH;
struct GMODEL;
struct HULLMODEL {
    char unknown00[0x1c];
    int numlods;                                // +0x1c
    int lod[3];                                 // +0x20, the distances of the levels 0..2
    char unknown2c[0x60 - 0x2c];
    int radius;                                 // +0x60
    char unknown64[0x84 - 0x64];
    MESH *mesh;                                 // +0x84
    char unknown88[0x90 - 0x88];
    GMODEL *lods[4];                            // +0x90, the model of each level
};
struct HULLDRAW;
struct HULL {
    HULLMODEL *model;                           // +0x00, 0: free
    PLACE place;                                // +0x04
    VECTOR vel;                                 // +0x1c
    int spin[3];                                // +0x28, the turn of each frame
    MATRIX matrix;                              // +0x34
    char kind;                                  // +0x74
    char unknown75;                             // +0x75
    char unknown76[0x7c - 0x76];
    unsigned int hidden;                        // +0x7c, the parts that are not drawn
    char unknown80[0x84 - 0x80];
    int radius;                                 // +0x84
    float unknown88;                            // +0x88, the scale
    char unknown8c[0xac - 0x8c];
    void (*update)(HULL *h);                    // +0xac
    void (*draw)(HULLDRAW *d, int lod);         // +0xb0
};
extern "C" {
int FindHullType(char *name);                                // 0x4f3800
HULLTYPE *GetHullType(int i);                                // 0x4f3840
void AddHullSound(int min, int max, SOUNDFILE *sound, OBJECT *owner); // 0x4f3860
void RemoveHullSounds(OBJECT *owner);                        // 0x4f38c0
void RemoveHullSound(OBJECT *owner, SOUNDFILE *sound);       // 0x4f3900
void UpdateHullSounds(void);                                 // 0x4f3940
void ResetHulls(void);                                       // 0x4f39b0
HULL *NewHull(void);                                         // 0x4f39e0
void FindHulls(void);                                        // 0x4f3a30
void DrawHull(HULLDRAW *d, int lod);                         // 0x4f3b60
void AddHull(HULLMODEL *model, int kind, VECTOR *vel, PLACE *place); // 0x4f3e60
void HullUpdate(HULL *h);                                    // 0x4f3fb0
void HullDraw(HULLDRAW *d, int lod);                         // 0x4f41e0
void DrawHulls(void);                                        // 0x4f3cf0
void UpdateHulls(void);                                      // 0x4f3dd0
int RandomRange(float min, float max);                       // 0x4f3e10
int ModelPoint(OBJECT *obj, struct MODEL *model, char *name, VECTOR *out, int n); // 0x4f42f0
}

// sky.cpp: a colour that fades to another one (0x30 bytes).
struct COLORFADE {
    DWORD color;                                // +0x00, the target
    DWORD cur;                                  // +0x04
    int time;                                   // +0x08
    DWORD base;                                 // +0x0c, the colour of the mission
    int v[4];                                   // +0x10, the components << 20
    int d[4];                                   // +0x20
};

// The settings of the sky, the fog and the far terrain (0xacc bytes,
// g_Sky 0xb63320).
struct SKYINFO {
    char lodtex[16];                            // +0x000, the textures of CLod
    char lodtex2[16];                           // +0x010
    char sun[16];                               // +0x020, fsun.3di
    char glare[16];                             // +0x030, fglare.3di
    char star[16];                              // +0x040, fstar.3di
    int unknown050;                             // +0x050
    int water;                                  // +0x054, the height of the water
    int unknown058;                             // +0x058
    DWORD unknown05c;                           // +0x05c
    COLORFADE fades[10];                        // +0x060 (fades[3].cur: the colour of the fog, +0x0f4;
                                                //  fades[4].cur: of the far terrain, +0x124)
    char unknown240[0x248 - 0x240];
    DWORD unknown248;                           // +0x248
    DWORD unknown24c;                           // +0x24c
    DWORD unknown250;                           // +0x250
    DWORD unknown254;                           // +0x254
    DWORD unknown258;                           // +0x258
    int fogmode;                                // +0x25c
    char unknown260[0x264 - 0x260];
    int hullmargin;                             // +0x264, the end of the fog; added to the radius of a hull
    int unknown268;                             // +0x268
    int unknown26c;                             // +0x26c
    int unknown270;                             // +0x270
    int unknown274;                             // +0x274
    char unknown278[0x27c - 0x278];
    int unknown27c;                             // +0x27c
    int unknown280;                             // +0x280
    int unknown284;                             // +0x284
    int loddist;                                // +0x288
    int unknown28c;                             // +0x28c
    int unknown290;                             // +0x290
    int unknown294;                             // +0x294
    int unknown298;                             // +0x298
    int unknown29c;                             // +0x29c
    int unknown2a0;                             // +0x2a0
    int unknown2a4;                             // +0x2a4
    int unknown2a8;                             // +0x2a8
    int unknown2ac;                             // +0x2ac
    int unknown2b0;                             // +0x2b0
    int unknown2b4;                             // +0x2b4
    char unknown2b8[0xabc - 0x2b8];
    int unknownabc;                             // +0xabc, the values of the mission
    int unknownac0;                             // +0xac0
    int unknownac4;                             // +0xac4
    int unknownac8;                             // +0xac8
};
extern SKYINFO g_Sky;                                        // 0xb63320

extern "C" {
void SetSky(SKYINFO *sky);                                   // 0x4f6110
void GetSky(SKYINFO *sky);                                   // 0x4f6130
void InitColorFade(COLORFADE *f);                            // 0x4f4f80
void WaterCross(VECTOR *a, VECTOR *b, VECTOR *out);          // 0x4f6080
void InitSky(void);                                          // 0x4f43e0
int LoadSky(char *trn, char *env, int arg);                  // 0x4f4580
void ResetSkyColors(void);                                   // 0x4f4ff0
void ApplySkyFog(void);                                      // 0x4f5450
void StartColorFade(COLORFADE *f, int time);                 // 0x4f54c0
void UpdateColorFade(COLORFADE *f);                          // 0x4f5570
}

// texcache.cpp, mdtcache.cpp
struct D3DXMATRIX;
extern "C" {
GTexture *LoadTexture(char *name, int a, int flags);         // 0x4f9f30
GTexture *LoadTexture2(char *name, char *path, int a, int flags); // 0x4fa6a0
GTexture *LoadColorTexture(char *name, int c, unsigned flags); // 0x4fa360
GTexture *LoadAlphaTexture(char *name, int c, unsigned flags); // 0x4fa500
GTexture *LoadBrightTexture(char *name, int c, unsigned flags); // 0x4fa1b0
void Unknown4f9790(void);                                    // 0x4f9790
void Unknown4fd330(void);                                    // 0x4fd330
}

// wake.cpp: a splash on the water (0x18 bytes, 128 at 0xb19868).
struct SPLASH {
    int used;                                   // +0x00
    int x;                                      // +0x04
    int z;                                      // +0x08
    int time;                                   // +0x0c, frames since the start
    float size;                                 // +0x10
    float scale;                                // +0x14
    SPLASH() { memset(this, 0, sizeof(*this)); }
    ~SPLASH() {}
    void Draw();                                                 // 0x4eb960
    static SPLASH all[128];                     // 0xb19868
};

// A wake (0x18 bytes, 100 at 0xaa8eb0).
struct WAKE {
    char unknown00[0x14];
    int time;                                   // +0x14, frames to live
};

extern "C" {
void UpdateSplashes(void);                                   // 0x4eb670
void CreateWakeBuffers(void);                                // 0x4eb790
void ReleaseRender(void);                                    // 0x4eb560
void RestoreRender(void);                                    // 0x4eb5e0
void InitWakeBuffers(void);                                  // 0x4ebb30
void LoadWakeTextures(void);                                 // 0x4ebb60
void FreeWakeBuffers(void);                                  // 0x4ebbe0
void FreeWakeTextures(void);                                 // 0x4ebc30
void AddSplash(int x, int z, float size);                    // 0x4ebc70
void DrawSplashes(void);                                     // 0x4ebcd0
void UpdateWakes(void);                                      // 0x4ebcf0
void DrawWakePrims(int type, void *verts, unsigned count);   // 0x4ebd70
}

// dxt.cpp: a picture in memory (0x30 bytes); IMAGEFILE (nlib.h) is the
// same without the last field (0x2c bytes).
struct PICTURE {
    char name[0x10];                            // +0x00, without the path
    int size;                                   // +0x10, pixels or bytes
    unsigned int flags;                         // +0x14, 1: has a zero pixel, 0x10: powers of 2
    int wmask;                                  // +0x18
    int hmask;                                  // +0x1c
    short width;                                // +0x20
    short height;                               // +0x22
    short wbits;                                // +0x24
    short hbits;                                // +0x26
    unsigned char *data;                        // +0x28
    unsigned char *pal;                         // +0x2c, the palette of a PCX picture (after the pixels)
};

// The image file of the C library's C files (nlib.h declares it for C).
struct IMAGEFILE {
    char name[0x10];                            // +0x00, 8 characters without the extension
    int size;                                   // +0x10
    unsigned int flags;                         // +0x14, 0x10: the sides are powers of 2
    int wmask;                                  // +0x18
    int hmask;                                  // +0x1c
    short width;                                // +0x20
    short height;                               // +0x22
    short wbits;                                // +0x24
    short hbits;                                // +0x26
    void *data;                                 // +0x28
};

extern "C" {
void FreePicture(PICTURE *pic);                              // 0x4ec3c0
void SetPictureInfo(PICTURE *pic, char *path);               // 0x4ec7c0
void SetImageInfo(IMAGEFILE *img, char *path);               // 0x4ec8d0
void AllocPicture(PICTURE *pic, int width, int height);      // 0x4ec420
int LoadPictureFile(PICTURE *pic, char *name);               // 0x4ecc20
int LoadDxtPicture(PICTURE *pic, char *name);                // 0x4ecc90
void InitPicture(PICTURE *pic);                              // 0x4ed540
void FreeImage(IMAGEFILE *img);                              // 0x4ec3f0
void InitImage(IMAGEFILE *img);                              // 0x4ed560
int LoadTGA(IMAGEFILE *img, char *name);                // 0x4ecd70
int LoadPicture(IMAGEFILE *img, char *name);                // 0x4ed1c0
void PartPointPlace(PLACE *out, MATRIX *m, VECTOR *dir, struct OBJECT *obj, struct PARTPOINT *pt, struct GMODELINST *inst); // 0x4ebec0
void MuzzleLight(struct LIGHTOWNER *obj, VECTOR *pos);       // 0x4ec330 (action.cpp, weapon.cpp: ShakeCamera)
}

// The arrays of a mesh, that grow by 16 (with new): the faces (0x2c
// bytes), the points (0x0c bytes) and the parts (0x524 bytes).
struct GRMFACE {
    float u;                                    // +0x00
    float v;                                    // +0x04
    char unknown08;
    char name[0x1f];                            // +0x09
    char id;                                    // +0x28, in g_MeshNames
    char unknown29[3];
};
struct GRMPOINT {
    char unknown00[0x0c];
};
// An entry of a part (0x28 bytes): a name, and two floats at +0x20.
struct GRMPARTENTRY {
    char name[0x1f];                            // +0x00
    char id;                                    // +0x1f
    float u;                                    // +0x20
    float v;                                    // +0x24
};
struct GRMPART {
    char name[0x20];                            // +0x000
    GRMPARTENTRY entries[32];                   // +0x020
    int numentries;                             // +0x520
};
struct GRMBUF {
    void *data;                                 // +0x00
    int unknown04;                              // +0x04, the size
    int unknown08;                              // +0x08, the count
};

// eyes.cpp: the mesh of a GRM model (0x350 bytes, GRMMODEL+0x20).
class GRMMESH {
public:
    char name[0x104];                           // +0x000, of the base texture
    char envname[0x104];                        // +0x104
    char eyename[0x104];                        // +0x208
    GTexture *tex;                              // +0x30c, basetexture
    GMaterial *mat;                             // +0x310
    GTexture *eyetex;                           // +0x314, eyetexture
    GMaterial *eyemat;                          // +0x318
    GTexture *tex31c;                           // +0x31c
    GTexture *tex320;                           // +0x320
    GMaterial *mat324;                          // +0x324
    GMaterial *mat328;                          // +0x328
    GRMBUF buf[3];                              // +0x32c, faces, points, parts (GRMPART)
    float params[8];                            // +0x350
    int part0;                                  // +0x370
    int part1;                                  // +0x374
    float unknown378;                           // +0x378, where the eyes look
    float unknown37c;                           // +0x37c
    GRMMESH();                                                   // 0x4f75f0
    ~GRMMESH();                                                  // (folded into 0x5382e0)
    void FreeTextures();                                         // 0x4f7930
    void LoadTextures();                                         // 0x4f79e0
    void GrowFaces(int n);                                       // 0x4f7660
    void GrowPoints(int n);                                      // 0x4f7750
    void GrowParts(int n);                                       // 0x4f7830
    void FreeBufs();                                             // 0x4f84a0
    int ParseLine(struct TOKENS *tokens, int line);              // 0x4f7be0
    struct TOKENS Tokens(char *line);                            // 0x4f80a0
    int LoadText(char *name);                                    // 0x4f81a0
    int Load(char *name);                                        // 0x4f82f0
    void CollectNames();                                         // 0x4f8500
    void FindParts(char *a, char *b);                            // 0x4f8610
    void FaceUV(GRMFACE *f, float *u, float *v, float t);        // 0x4f86c0
    void SetUnknown378(float a, float b);                        // 0x4f87d0
    void Unknown4f8820(float t, int a);                          // 0x4f8820
};

// grm.cpp: a model (0x3a0 bytes, 64 at 0xb6a230).
struct GRMMODEL {
    char name[0x20];                            // +0x00, of the .GRM file
    GRMMESH mesh;                               // +0x20
    static GRMMODEL all[64];                    // 0xb6a230
};

struct GRMXY {
    int a, b;
};

// A model of an object (0x64 bytes, 256 at 0xb63e10; OBJECT+0x15c - 1).
struct GRMINST {
    int unknown00;                              // +0x00
    int target;                                 // +0x04, 0..2: g_TargetA/B
    int unknown08;                              // +0x08
    union {
        int unknown0c;                          // +0x0c
        struct OBJECT *obj;                     // the object of the model
    };
    GRMXY pos;                                  // +0x10
    int unknown18;                              // +0x18
    GRMMESH *mesh;                              // +0x1c
    int unknown20;                              // +0x20
    int unknown24;                              // +0x24
    float unknown28;                            // +0x28, the part of the blink that is done
    int unknown2c;                              // +0x2c
    int unknown30;                              // +0x30
    int unknown34;                              // +0x34
    float eyex;                                 // +0x38, where the eyes look
    float eyey;                                 // +0x3c
    float wantx;                                // +0x40, at random
    float wanty;                                // +0x44
    float lookx;                                // +0x48, given
    float looky;                                // +0x4c
    int look;                                   // +0x50, frames to look at lookx, looky
    char unknown54[0x64 - 0x54];
    GRMINST();
    ~GRMINST() {}
    void Unknown4f6260();                                        // 0x4f6260
    void Unknown4f63a0();                                        // 0x4f63a0
    static GRMINST all[256];                    // 0xb63e10
};

// 0x4f6230 (the copy that grm.cpp makes)
inline GRMINST::GRMINST()
{
    memset(this, 0, sizeof(*this));
    unknown20 = 0;
    unknown24 = 0;
    unknown34 = -1;
    unknown28 = 0;
    unknown2c = -1;
}

// What has a model of its own (an object?): the index + 0x8000.
struct GRMOWNER {
    char unknown000[0x15c];
    unsigned short inst;                        // +0x15c
};

// A position that SetInstPos takes (+0x08, +0x0c).
struct GRMPOS {
    int unknown00[2];
    GRMXY pos;                                  // +0x08
};

extern "C" {
void ResetModels(void);                                      // 0x4f6540
void ResetUnknownb6a210(void);                               // 0x4f6550
void Unknown4f6560(void);                                    // 0x4f6560
void Unknown4f6590(void);                                    // 0x4f6590
void Unknown4f65c0(void);                                    // 0x4f65c0
void CreateModelTargets(void);                               // 0x4f65f0
void FreeModelTargets(void);                                 // 0x4f6640
void FreeModelInst(struct GRMOWNER *owner);                  // 0x4f6690
int LoadModel(char *file);                                   // 0x4f66d0
int NewModelInst(int a, char *file);                         // 0x4f67e0
void Unknown4f6860(void);                                    // 0x4f6860
}

// grm.cpp: a font of the game (0x0c bytes; game.h has it as FONT).
class GFont;
struct GAMEFONT {
    GFont *font;                                // +0x00
    float sx;                                   // +0x04
    float sy;                                   // +0x08
};
struct VIEWPORT;
extern "C" {
void SetInstPos(int index, struct GRMPOS *pos);              // 0x4f69c0
void Unknown4f69f0(void);                                    // 0x4f69f0
void Unknown4f6a20(void);                                    // 0x4f6a20
void SelectInstTargets(int index);                           // 0x4f6a80
void ClearModelTargets(void);                                // 0x4f6ae0
int FindBlendMode(char *name);                               // 0x4f6b00
void InitFont(GAMEFONT *font);                                   // 0x4f6b40
void FreeFont(GAMEFONT *font);                                   // 0x4f6b60
void LoadFont(char *name, GAMEFONT *font, unsigned scale);       // 0x4f6ba0
void DrawTextAt(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6c10
void DrawTextAt2(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6c50
void DrawTextAt3(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6c90
void DrawFontText(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6cd0
void DrawFontTextA(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6d50
void DrawFontText2(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6dc0
void DrawFontText3(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6eb0
void DrawFontText2A(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6e40
void DrawFontText3A(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6f30
int CountLines(GAMEFONT *font, char *text, int width, int indent); // 0x4f6fa0
int TextWidth(char *text, GAMEFONT *font);                       // 0x4f7080
int FontHeight(int c, GAMEFONT *font);                           // 0x4f70b0
void TextSize(char *text, GAMEFONT *font, int *width, int *height); // 0x4f70e0
int Unknown4f7120(char *text, GAMEFONT *font, int x0, int y0, int x1, int y1, int a, int color, int start); // 0x4f7120
void SetModelTarget(GTarget *t);                             // 0x4f9020
void SetModelTarget2(GTarget *t);                            // 0x4f9030
void ViewPoint(VIEWPORT *view, int *x, int *y);              // 0x52ced0 (P10)
}
extern VIEWPORT g_Viewport;                                  // 0x9f72c0 (gameloop.cpp)

// gsys.cpp: a state of the model renderer (0x5c bytes; a stack from
// 0xb7a248, its top g_GState 0x64b4f4).
struct GSTATE {
    unsigned int flags;                         // +0x00
    char unknown04[0x08 - 0x04];
    int unknown08;                              // +0x08
    char unknown0c[0x1c - 0x0c];
    int unknown1c;                              // +0x1c
    char unknown20[0x24 - 0x20];
    int unknown24;                              // +0x24
    int unknown28;                              // +0x28
    int unknown2c;                              // +0x2c
    int unknown30;                              // +0x30
    char unknown34[0x38 - 0x34];
    int unknown38;                              // +0x38
    char unknown3c[0x5c - 0x3c];
};

extern "C" {
void PushGState(void);                                       // 0x4f8f40
void PopGState(void);                                        // 0x4f8f80
void PushGState2(void);                                      // 0x4f8fa0
void PushGMatrix(MATRIX *m);                                 // 0x4f8fd0
void SetGSys3(int a, int b, int c);                          // 0x4f9040
void SetGSysFlags(int flags);                                // 0x4f9060
void SetGSysUnknown64b4fc(int v);                            // 0x4f90b0
void ResetBlendMode(void);                                   // 0x4f9d20
void SaveGClip(void);                                        // 0x4f9d40
void PushGClip(void);                                        // 0x4f9d90
void PopGClip(void);                                         // 0x4f9dc0
void GetGClip(int *x, int *y, int *z);                       // 0x4f9df0
void ClearUnknownbe8b70(void);                               // 0x4f9e20
void SunDirF(float *v);                                      // 0x4f9e50
void SunDir(VECTOR *v);                                      // 0x4f9ed0
void FlushObjects(void);                                    // 0x4f9e40
}

// texcache.cpp
// A value that a control register or a wave gives (6 bytes and the
// range): the kind (0x18: the low end, 0x71: a control register, else a
// wave of CWaveTables), the register or the phase, the rate.
struct CTRLSPEC {
    unsigned char kind;                         // +0x00
    unsigned char reg;                          // +0x01
    unsigned short rate;                        // +0x02
    short lo;                                   // +0x04
    short hi;                                   // +0x06
};
// The flicker of a light: the kind (0x18: the low colour; 0x71, 0x72: a
// control register; else a wave of CWaveTables), the register or the
// phase, the rate, and the two colours (0x00rrggbb).
struct FLICKER {
    unsigned char kind;                         // +0x00
    unsigned char reg;                          // +0x01
    unsigned short rate;                        // +0x02
    DWORD lo;                                   // +0x04
    DWORD hi;                                   // +0x08
};
extern "C" {
void LightingOff(void);                                      // 0x4fb430
void SetViewport3D(DWORD x, DWORD y, DWORD w, DWORD h);      // 0x4fb450
void SetViewportNear(DWORD x, DWORD y, DWORD w, DWORD h);    // 0x4fb4b0
float SetFloat64b4ec(float v);                               // 0x4fbc80
float SetFloat64b4f0(float v);                               // 0x4fbca0
void SetWorldMatrix(D3DMATRIX *m);                           // 0x4fc0e0
void SetGameFog(float start, float end, int mode);           // 0x4fc100
D3DCOLORVALUE FlickerColorAt(struct FLICKER *f, unsigned time); // 0x4fc170
D3DCOLORVALUE FlickerColor(int flicker);                     // 0x4fc2c0
int PackColor(float r, float g, float b);                    // 0x4fc310
float CtrlValue(struct CTRLSPEC *c, int time);               // 0x4fc350
float CtrlValueNow(struct CTRLSPEC *c);                      // 0x4fc3f0
void Unknown4fc4a0(int a);                                   // 0x4fc4a0
void Unknown4fcb70(int a);                                   // 0x4fcb70
void LightsOff(void);                                        // 0x4fcb90
void Unknown4fb510(D3DMATRIX *m1, D3DMATRIX *m2, int a, int b, int c, int d, int e); // 0x4fb510
void SetShaderMatrices(int a, int b, int c, int d);          // 0x4fb7e0
}

// mdtcache.cpp
extern RECT g_GClip;                                         // 0xbe8bb0
extern int g_Unknownbe8b70[16];                              // 0xbe8b70
extern GSTATE *g_GState;                                     // 0x64b4f4 (gsys.cpp)
extern "C" {
void Unknown4fe810(void);                                    // 0x4fe810
void ResetUnknownb807b8(void);                               // 0x4fcbe0
void Unknown4fcbf0(struct MDTMODEL *model, struct MDTMATRIX *m); // 0x4fcbf0
void SetEmissive(DWORD color);                               // 0x4fcd10
void SetMaterialColors(DWORD diffuse, DWORD ambient);        // 0x4fcdd0
void SetVertexBlend(int mode);                               // 0x4ffbe0
void QueueDraw(int mesh, D3DMATRIX *m, int a, struct MDTMAT **pmat, float dist); // 0x4fe6e0
void SetUnknownb7a03c(int v);                                // 0x4fd440
void *GetUnknownbe96e0(void);                                // 0x4fd840
void SetUnknownb7fefc(int v);                                // 0x4fedb0
void Toggle64b504(void);                                     // 0x500980
void Toggle64b508(void);                                     // 0x5009a0
void Unknown4ff0c0(int a, int b, int c, int d);              // 0x4ff0c0
void Unknown4ffd60(int a, int b, int c, int d);              // 0x4ffd60
void ShaderSkinPart(struct MDTSKIN *s, D3DXMATRIX *mats, IDirect3DVertexBuffer8 *vb, IDirect3DIndexBuffer8 *ib, struct MDTSTREAM *st, DWORD shader); // 0x4ffdf0
void SkinPart(struct MDTSKIN *s, D3DMATRIX *mats, int a, IDirect3DIndexBuffer8 *ib, int b, struct MDTVERT *verts); // 0x4fff70
void DrawModels(int a, int b);                               // 0x4ffb20
void DrawModels2(int a, int b);                              // 0x4ffba0
}

// rendutil.cpp
extern "C" {
void SetRendRect(RECT *r);                                   // 0x4f87f0
}

// gsys.cpp
extern "C" void FreeEnvCubes(void);                          // 0x4f9910
extern "C" void DarkenScreen(int w, int h);                  // 0x4f9980

// The functions of the other renderer files that wake.cpp calls (their
// owners name them: P10 0x50c000..0x538900, P11 0x538900..0x5637f0).
extern "C" {
void Unknown5382e0(void);                                    // 0x5382e0 (folded empty function)
void FreeLightShaders(void);                                    // 0x50c950
void RestoreLightShaders(void);                                    // 0x50c9a0
void Unknown518080(void);                                    // 0x518080
void RebuildModels(void);                                    // 0x518090 (render.h)
void Unknown51eb80(void);                                    // 0x51eb80
void Unknown51eb90(void);                                    // 0x51eb90
void Unknown527110(void);                                    // 0x527110
void Unknown527160(void);                                    // 0x527160
void Unknown52a970(void);                                    // 0x52a970
void Unknown52afd0(void);                                    // 0x52afd0
void Unknown5347c0(void);                                    // 0x5347c0
void Unknown534800(void);                                    // 0x534800
void Unknown53f6e0(void);                                    // 0x53f6e0
void Unknown53f6f0(void);                                    // 0x53f6f0
void Unknown55cea0(void);                                    // 0x55cea0
void Unknown55cec0(void);                                    // 0x55cec0
}

#endif
