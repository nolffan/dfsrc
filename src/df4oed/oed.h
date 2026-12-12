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
    char unknownd0[0xe0 - 0xd0];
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
    char unknown28c[0x2b0 - 0x28c];
    int treelights;             // +0x2b0, shown as "Magic Tree Light (%ld)"
    char unknown2b4[0x7b4 - 0x2b4];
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
    char unknown14[0x2c - 0x14];
    int bound;                  // +0x2c, 1: in a bone box (BindVerts)
} OEDVERT;                      // 0x30 bytes

typedef struct OEDOBJECT {
    char name[32];              // +0x00
    DWORD flags;                // +0x20, 1: bound to the bone boxes
    char unknown24[4];
    int parent;                 // +0x28, the parent object (from the attach point)
    char unknown2c[4];
    int nverts;                 // +0x30
    OEDVERT *verts;             // +0x34
    int nuvs;                   // +0x38
    float (*uvs)[2];            // +0x3c
    int npolys;                 // +0x40
    struct OEDPOLY *polys;      // +0x44
    int nuvs2;                  // +0x48
    float (*uvs2)[2];           // +0x4c, of the second pass
    char unknown50[4];
} OEDOBJECT;                    // 0x54 bytes

// A triangle of an object.
typedef struct OEDPOLY {
    int mat;                    // +0x00, the material
    char unknown04[4];
    int selected;               // +0x08
    int v[3];                   // +0x0c, the vertices
    char unknown18[4];
    int t[3];                   // +0x1c, the texture coordinates (uvs)
    char unknown28[4];
    int edge[3];                // +0x2c, 1: the edge v[i]-v[i+1] is shown
    char unknown38[4];
    VEC3 normal;                // +0x3c
    VEC3 uaxis;                 // +0x48, the texture axes
    VEC3 vaxis;                 // +0x54
    char unknown60[0x6c - 0x60];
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
    VEC3 axis[3];               // +0x2c, of a center point
    char unknown50[0x5c - 0x50];
} OEDPOINT;                     // 0x5c bytes

// An "up" point of the model ("UP", "UPL", "UPG", "UPS").
typedef struct OEDUP {
    char name[32];              // +0x00
    VEC3 pos;                   // +0x20
    char unknown2c[4];
    int kind;                   // +0x30, 'L', 'G', 'S' or other
    VEC3 axis[3];               // +0x34
    char unknown58[0x64 - 0x58];
} OEDUP;                        // 0x64 bytes

// A light of the model ("begin light").
typedef struct OEDLIGHT {
    char name[32];              // +0x00
    VEC3 pos;                   // +0x20
    char unknown2c[0x3c - 0x2c];
    float radius1;              // +0x3c, the inner and the outer sphere
    float radius2;              // +0x40
    RGBGEN color;               // +0x44, colorgen
    char unknowna8[0xac - 0xa8];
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
    char unknown2c[0x74 - 0x2c];
    OEDVERT *verts;             // +0x74
    int npolys;                 // +0x78
    struct OEDPOLY *polys;      // +0x7c
    char unknown80[0x284 - 0x80];
} OEDPART;                      // 0x284 bytes

// A model of the editor (one of g_Models).
typedef struct MODEL {
    int version;                // +0x00, 3di_version
    char name[32];              // +0x04
    DWORD attributes;           // +0x24
    char renderfunc[32];        // +0x28, render_function
    float threshold;            // +0x48
    char unknown4c[0x70 - 0x4c];
    int nmats;                  // +0x70, num_materials
    MATERIAL mats[1000];        // +0x74
    int nobjects;               // +0x1e1794
    OEDOBJECT *objects;         // +0x1e1798
    int nattach;                // +0x1e179c, the attachment points
    OEDPOINT *attach;           // +0x1e17a0
    int ncenters;               // +0x1e17a4, the center points
    OEDPOINT *centers;          // +0x1e17a8
    char unknown1e17ac[4];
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

extern int g_CurModel;                          // 0x14d5cc8
extern MODEL g_Models[];                        // 0x14d5cd8
extern HWND g_hViewWnd;                         // 0x10fe2ec


// oedlayer.cpp
#define LAYER_OBJECTS   0
#define LAYER_MATERIALS 1
#define LAYER_PARTS     2
extern int g_LayerMode;                         // 0x14d57fc
extern int g_LayerVisible[3][100];              // 0x14d5814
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
int FindCtrlReg(char *name);                    // 0x416770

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
void ChangeExt(char *file, char *ext);                          // 0x43fd50
void LoadH3da(HWND hwnd, char *path, char *title);
void LoadAse(HWND hwnd, char *path, char *title, MODEL *m);

// A material of a .ase file (0xc8 bytes); [0] of the first pass, [1] of
// the second.
typedef struct ASEMAT {
    char unknown00[4];
    char name[64];              // +0x04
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
    char unknown00[8];
    DWORD smooth;               // +0x08, the smoothing groups
    int v[4];                   // +0x0c, the vertices (v[3] = v[0])
    BYTE edge[4];               // +0x1c, AB, BC, CA, AB
    int t[4];                   // +0x20, the texture vertices
    char unknown30[0x44 - 0x30];
} ASEOBJFACE;                   // 0x44 bytes

// An object of a .ase or .asc file.
typedef struct ASEOBJ {
    char name[0x48];            // +0x00
    int trimesh;                // +0x48
    char unknown4c[0x90 - 0x4c];
    int nverts;                 // +0x90
    VEC3 *verts;                // +0x94
    char unknown98[0xa0 - 0x98];
    int ntverts;                // +0xa0
    VEC3 *tverts;               // +0xa4
    int nfaces;                 // +0xa8
    ASEOBJFACE *faces;          // +0xac
    char unknownb0[0xec - 0xb0];
    DWORD flags;                // +0xec
} ASEOBJ;                       // 0xf0 bytes

// A material of a .ase file as it is read (0x64 bytes).
typedef struct ASEMATDEF {
    char unknown00[0x64];
} ASEMATDEF;

// A scene read from a .ase or .asc file.
typedef struct ASESCENE {
    char name[64];              // +0x00, the file without its extension
    int nobjects;               // +0x40
    char unknown44[0x50 - 0x44];
    ASEOBJ *objects;            // +0x50
    void *mats;                 // +0x54
    void *unknown58;            // +0x58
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
extern float g_Center[3];                       // 0x14d57d0
BOOL CALLBACK GetCenterDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK MemoryStackDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK StatusDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

#endif
