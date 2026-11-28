// bonefile.cpp -- the bones files of the models: read in one block, whose
// offsets become pointers.
// Reconstructed for dfsrc from dfbhd.exe (0x416fb0..0x4170f0); the
// eleventh object of the link. The file name is in its messages
// ("bonefile.cpp line: 81").

#include <stdio.h>
#include <string.h>
#include "object.h"

// A bone (100 bytes).
struct BONE {
    char name[0x28];                            // +0x00, upper-cased when loaded
    void *unknown28;                            // +0x28
    struct BONE *parent;                        // +0x2c
    char unknown30[100 - 0x30];
};

struct BONELINK {                               // 0x0c bytes
    int unknown00;
    void *unknown04;                            // +0x04
    void *unknown08;                            // +0x08
};

struct BONEPAIR {                               // 8 bytes
    int unknown00;
    void *unknown04;                            // +0x04
};

// The header of a bones file (the file is one block).
struct BONEFILE {
    char unknown00[0x14];
    unsigned int numbones;                      // +0x14
    BONE *bones;                                // +0x18
    BONELINK *links;                            // +0x1c, one for each bone
    BONEPAIR *pairs;                            // +0x20
    unsigned int numpairs;                      // +0x24
    char unknown28[0x40 - 0x28];
    void *unknown40;                            // +0x40
    char unknown44[0x4c - 0x44];
    void *unknown4c;                            // +0x4c
};

extern "C" {
void Error(char *message);                                   // 0x4c5ee0
void *fmem_AllocAlign(int size, int unused1, int unused2, char *name, int align); // 0x563930
int file_ExistsEx(char *name);                                // 0x564200
int file_FileSizeEx(char *name);                              // 0x5646d0
int file_RawLoadBlockEx(char *name, void *buf, int offset, int size); // 0x564d60
BONEFILE *LoadBonesFile(char *name);
}

// The offset p in the block f becomes a pointer.
#define FIXUP(p, f, T) ((p) = (T)((char *)(p) + (int)(f)))

// 0x416fb0
BONEFILE *LoadBonesFile(char *name)
{
    char buf[256];
    unsigned int size;
    BONEFILE *f;
    BONE *b;
    BONELINK *l;
    BONEPAIR *p;
    unsigned int i;

    if (!file_ExistsEx(name)) {
        sprintf(buf, "bonefile_LoadBonesFile: Couldn't find %s", name);
        Error(buf);
        return 0;
    }
    size = file_FileSizeEx(name);
    if (size > 500000)
        return 0;
    f = (BONEFILE *)fmem_AllocAlign(size, 0x10, 0, "bonefile.cpp line: 81", 0xb001);
    file_RawLoadBlockEx(name, f, 0, size);
    FIXUP(f->bones, f, BONE *);
    FIXUP(f->links, f, BONELINK *);
    FIXUP(f->pairs, f, BONEPAIR *);
    FIXUP(f->unknown40, f, void *);
    FIXUP(f->unknown4c, f, void *);
    for (i = 0, b = f->bones; i < f->numbones; i++, b++) {
        _strupr(b->name);
        if (b->parent)
            FIXUP(b->parent, f, BONE *);
        if (b->unknown28)
            FIXUP(b->unknown28, f, void *);
    }
    f->bones[0].parent = 0;
    for (i = 0, l = f->links; i < f->numbones; i++, l++) {
        FIXUP(l->unknown04, f, void *);
        FIXUP(l->unknown08, f, void *);
    }
    for (i = 0, p = f->pairs; i < f->numpairs; i++, p++)
        FIXUP(p->unknown04, f, void *);
    return f;
}
