// dxt.cpp -- the transforms of the user points of a model, the DXT
// textures, and the pictures in memory: TGA and PCX files (PICTURE,
// render1.h; IMAGEFILE, nlib.h). Reconstructed for dfsrc from dfbhd.exe
// (0x4ebea0..0x4ed580). The name of the file is ours.

#include <string.h>
#include "render1.h"
#include "vecmath.h"

// The C library (nlib.h; it does not go with glib.h).
extern "C" {
void *fmem_Alloc(int size, int unused1, int unused2);       // 0x5638f0
void *fmem_Free(void *p);                                    // 0x563a20
int file_CloseEx(void);                                      // 0x5641e0
int file_ExistsEx(char *name);                               // 0x564200
int file_OpenEx(char *name);                                 // 0x564380
int file_ReadEx(void *buf, int size);                        // 0x564610
int file_FileSizeEx(char *name);                             // 0x5646d0
}

// The initialisers 0x4ebea0 and 0x4ebeb0 are only `ret`: two globals of
// classes with empty constructors (not known yet).
struct DXTUNKNOWN {
    int unknown00;
    DXTUNKNOWN() {}
};
DXTUNKNOWN g_DxtUnknown1;                                    // (0x4ebea0)
DXTUNKNOWN g_DxtUnknown2;                                    // (0x4ebeb0)

// 0x4ec3c0
void FreePicture(PICTURE *pic)
{
    if (pic->data)
        fmem_Free(pic->data);
    memset(pic, 0, sizeof(*pic));
}

// 0x4ec3f0
void FreeImage(IMAGEFILE *img)
{
    if (img->data)
        fmem_Free(img->data);
    memset(img, 0, sizeof(*img));
}

// 0x4ec420: a picture of 32-bit pixels, cleared.
void AllocPicture(PICTURE *pic, int width, int height)
{
    if (pic->data) {
        fmem_Free(pic->data);
        pic->data = 0;
    }
    memset(pic, 0, sizeof(*pic));
    pic->size = width * height;
    pic->data = fmem_Alloc(pic->size * 4, 0x20, 0);
    pic->height = height;
    pic->width = width;
    memset(pic->data, 0, pic->size * 4);
}

// 0x4ecc20: the whole file in memory. 1: there is no file; 2: no memory.
int LoadPictureFile(PICTURE *pic, char *name)
{
    int size;
    void *data;

    if (!file_ExistsEx(name))
        return 1;
    file_OpenEx(name);
    size = file_FileSizeEx(name);
    data = fmem_Alloc(size, 0x20, 0);
    if (!data)
        return 2;
    file_OpenEx(name);
    file_ReadEx(data, size);
    file_CloseEx();
    pic->data = data;
    pic->size = size;
    return 0;
}

// 0x4ed540
void InitPicture(PICTURE *pic)
{
    memset(pic, 0, sizeof(*pic));
}

// 0x4ed560
void InitImage(IMAGEFILE *img)
{
    memset(img, 0, sizeof(*img));
}

// What has a light of its own (an object): the light + 1, 0 if none.
struct LIGHTOWNER {
    char unknown000[0x158];
    unsigned short light;                       // +0x158
};

extern "C" {
int AddLight(VECTOR *pos, int radius, GColor color, int mode, int time); // 0x50ca40 (lights.cpp, P10)
void SetLightIntensity(int id, float v);                     // 0x50cbf0
void SetLightFade(int id, int mode, int time);               // 0x50ccb0
void SetLightOwner(int id, LIGHTOWNER *owner, int owner2);   // 0x50ccf0
void MoveLight(int id, VECTOR *pos);                         // 0x50cd30
}

// 0x4ec330: the light of a shot (action.cpp and weapon.cpp call it
// ShakeCamera).
void MuzzleLight(LIGHTOWNER *obj, VECTOR *pos)
{
    if (!obj->light)
        obj->light = AddLight(pos, 0x18000, GColor(0xffe0a0), 3, -1);
    SetLightFade(obj->light, 4, 5);
    SetLightOwner(obj->light, obj, 0);
    MoveLight(obj->light, pos);
    SetLightIntensity(obj->light, 1.0f);
}
