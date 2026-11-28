// ainode.h -- the AI nodes (ainode.cpp): the points of the map that the
// soldiers move between, the k-d tree that finds the nearest node, and the
// lists of nodes of each team.

#ifndef AINODE_H
#define AINODE_H

#include <stdlib.h>
#include <string.h>
#include "object.h"

// One AI node (0x34 bytes), as the "NAI2" .ain file keeps it.
struct AINODE {
    int x, y, z;                                // +0x00, 16.16
    unsigned char flags;                        // +0x0c, 1: (cleared at load), 2: cover both ways,
                                                // 4/8/0x10: in the team lists
    unsigned char kind;                         // +0x0d, 6..9: in the team lists
    unsigned char team;                         // +0x0e
    unsigned char radius;                       // +0x0f, << 12
    unsigned char sectors;                      // +0x10, the cover sectors: from (hi nibble) to (lo nibble)
    unsigned char team2;                        // +0x11
    unsigned char users;                        // +0x12, the soldiers that use the node
    unsigned char numlinks;                     // +0x13
    unsigned short links[10];                   // +0x14
    unsigned char linkflags[10];                // +0x28
    char unknown32[2];
};

// A node of the "NAI0" file (0x34 bytes).
struct AINODE0 {
    int x, y, z;                                // +0x00
    unsigned char flags;                        // +0x0c
    unsigned char kind;                         // +0x0d
    unsigned char team;                         // +0x0e
    unsigned char radius;                       // +0x0f
    unsigned char sector0;                      // +0x10, the hi nibble is the first sector
    unsigned char sector1;                      // +0x11, the hi nibble is the last sector
    char unknown12[0x34 - 0x12];
};

// A node of the first .ain format, which has no magic (0x68 bytes).
struct AINODEOLD {
    char unknown00[0x0c];
    VECTOR pos;                                 // +0x0c
    char unknown18[4];
    unsigned char numlinks;                     // +0x1c
    unsigned char kind;                         // +0x1d
    unsigned char radius;                       // +0x1e
    unsigned char flags;                        // +0x1f
    struct {
        unsigned short node;
        short unknown;
    } links[10];                                // +0x20
    unsigned short linkflags[10];               // +0x48
    unsigned char users;                        // +0x5c
    char unknown5d;
    unsigned char sector0;                      // +0x5e
    unsigned char sector1;                      // +0x5f
    unsigned char team;                         // +0x60
    char unknown61[0x68 - 0x61];
};

// An array that grows (0x0c bytes). ARRAY_GROW gives it n more entries.
template <class T> struct ARRAY {
    int count;
    int max;
    T *data;
};

#define ARRAY_GROW(a, n, T) \
    { \
        T *p = (T *)fmem_AllocNamed(((a).max + (n)) * sizeof(T), 0x10, 0, "AI NODE ARRAY"); \
        memcpy(p, (a).data, (a).count * sizeof(T)); \
        fmem_Free((a).data); \
        (a).data = p; \
        (a).max += (n); \
    }

#define ARRAY_ADD(a, v, T) \
    { \
        if ((a).count + 1 >= (a).max) \
            ARRAY_GROW(a, 1, T); \
        (a).data[(a).count] = (v); \
        (a).count++; \
    }

#define ARRAY_FREE(a) \
    if ((a).data) { \
        fmem_Free((a).data); \
        (a).data = 0; \
        (a).count = 0; \
        (a).max = 0; \
    }

// The node lists of one team (0x54 bytes).
struct TEAMNODES {
    ARRAY<unsigned short> a;                    // +0x00, flags & 4
    ARRAY<unsigned short> b;                    // +0x0c, flags & 8
    ARRAY<unsigned short> c;                    // +0x18, flags & 0x10
    ARRAY<unsigned short> d;                    // +0x24, kind 7
    ARRAY<unsigned short> e;                    // +0x30, kind 6
    ARRAY<unsigned short> f;                    // +0x3c, kind 8
    ARRAY<unsigned short> g;                    // +0x48, kind 9
};

// A linked list of fixed-size records (another object, 0x467540..).
struct LINK {
    LINK *prev;
    LINK *next;
    unsigned short node;                        // +0x08, the data of the AI lists
};

struct LIST {
    LINK *head;
    LINK *tail;
    LINK *free;
    int size;
};

// A node of the k-d tree of the AI nodes (0x20 bytes).
struct KDNODE {
    int axis;                                   // 0: a leaf, 1..3: x, y, z
    int split;
    KDNODE *left;                               // the side below the split
    KDNODE *right;
    LIST nodes;                                 // the AI nodes of a leaf
};

extern "C" {
void *fmem_AllocNamed(int size, int unused1, int unused2, char *name); // 0x5638a0
void *fmem_Free(void *p);                                     // 0x563a20
int Distance(int adx, int ady, int adz);                    // 0x55e6a0
}

inline int Dist(int dx, int dy, int dz)
{
    return Distance(abs(dx), abs(dy), abs(dz));
}

#define DIST(dx, dy, dz) Distance(abs(dx), abs(dy), abs(dz))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

// The functions of ainode.cpp (C linkage, as all the functions of the
// game).
extern "C" {
int ResetAINodes(void);
void FreeAINodes(void);
void FreeNodeTree(KDNODE *tree);
int SplitNodeTree(KDNODE *tree);
int NumAINodes(void);
int NodeRadius(unsigned short node);
float NodeCover(unsigned short n, OBJECT *obj);
unsigned short FindNearestNode(VECTOR *pos, int maxdist, OBJECT *obj);
int GetUnk680d0c(void);
void UseNode(OBJECT *obj);
void UnuseNode(OBJECT *obj);
int NodeDistance(unsigned short a, unsigned short b);
int CompareNodes(const void *a, const void *b);
int FindNodeLink(unsigned short a, unsigned short b);
unsigned char NodeLinkFlags(unsigned short n, int link);
void SortNodes(VECTOR *pos, unsigned short *nodes, int count);
TEAMNODES *GetTeamNodes(int team);
int LoadAINodes(char *name);
void LoadMapAINodes(void);
int GetNodeVars(int *vars);
void SetNodeVars(int *vars, int size);
}

extern ARRAY<AINODE> g_AINodes;                             // 0x680090
extern TEAMNODES g_TeamNodes[256];                          // 0x67ac90

#endif
