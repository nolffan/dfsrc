// game.h -- the game loop, the mission load, the score and the other
// files of package P7 (docs/DFBHD.md): the structures that these files
// share. Only the fields that the code uses are named; the others keep
// their offsets.

#ifndef GAME_H
#define GAME_H

#include "dfint.h"
#include <string.h>
#include "object.h"
#include "gcolor.h"

// A user point of a model (MODEL+0xb4, 0x30 bytes; model.h's USERPOINT
// with its fields).
struct MODELPOINT {
    VECTOR pos;                                 // +0x00
    VECTOR dir;                                 // +0x0c
    char unknown18[0x20 - 0x18];
    char name[0x30 - 0x20];                     // +0x20
};

// The matrix of an object (OBJECT+0x88).
#define OBJMATRIX(obj) ((MATRIX *)((char *)(obj) + 0x88))

// A field of an object or of an object definition that object.h does not
// name yet.
#define OBJFIELD(obj, offset) (*(int *)((char *)(obj) + (offset)))
#define DEFFIELD(def, offset) (*(int *)((char *)(def) + (offset)))

// The definitions of the objects are 0x7b8 bytes (g_ObjDefs, 0x87a7c8);
// object.h's OBJDEF names only the first 0x798.
#define OBJDEFSIZE 0x7b8
#define OBJDEFAT(i) ((OBJDEF *)((char *)g_ObjDefs + (i) * OBJDEFSIZE))

// A font of the game (0x0c bytes; g_GameFonts, 0x95b9b0).
#include "gamefont.h"

// A picture that is loaded from a file (0x2c bytes).
struct IMAGE {
    char unknown00[0x20];
    short width;                                // +0x20
    short height;                               // +0x22
    char unknown24[0x28 - 0x24];
    void *data;                                 // +0x28
};

// A view of the world to render (0x40 bytes).
struct CAMERA {
    int unknown00;
    int pos[3];                                 // +0x04
    int yaw;                                    // +0x10
    int pitch;                                  // +0x14
    int roll;                                   // +0x18
    int width;                                  // +0x1c
    int height;                                 // +0x20
    int left;                                   // +0x24
    int top;                                    // +0x28
    int right;                                  // +0x2c
    int bottom;                                 // +0x30
    int unknown34[2];
    int fov;                                    // +0x3c, 16.16 degrees
};

// The view that the menus and the HUD draw in (g_Viewport, 0x9f72c0).
// ResetViewClip and SetViewClip (vshaders.cpp) write the clip.
// DrawWorldView (shaders.cpp) copies the 0x18 bytes.
struct VIEWPORT {
    int width;                                  // +0x00
    int height;                                 // +0x04
    int clip[4];                                // +0x08, x0 y0 x1 y1
};

// A color of the graphics library (0x00rrggbb), given by value: GLib2's
// GColor (gcolor.h).
typedef GColor GCOLOR;

// A block of tagged data (a tag, a size, the data; mutex.cpp's methods).
#include "databuf.h"
// The data buffer of 0x4467e0..0x446c00 (databuf.cpp).
typedef CDataBuf DATABLOCK;

// An entry of a list of names and ids; the last entry has no name.
struct IDNAME {
    int id;
    char *name;
};

// An entry of a SORTLIST (0x10 bytes).
struct SORTENTRY {
    int key;
    DFINT a, b, c;
};

// A list of entries that is sorted by their keys (sortlist.cpp); the
// entries follow the header in the same block.
struct SORTLIST {
    int max;                                    // +0x00
    SORTENTRY *entries;                         // +0x04
    int count;                                  // +0x08

    SORTENTRY *Add(int key, DFINT a, DFINT b, int c);
    void Clear(void);
    void Sort(void);
    void SortDown(void);
};

// A field of an object that object.h does not name yet, as an unsigned
// short or as a pointer.
#define OBJWORD(obj, offset) (*(unsigned short *)((char *)(obj) + (offset)))
#define OBJSHORT(obj, offset) (*(short *)((char *)(obj) + (offset)))
#define OBJCHAR(obj, offset) (*(char *)((char *)(obj) + (offset)))
#define OBJPTR(obj, offset) (*(OBJECT **)((char *)(obj) + (offset)))

// A search for targets around an object (scan.cpp; 0x30 bytes).
struct SCAN {
    PLACE *place;                               // +0x00, the eye
    OBJECT *self;                               // +0x04
    int flags;                                  // +0x08, SCAN_*
    int kind;                                   // +0x0c, how the targets are ranked
    int range2;                                 // +0x10, the ranges of the flags 2, 1, 0x10
    int range1;                                 // +0x14
    int range10;                                // +0x18
    unsigned int fov4;                          // +0x1c, the angles of the flags 4, 2, 1
    unsigned int fov2;                          // +0x20
    unsigned int fov1;                          // +0x24
    short side;                                 // +0x28
    short unknown2a;
    int found;                                  // +0x2c, the number of targets found
};

#define SCAN_1          0x0001
#define SCAN_2          0x0002
#define SCAN_4          0x0004
#define SCAN_ALL        0x0008  // every side
#define SCAN_10         0x0010
#define SCAN_OBJECTS    0x0020  // g_Objects
#define SCAN_OBJECTSB   0x0040  // g_ObjectsB
#define SCAN_OBJECTS2   0x0080  // g_Objects2
#define SCAN_100        0x0100
#define SCAN_ITEMS      0x0200  // the 0x18-byte entries of 0x96ed70
#define SCAN_NOTGOAL    0x0400
#define SCAN_NOSIGHT    0x8000  // no line of sight test

// Where a point is from an eye (0x18 bytes): the local position and the
// angles to it.
struct BEARING {
    int x;                                      // +0x00
    int y;                                      // +0x04
    int range;                                  // +0x08
    int yaw;                                    // +0x0c
    int pitch;                                  // +0x10
    int unknown14;
};

// A line through the objects (0x70 bytes; client.h's RAY with all its
// fields).
struct HITRAY {
    VECTOR start;                               // +0x00
    VECTOR end;                                 // +0x0c
    VECTOR dir;                                 // +0x18
    int len;                                    // +0x24
    VECTOR min;                                 // +0x28
    VECTOR max;                                 // +0x34
    int unknown40;                              // +0x40
    OBJECT *from;                               // +0x44
    OBJECT *to;                                 // +0x48
    OBJECT *fromholder;                         // +0x4c
    OBJECT *toholder;                           // +0x50
    int unknown54;                              // +0x54
    int unknown58;                              // +0x58
    int hit;                                    // +0x5c
    int t;                                      // +0x60, where the line is blocked
    int index;                                  // +0x64, the object that blocks it
    int unknown68;                              // +0x68
    int unknown6c;                              // +0x6c
};

// The longer line of 0x48f1f0 and 0x48f6c0 (0x84 bytes): HITRAY with
// 0x14 more bytes after +0x58.
struct HITRAY2 {
    VECTOR start;                               // +0x00
    VECTOR end;                                 // +0x0c
    VECTOR dir;                                 // +0x18
    int len;                                    // +0x24
    int unknown28;                              // +0x28, the ammunition
    VECTOR min;                                 // +0x2c
    VECTOR max;                                 // +0x38
    OBJECT *from;                               // +0x44
    OBJECT *to;                                 // +0x48
    OBJECT *fromholder;                         // +0x4c
    OBJECT *toholder;                           // +0x50
    int unknown54;                              // +0x54
    int unknown58;                              // +0x58
    int unknown5c[5];                           // +0x5c
    int hit;                                    // +0x70
    int t;                                      // +0x74
    int index;                                  // +0x78
    int unknown7c;                              // +0x7c
    int unknown80;                              // +0x80
};

// An entry of the first list of a CLINKS (0x0c bytes).
struct LINK {
    DFINT a;
    int b;
    int value;
};

// An entry of the second list of a CLINKS (0x14 bytes).
struct LINK2 {
    DFINT key;                                    // +0x00
    int b;                                      // +0x04
    unsigned int count;                         // +0x08
    unsigned int limit;                         // +0x0c
    int unknown10;
};

// Two lists that grow (links.cpp; 0x20 bytes).
struct CLINKS {
    int grow;                                   // +0x00, 64
    int max;                                    // +0x04
    LINK *links;                                // +0x08
    int count;                                  // +0x0c
    int grow2;                                  // +0x10, 8
    int max2;                                   // +0x14
    LINK2 *links2;                              // +0x18
    int count2;                                 // +0x1c

    CLINKS();
    ~CLINKS();
    void Free(void);
    int Resize(int n);
    LINK *Add(DFINT a, int b, DFINT c);
    int Resize2(int n);
    LINK *Find(DFINT a, int b)
    {
        LINK *link;
        int i;

        link = links;
        for (i = count; i > 0; i--, link++)
            if (link->a == a && link->b == b)
                return link;
        return 0;
    }
    // The entry of a with another value than b.
    LINK *FindOther(DFINT a, int b)
    {
        LINK *link;
        int i;

        link = links;
        for (i = count; i > 0; i--, link++)
            if (link->a == a && link->b != b)
                return link;
        return 0;
    }
    // Takes the entry i out of the first list (the bytes after it move;
    // retail moves one entry more than there is).
    void RemoveAt(int i)
    {
        char *d;
        char *s;
        int n;

        if (i < count) {
            d = (char *)&links[i];
            s = (char *)&links[i + 1];
            for (n = (count - i) * sizeof(LINK); n > 0; n--)
                *d++ = *s++;
        }
        count--;
    }
    // Takes the entries of a out of the first list.
    void Remove(DFINT a)
    {
        LINK *link;
        int i;

        link = links;
        i = 0;
        while (i < count) {
            if (link->a == a)
                RemoveAt(i);
            else {
                link++;
                i++;
            }
        }
    }
    // The entry of a in the second list.
    LINK2 *Find2(DFINT a)
    {
        LINK2 *link;
        int i;

        link = links2;
        for (i = count2; i > 0; i--, link++)
            if (link->key == a)
                return link;
        return 0;
    }
    // Takes the entry i out of the second list.
    void RemoveAt2(int i)
    {
        char *d;
        char *s;
        int n;

        if (i < count2) {
            d = (char *)&links2[i];
            s = (char *)&links2[i + 1];
            for (n = (count2 - i) * sizeof(LINK2); n > 0; n--)
                *d++ = *s++;
        }
        count2--;
    }
    // Takes the entries of a out of the second list.
    void Remove2(DFINT a)
    {
        LINK2 *link;
        int i;

        link = links2;
        i = 0;
        while (i < count2) {
            if (link->key == a)
                RemoveAt2(i);
            else {
                link++;
                i++;
            }
        }
    }
    // A new entry of the second list (it grows by grow, not grow2).
    LINK2 *Add2(DFINT a, int b, unsigned int limit, int value)
    {
        LINK2 *link;

        if (count2 == max2 && Resize2(max2 + grow) < 0)
            return 0;
        link = &links2[count2++];
        memset(link, 0, sizeof(LINK2));
        link->limit = limit;
        link->key = a;
        link->b = b;
        link->count = 0;
        link->unknown10 = value;
        return link;
    }
    void Update(void);
    void Reset(void)
    {
        Resize(0);
        Resize2(0);
        memset(this, 0, sizeof(*this));
        max = 0;
        links = 0;
        count = 0;
        max2 = 0;
        links2 = 0;
        count2 = 0;
        grow = 64;
        grow2 = 8;
    }
};

// A symbol of the map file of the program (sysinfo.cpp; 0x110 bytes).
struct MAPSYMBOL {
    char name[256];                             // +0x000
    char *addr;                                 // +0x100
    int size;                                   // +0x104
    int unknown108[2];
};

// What the video test found of a video card (VIDEOCARD+0xa4, 0x84
// bytes).
struct VIDEOCAPS {
    char unknown00[0x14];
    unsigned int textures;                      // +0x14, the texture stages
    char unknown18[0x30 - 0x18];
    int win2k;                                  // +0x30
    char unknown34[0x40 - 0x34];
    int directx8;                               // +0x40
    int whql;                                   // +0x44
    int tnl;                                    // +0x48
    int vshaders;                               // +0x4c
    int pshaders;                               // +0x50
    char unknown54[0x84 - 0x54];
};

// A video card that the video test knows (sysinfo.cpp, vidtest.cpp;
// 0x128 bytes, 0xa04998).
// The video card that the player chose (0xa341d0, in the options of the
// menus): its name and its driver.
struct VIDEOSEL {
    char name[0x20];                            // +0x00
    char driver[0x24];                          // +0x20
};

// The fields of the options (OPTIONS, menu.h; g_Options 0xa341b8,
// menus.cpp) that the files of this header use.
struct OPTIONS;
extern OPTIONS g_Options;                                    // 0xa341b8 (menus.cpp)
#define g_VideoSel (*(VIDEOSEL *)((char *)&g_Options + 0x18))   // 0xa341d0, hw3d_name and hw3d_guid
#define g_MpAttrib (*(int *)((char *)&g_Options + 0x1d8))       // 0xa34390, mpattrib
#define g_ServerGamePort (*(int *)((char *)&g_Options + 0x388)) // 0xa34540, mp_ServerGamePort

struct VIDEOCARD {
    char name[0x80];                            // +0x00
    char driver[0xa4 - 0x80];                   // +0x80
    VIDEOCAPS caps;                             // +0xa4
};


// The functions and globals of other files that the projectiles, the
// artillery and the land mines use (projectile.cpp, arty.cpp, marker.cpp).
extern "C" {
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void RotateMatrix(MATRIX *m, int yaw, int pitch, int roll);   // 0x55fe00
void IdentityMatrix(MATRIX *m);                              // 0x55e960
void InvertMatrix(MATRIX *m, MATRIX *out);                   // 0x55ee80
void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out);       // 0x560240
int GroundHeight(int x, int y);                              // 0x5409a0
void PlaceMatrixEx(MATRIX *m, PLACE *place, int scale);      // 0x55f260
void FinishObject(OBJECT *obj);                              // 0x4a8230
USERPOINT *FindUserPoint(MODEL *model, char *name);          // 0x518ab0
struct WEAPONDEF *WeaponDef(int i);                          // 0x4cab90 (weapon.cpp)
int FindWeaponIndex(char *name);                             // 0x4cacb0 (weapon.cpp)
extern "C++" void PartPointMatrix(MATRIX *out, MATRIX *m, OBJECT *obj, struct PARTPOINT *pt, struct GMODELINST *inst); // 0x4ebfe0 (dxt.cpp)
void FixInterp(int *out, int x, int x0, int x1, int y0, int y1); // 0x4be950 (dbf.cpp)
}
extern int g_Frame;                                          // 0x9f374c
extern int g_Multiplayer;                                    // 0x9f2188
extern OBJECT *g_ObjectsB;                                   // 0x715904
extern int g_NumObjectsB;                                    // 0x70dddc
extern int g_IsHost;                                         // 0x9f2190

// The matrix of an object from its place (and its scale), unless the
// flag 0x80000 keeps the matrix that it has.
inline void UpdateObjMatrix(OBJECT *obj)
{
    if (obj->flags & 0x80000)
        return;
    if (obj->unknown12c)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(OBJMATRIX(obj), &obj->place);
}

// A short field of an object definition that object.h does not name yet.
#define DEFSHORT(def, offset) (*(short *)((char *)(def) + (offset)))

#endif
