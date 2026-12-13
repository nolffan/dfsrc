// oed.h -- the declarations that the files of the object editor share.
// Reconstructed for dfsrc from df4oed.exe. The names are ours.

#ifndef OED_H
#define OED_H

#include <windows.h>

// A point or a direction (oedcad.cpp). The methods copy the vector to
// the stack (vmag takes it by value), as retail does.
class VEC3 {
public:
    float x, y, z;
    void Normalize();                           // 0x40cba0
    float Length();                             // 0x40cc40
};

// A function of time of a material ("mapfunc_u", "mapfunc_v", "alphagen";
// the names are those of the .3da file).
typedef struct FUNCGEN {
    int style;                  // +0x00, 0: none
    float rate;                 // +0x04
    float phase;                // +0x08
    float start;                // +0x0c
    float end;                  // +0x10
    char ctrlreg[64];           // +0x14, the control register (style >= 0x71)
} FUNCGEN;                      // 0x54 bytes

// A function of time of a color ("rgbgen", "colorgen").
typedef struct RGBGEN {
    int style;                  // +0x00
    float rate;                 // +0x04
    float phase;                // +0x08
    int start[3];               // +0x0c
    int end[3];                 // +0x18
    char ctrlreg[64];           // +0x24
} RGBGEN;                       // 0x64 bytes

// A material of the model (the "begin material" block of a .3da file).
typedef struct MATERIAL {
    int unknown00;              // +0x000
    char name[32];              // +0x004
    char description[80];       // +0x024
    DWORD render;               // +0x074, render_attributes (MR_*)
    DWORD physical;             // +0x078, physical_attributes
    DWORD unknown7c;            // +0x07c
    int colortype;              // +0x080, color_type
    int alphatype;              // +0x084, alpha_type
    int alphapcx;               // +0x088, use_alpha_pcx
    int animframes;             // +0x08c, anim_frames
    int animtime;               // +0x090, anim_time
    int animseq;                // +0x094, anim_sequence
    char texture[16];           // +0x098, green_texture
    char alphatexture[16];      // +0x0a8, alpha_texture
    BYTE color[4];              // +0x0b8, color_green (r g b)
    BYTE alphacolor[4];         // +0x0bc, color_alpha (r g b)
    int luminosity;             // +0x0c0
    int specintensity;          // +0x0c4, specular_intensity
    int specsharpness;          // +0x0c8, specular_sharpness
    int transparency;           // +0x0cc
    int textures[3];            // +0x0d0, of the export (exp3di.cpp)
    int alphatex;               // +0x0dc
    DWORD multitexture;         // +0x0e0, multitexture_flags (MT_*)
    char unknowne4[4];
    float uoffset;              // +0x0e8
    float voffset;              // +0x0ec
    float utiling;              // +0x0f0
    float vtiling;              // +0x0f4
    BYTE alphatest;             // +0x0f8, alpha_test
    char unknownf9[3];
    int blending;               // +0x0fc, blending_mode
    FUNCGEN mapu;               // +0x100, mapfunc_u
    FUNCGEN mapv;               // +0x154, mapfunc_v
    RGBGEN rgbgen;              // +0x1a8
    FUNCGEN alphagen;           // +0x20c
    int reflect[3];             // +0x260, reflect_r, _g, _b
    int reflecttype;            // +0x26c
    int reflectalpha;           // +0x270
    int actionplane;            // +0x274, actionplane_type
    int projector;              // +0x278, projector_type
    int noreceive;              // +0x27c, projector_no_receive
    int projyaw;                // +0x280
    int projpitch;              // +0x284
    int shader;                 // +0x288, shader_type
    VEC3 bmin;                  // +0x28c, the box of the triangles
    VEC3 bmax;                  // +0x298
    VEC3 center;                // +0x2a4
    int treelights;             // +0x2b0, shown as "Magic Tree Light (%ld)"
    int treeids[32];            // +0x2b4
    VEC3 treemin[32];           // +0x334, the boxes of the tree lights
    VEC3 treemax[32];           // +0x4b4
    VEC3 treecenter[32];        // +0x634
} MATERIAL;                     // 0x7b4 bytes

// MATERIAL.render
#define MR_2SIDED           0x00000001      // "2 Sided"
#define MR_DONTDRAW         0x00000020      // "Don't Draw"
#define MR_ALPHATEST        0x00000400      // "Alpha Test"
#define MR_UVCLAMP          0x00000800      // "UV Clamp"
#define MR_ALPHAINVERT      0x00001000      // "Invert" (of the alpha test)
#define MR_NOGAMEDIFFUSE    0x00010000      // clear: "Add Game Diffuse"
#define MR_NOTREFLECTABLE   0x00100000      // "Not Reflectable"
#define MR_LESSFOG          0x00400000      // "Less Fog"
#define MR_MAGICTREELIGHT   0x00800000      // "Magic Tree Light"
// MATERIAL.physical
#define MP_MOVEIGNORE       0x00000100      // "Move Ignore"
#define MP_NOSCARRING       0x00001000      // "No scarring"
#define MP_BACKMOVEIGNORE   0x00002000      // "Backface Move Ignore"
// MATERIAL.multitexture
#define MT_SECONDPASS       0x00000002      // the material is the second pass of the one before it

// A name of a value (the tables end with value -1).
typedef struct NAMEVAL {
    const char *name;
    int value;
} NAMEVAL;
const char *FindName(const NAMEVAL *t, int value);      // 0x41f020

// oedmatdlg.cpp
extern NAMEVAL g_ColorTypes[];                  // 0x4b20c0
extern NAMEVAL g_AlphaTypes[];                  // 0x4b20e0
extern NAMEVAL g_BlendModes[];                  // 0x4b2100
extern NAMEVAL g_PhysicalTypes[];               // 0x4b2130
extern NAMEVAL g_RgbGenStyles[];                // 0x4b2190
extern NAMEVAL g_AlphaGenStyles[];              // 0x4b2278
extern NAMEVAL g_MapFuncStyles[];               // 0x4b22f8
extern NAMEVAL g_ReflectTypes[];                // 0x4b24d0
extern NAMEVAL g_ActionPlaneTypes[];            // 0x4b24f8
extern NAMEVAL g_ProjectorTypes[];              // 0x4b2510
extern NAMEVAL g_ShaderTypes[];                 // 0x4b2528
extern NAMEVAL g_SkinShaderTypes[];             // 0x4b2588
void MaterialDlgRead(HWND hDlg, MATERIAL *m);
char *FuncGenText(FUNCGEN *f, int ints, int lines);
char *RgbGenText(RGBGEN *g);
char *MaterialFxText(MATERIAL *m);
void MaterialDlgWrite(HWND hDlg, MATERIAL *sel);
void MaterialDlgEnable(HWND hDlg, MATERIAL *m);
void MaterialDlgEnableMain(HWND hDlg, MATERIAL *m, BOOL on);
void MaterialDlgEnablePhys(HWND hDlg, MATERIAL *m, BOOL on);
void MaterialWaves(MATERIAL *m);

// The functions of time of a material as the game has them (8 bytes).
typedef struct WAVE {
    BYTE style;                 // +0
    BYTE phase;                 // +1, 1/256
    short rate;                 // +2, 1/256
    short start;                // +4
    short end;                  // +6
} WAVE;
typedef struct COLORWAVE {
    BYTE style;                 // +0
    BYTE phase;                 // +1
    short rate;                 // +2
    DWORD start;                // +4, 0xRRGGBB
    DWORD end;                  // +8
} COLORWAVE;
typedef struct MATWAVES {
    WAVE u, v;                  // +0x00, +0x08
    WAVE u2, v2;                // +0x10, +0x18, of the second pass
    COLORWAVE rgb;              // +0x20
    WAVE alpha;                 // +0x2c
} MATWAVES;
extern MATWAVES g_MatWaves;                     // 0x4bf07c
void ComboFill(HWND hwnd, const NAMEVAL *t);           // 0x41ee10
void ComboFillDlg(HWND hDlg, int id, const NAMEVAL *t); // 0x41ee70
BOOL ComboSelect(HWND hwnd, int data);                  // 0x41ee90
void ComboSelectData(HWND hDlg, int id, int data);     // 0x41ef10
int ComboGetData(HWND hwnd);                            // 0x41efb0
int ComboGetDataDlg(HWND hDlg, int id);                 // 0x41efe0
BOOL ComboSelectFlags(HWND hDlg, int id, DWORD flags); // 0x41ef30

// An object of the model ("Objects (%i)").
typedef struct OEDVERT {
    VEC3 pos;                   // +0x00
    int bone0;                  // +0x0c, the objects the vertex is bound to
    int bone1;                  // +0x10
    int unknown14[2];
    float weight[4];            // +0x1c, of the bones (exp3di.cpp)
    int bound;                  // +0x2c, 1: in a bone box (BindVerts)
} OEDVERT;                      // 0x30 bytes

typedef struct OEDOBJECT {
    char name[32];              // +0x00
    DWORD flags;                // +0x20, 1: bound to the bone boxes
    int firstpoint;             // +0x24, the first normal in g_ExpPoints (exp3di.cpp)
    int parent;                 // +0x28, the parent object (from the attach point)
    char unknown2c[4];
    int nverts;                 // +0x30
    OEDVERT *verts;             // +0x34
    int nuvs;                   // +0x38
    float (*uvs)[2];            // +0x3c
    int npolys;                 // +0x40
    struct OEDPOLY *polys;      // +0x44
    int nuvs2;                  // +0x48
    DWORD (*uvs2)[3];           // +0x4c, the colours of the corners of the triangles
    int nparts;                 // +0x50, the parts of the object
} OEDOBJECT;                    // 0x54 bytes

// A triangle of an object.
typedef struct OEDPOLY {
    int mat;                    // +0x00, the material
    int asemat;                 // +0x04, of MODEL.asemats
    int selected;               // +0x08
    int v[3];                   // +0x0c, the vertices
    int v3;                     // +0x18, v[0] again
    int t[3];                   // +0x1c, the texture coordinates (uvs)
    int t3;                     // +0x28
    int edge[3];                // +0x2c, 1: the edge v[i]-v[i+1] is shown
    int edge3;                  // +0x38
    VEC3 normal;                // +0x3c
    VEC3 uaxis;                 // +0x48, the texture axes
    VEC3 vaxis;                 // +0x54
    int plane;                  // +0x60, of the part
    int treeid;                 // +0x64, the tree light of the triangle
    int tree;                   // +0x68, its index in MATERIAL.treeids
} OEDPOLY;                      // 0x6c bytes

// The texture frame of a triangle (the model functions): the u and v
// axes, the normal and the origin.
typedef struct FRAME4 {
    VEC3 x;  float xw;          // +0x00
    VEC3 y;  float yw;          // +0x10
    VEC3 z;  float zw;          // +0x20
    VEC3 o;  float w;           // +0x30, w 0: no frame
} FRAME4;
FRAME4 *PolyFrame(struct OEDOBJECT *o, int poly);       // 0x41fef0
void RotateFrame(FRAME4 *f, int yaw, int pitch);        // 0x41fa60

// An attachment point or a center point of the model.
typedef struct OEDPOINT {
    char name[32];              // +0x00
    VEC3 pos;                   // +0x20
    VEC3 axis[4];               // +0x2c, of a center point
} OEDPOINT;                     // 0x5c bytes

// An "up" point of the model ("UP", "UPL", "UPG", "UPS").
typedef struct OEDUP {
    char name[32];              // +0x00
    VEC3 pos;                   // +0x20
    int number;                 // +0x2c, "UPxnn"
    int kind;                   // +0x30, 'L', 'G', 'S' or other
    VEC3 axis[4];               // +0x34
} OEDUP;                        // 0x64 bytes

// A light of the model ("begin light").
typedef struct OEDLIGHT {
    char name[32];              // +0x00
    VEC3 pos;                   // +0x20
    float asecolor[3];          // +0x2c, of the .ase file
    float intens;               // +0x38
    float radius1;              // +0x3c, the inner and the outer sphere
    float radius2;              // +0x40
    RGBGEN color;               // +0x44, colorgen
    int number;                 // +0xa8, "LPnn"
} OEDLIGHT;                     // 0xac bytes

// The animation of a part (an object) of the model ("begin
// part_animation").
typedef struct PARTANIM {
    int rotatetype;             // +0x000, rotate_type
    int scaletype;              // +0x004, scale_type
    int transformas;            // +0x008, transform_as
    float yawrate;              // +0x00c
    float pitchrate;            // +0x010
    float rollrate;             // +0x014
    FUNCGEN yaw;                // +0x018
    FUNCGEN pitch;              // +0x06c
    FUNCGEN roll;               // +0x0c0
    int reverserotate;          // +0x114
    FUNCGEN scale;              // +0x118
    FUNCGEN scalex;             // +0x16c
    FUNCGEN scaley;             // +0x1c0
    FUNCGEN scalez;             // +0x214
} PARTANIM;                     // 0x268 bytes

// A part of the model (the third kind of layer).
typedef struct OEDPART {
    char name[32];              // +0x00
    DWORD flags;                // +0x20, 1: shown as "!name"
    int type;                   // +0x24, 0: none
    int object;                 // +0x28, the object of the part
    int opobject;               // +0x2c, of an "OP" part
    VEC3 center;                // +0x30
    float radius;               // +0x3c
    float radius2d;             // +0x40, in x and y
    float height;               // +0x44
    float hx, hy, hz;           // +0x48, the half sizes
    int unknown54;
    float xmin, xmax;           // +0x58
    float ymin, ymax;           // +0x60
    float zmin, zmax;           // +0x68
    int nverts;                 // +0x70
    OEDVERT *verts;             // +0x74
    int npolys;                 // +0x78
    struct OEDPOLY *polys;      // +0x7c
    struct {
        VEC3 n;
        float d;
    } planes[32];               // +0x80
    int nplanes;                // +0x280
} OEDPART;                      // 0x284 bytes

// A model of the editor (one of g_Models).
typedef struct MODEL {
    int version;                // +0x00, 3di_version
    char name[32];              // +0x04
    DWORD attributes;           // +0x24
    char renderfunc[32];        // +0x28, render_function
    float threshold;            // +0x48
    float xmin, xmax;           // +0x4c, the box of the vertices (exp3di.cpp)
    float ymin, ymax;           // +0x54
    float zmin, zmax;           // +0x5c
    float radius;               // +0x64, of the vertices
    float radius2d;             // +0x68, in x and y
    float height;               // +0x6c, zmax - zmin
    int nmats;                  // +0x70, num_materials
    MATERIAL mats[1000];        // +0x74
    int nobjects;               // +0x1e1794
    OEDOBJECT *objects;         // +0x1e1798
    int nattach;                // +0x1e179c, the attachment points
    OEDPOINT *attach;           // +0x1e17a0
    int ncenters;               // +0x1e17a4, the center points
    OEDPOINT *centers;          // +0x1e17a8
    int totalplanes;            // +0x1e17ac, the planes of all the parts
    int nparts;                 // +0x1e17b0
    OEDPART *parts;             // +0x1e17b4
    int nups;                   // +0x1e17b8
    OEDUP *ups;                 // +0x1e17bc
    int nlights;                // +0x1e17c0
    OEDLIGHT *lights;           // +0x1e17c4
    int nasemats;               // +0x1e17c8
    struct ASEMAT *asemats;     // +0x1e17cc, the materials of the .ase file
    int pmenable;               // +0x1e17d0, pm_enable
    int pmpolythresh;           // +0x1e17d4, pm_polythresh
    int fakeskinz;              // +0x1e17d8, fakeskin_z
    int polycollision;          // +0x1e17dc
    RGBGEN ambient;             // +0x1e17e0, ambientlight
    RGBGEN direct;              // +0x1e1844, directlight
    int partanimenable;         // +0x1e18a8, part_anim_enable
    PARTANIM partanims[64];     // +0x1e18ac
} MODEL;                        // 0x1eb2ac bytes
typedef char MODEL_SIZE_CHECK[sizeof(MODEL) == 0x1eb2ac ? 1 : -1];

// The state of the editor views at 0x14d57b0: one block (InitView, 0x433930,
// sets it through a pointer). The names below are its fields.
typedef struct OEDSTATE {
    DWORD flags;                // +0x000, the "Show:" flags (VF_*)
    float render14d57b4;        // +0x004
    float render14d57b8;        // +0x008
    float yaw;                  // +0x00c, of the perspective view
    float pitch;                // +0x010
    float render14d57c4;        // +0x014
    float render14d57c8;        // +0x018
    float zoom;                 // +0x01c
    float center[3];            // +0x020, the center of the views
    int lightvec[3];            // +0x02c, the direction of the light (a PLACE with the next three)
    int lightyaw;               // +0x038
    int lightpitch;             // +0x03c
    int lightroll;              // +0x040
    int viewmode;               // +0x044, VIEW_*
    int insertmode;             // +0x048
    int layermode;              // +0x04c, LAYER_*
    int renderstyle;            // +0x050, 3: the alpha
    int lightstyle;             // +0x054
    int shownormals;            // +0x058, also the grid
    int unknown5c;              // +0x05c
    int gridsize;               // +0x060
    int layervisible[3][100];   // +0x064
    int unknown514;             // +0x514
    int curmodel;               // +0x518
    int printing;               // +0x51c
    int rendermode;             // +0x520, 0: off, 1: the current model, 2: all
} OEDSTATE;
extern OEDSTATE g_Oed;                          // 0x14d57b0 (oedcad.cpp)
#define g_ViewFlags     (g_Oed.flags)
#define g_Render14d57b4 (g_Oed.render14d57b4)
#define g_Render14d57b8 (g_Oed.render14d57b8)
#define g_ViewYaw       (g_Oed.yaw)
#define g_ViewPitch     (g_Oed.pitch)
#define g_Render14d57c4 (g_Oed.render14d57c4)
#define g_Render14d57c8 (g_Oed.render14d57c8)
#define g_ViewZoom      (g_Oed.zoom)
#define g_Center        (g_Oed.center)
#define g_LightVec      (g_Oed.lightvec)
#define g_LightYaw      (g_Oed.lightyaw)
#define g_LightPitch    (g_Oed.lightpitch)
#define g_LightRoll     (g_Oed.lightroll)
#define g_ViewMode      (g_Oed.viewmode)
#define g_InsertMode    (g_Oed.insertmode)
#define g_LayerMode     (g_Oed.layermode)
#define g_RenderStyle   (g_Oed.renderstyle)
#define g_LightStyle    (g_Oed.lightstyle)
#define g_ShowNormals   (g_Oed.shownormals)
#define g_14d580c       (g_Oed.unknown5c)
#define g_GridSize      (g_Oed.gridsize)
#define g_LayerVisible  (g_Oed.layervisible)
#define g_CurModel      (g_Oed.curmodel)
#define g_Printing      (g_Oed.printing)
#define g_RenderMode    (g_Oed.rendermode)
extern MODEL g_Models[];                        // 0x14d5cd8
extern HWND g_hViewWnd;                         // 0x10fe2ec


// oedlayer.cpp
#define LAYER_OBJECTS   0
#define LAYER_MATERIALS 1
#define LAYER_PARTS     2
BOOL CALLBACK LayerDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

// oedmodeless.cpp
extern HINSTANCE g_hInstance;                   // 0x10fe1ac
extern HWND g_hFrameWnd;                        // 0x10fe1b4
void OpenDestroyDlg(void);
void OpenResultsDlg(void);
void OpenCtrlTestDlg(void);
BOOL CALLBACK NewMaterialsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK ModelInfoDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL SaveModelInfo(HWND hwnd, MODEL *m);        // 0x411290
extern HWND g_hCtrlTestDlg;                     // 0x10fe308
extern char g_CtrlRegPresets[][256];            // 0x4b3b08, "AUDIO_BEAT", ...
extern int g_CtrlRegCount;                      // 0x4bf298
extern char g_CtrlRegList[][256];               // 0x4c03a8, the names of the registers in use
void AddCtrlRegName(char *name);
BOOL CALLBACK CtrlTestDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);


// lod.cpp: the control registers of the models (OBJECT_DESTROY is 62).
extern int g_CtrlRegs[256];                     // 0x4df758
#define CR_OBJECT_DESTROY 62                    // 16.16: 62 the sequence, 63..67 the stages
extern "C" int FindCtrlReg(char *name);         // 0x416770 (lod.cpp)

// oedfile.cpp
extern char g_ExportDir[];                      // 0x10fec28
extern float g_Scale;                           // 0x10fe7e4, the scale of the .3da files
void OfnInit(HWND hwnd);
BOOL OfnOpen(HWND hwnd, char *file, char *title);
BOOL OfnSave(HWND hwnd, char *file, char *title);
BOOL OfnSaveNoPrompt(HWND hwnd, char *file, char *title);
void Ask3diDlg(HWND hwnd, char *name);
void Load3da(HWND hwnd, char *path, char *title, MODEL *m);
int Read3da(MODEL *m, char *file, float *scale);               // 0x425730
extern "C" void SetExtension(char *name, char *ext);            // 0x43fd50 (tokfile.cpp)
void LoadH3da(HWND hwnd, char *path, char *title);
void LoadAse(HWND hwnd, char *path, char *title, MODEL *m);

// A material of a .ase file (0xc8 bytes); [0] of the first pass, [1] of
// the second.
typedef struct ASEMAT {
    char unknown00[4];
    char name[32];              // +0x04
    char bitmap[32];            // +0x24
    char subname[32];           // +0x44, the material of the second pass
    char alpha[2][32];          // +0x64, the alpha bitmaps
    float uoffset[2];           // +0xa4
    float voffset[2];           // +0xac
    float utiling[2];           // +0xb4
    float vtiling[2];           // +0xbc
    DWORD render;               // +0xc4
} ASEMAT;

// A face of a .ase file.
typedef struct ASEFACE {
    char unknown00[4];
    int mat;                    // +0x04, of MODEL.asemats
} ASEFACE;

// A face of an object of a .ase or .asc file.
typedef struct ASEOBJFACE {
    int mtlid;                  // +0x00, *MESH_MTLID: the submaterial
    int mat;                    // +0x04, the index in ASESCENE.mats
    DWORD smooth;               // +0x08, the smoothing groups
    int v[4];                   // +0x0c, the vertices (v[3] = v[0])
    BYTE edge[4];               // +0x1c, AB, BC, CA, AB
    int t[4];                   // +0x20, the texture vertices
    int c[3];                   // +0x30, the colour vertices
    int unknown3c;
    int plane;                  // +0x40, of the part (AseToModel)
} ASEOBJFACE;                   // 0x44 bytes

// The bones of a vertex of a .ase file (*MESH_WEIGHTSVERTEX).
typedef struct ASEWEIGHT {
    int bone[4];                // +0x00, -1: none
    float weight[4];            // +0x10
} ASEWEIGHT;                    // 0x20 bytes

// An object of a .ase or .asc file.
typedef struct ASEOBJ {
    char name[0x40];            // +0x00
    int bone;                   // +0x40, *NODE_BONENUMBER (-1: none)
    int matref;                 // +0x44, *MATERIAL_REF
    int trimesh;                // +0x48
    int unknown4c;
    char parent[0x40];          // +0x50, *NODE_PARENT
    int nverts;                 // +0x90
    VEC3 *verts;                // +0x94
    int nweights;               // +0x98
    ASEWEIGHT *weights;         // +0x9c
    int ntverts;                // +0xa0
    VEC3 *tverts;               // +0xa4
    int nfaces;                 // +0xa8
    ASEOBJFACE *faces;          // +0xac
    int ncverts;                // +0xb0
    DWORD *cverts;              // +0xb4, 0xRRGGBB
    int ncvfaces;               // +0xb8
    VEC3 tm1;                   // +0xbc, *TM_ROW1 (negated)
    VEC3 tm0;                   // +0xc8, *TM_ROW0
    VEC3 tm2;                   // +0xd4, *TM_ROW2
    VEC3 tm3;                   // +0xe0, *TM_ROW3
    DWORD flags;                // +0xec, 1: *MESH_WEIGHTS
} ASEOBJ;                       // 0xf0 bytes

// A light of a .ase file (*LIGHTOBJECT).
typedef struct ASELIGHT {
    char name[0x40];            // +0x00
    VEC3 pos;                   // +0x40, *TM_POS
    float color[3];             // +0x4c, *LIGHT_COLOR
    float intens;               // +0x58
    float attnstart;            // +0x5c
    float attnend;              // +0x60
} ASELIGHT;                     // 0x64 bytes

// A material (or a submaterial) of a .ase file.
typedef struct ASEMTL {
    DWORD mapflags;             // +0x00, 2: a bitmap of a *MAP_SUBNO
    char name[0x20];            // +0x04
    char bitmap[2][0x20];       // +0x24, *MAP_DIFFUSE
    char opacity[2][0x20];      // +0x64, *MAP_OPACITY
    float uoffset[2];           // +0xa4
    float voffset[2];           // +0xac
    float utiling[2];           // +0xb4
    float vtiling[2];           // +0xbc
    DWORD flags;                // +0xc4, 1: *MATERIAL_TWOSIDED
    int used;                   // +0xc8, a face uses it
} ASEMTL;                       // 0xcc bytes

// A scene read from a .ase or .asc file.
typedef struct ASESCENE {
    char name[64];              // +0x00, the file without its extension
    int nobjects;               // +0x40
    int nlights;                // +0x44
    int nmats;                  // +0x48
    DWORD unknown4c;            // +0x4c, 1: read from a .ase file
    ASEOBJ *objects;            // +0x50
    ASELIGHT *lights;           // +0x54
    ASEMTL *mats;               // +0x58
    DWORD flags;                // +0x5c, the flags of the objects
} ASESCENE;                     // 0x60 bytes
void AseInit(ASESCENE *s);                                      // 0x427a40
void AseFree(ASESCENE *s);                                      // 0x427a50
int ReadAsc(ASESCENE *s, char *file);                           // 0x428640
int ReadAse(ASESCENE *s, char *file);                           // 0x42a910
void ModelClear(MODEL *m);                                      // 0x420180
void AseToModel(MODEL *m, ASESCENE *s, float scale);            // 0x422600
void ModelFixup(MODEL *m);                                      // 0x420980
BOOL Export3di(char *file, MODEL *h, MODEL *m, MODEL *l, MODEL *t, int flags); // 0x4488f0
int Write3da(MODEL *m, char *file, float scale);                // 0x421120
void AddRecentFile(char *file, int type);                       // 0x433260

// oeddestroy.cpp
extern HWND g_hDestroyDlg;                      // 0x10fe304
extern HWND g_hResultsDlg;                      // 0x10fe300
BOOL CALLBACK DestroyDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK ResultsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
void ResultsReset(void);
void ResultsAdd(const char *s);
void ResultsClose(void);

// oedreg.cpp: a "register" is a control of a dialog that shows a value of
// the model; the user can select it (Ctrl+click) and copy and paste the
// value (the right button).
typedef struct REGCTRL {
    int id;                     // +0x00, the id of the control
    HWND hwnd;                  // +0x04
    HWND parent;                // +0x08
    WNDPROC oldproc;            // +0x0c
    RECT client;                // +0x10
    RECT frame;                 // +0x20
    int selected;               // +0x30
    void *data;                 // +0x34, the value
    int size;                   // +0x38
    int type;                   // +0x3c
    void *saved;                // +0x40, the value before the last change
} REGCTRL;

#define MAX_REGS 64             // (0x4c03a8 follows)
extern int g_RegCount;                          // 0x4bf294
extern REGCTRL g_Regs[MAX_REGS];                // 0x4bf2a8
extern HMENU g_hRegMenu;                        // 0x10fe318
void RegFreeAll(void);
int RegCountSelected(void);
REGCTRL *RegFind(int id);
void RegSet(REGCTRL *r, void *data, int size, int type);
void RegSaveSelected(void);
void RegRestoreSelected(void);
void RegCopy(REGCTRL *r);
void RegPaste(REGCTRL *r);
void RegMenu(HWND hwnd, int x, int y, int one, REGCTRL *r);
void RegPaint(REGCTRL *r);
LRESULT CALLBACK RegWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
REGCTRL *RegAdd(HWND hDlg, int id, void *data, int size);     // 0x407dd0

#define ID_REG_COPY         40069       // the "SelectionsMenu" (menu 111)
#define ID_REG_PASTE        40070
#define ID_REG_COPY_SEL     40071
#define ID_REG_PASTE_SEL    40072
#define WM_REG_PASTED       (WM_USER + 0x20)

// oeddlg.cpp
BOOL CALLBACK GetCenterDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK MemoryStackDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK StatusDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

#endif
