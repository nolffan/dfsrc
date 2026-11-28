// aipath.h -- the A* path search over the AI nodes (aipath.cpp) and the
// path of each object.

#ifndef AIPATH_H
#define AIPATH_H

#include "ainode.h"

// The path of each object (0x20 bytes, g_ObjPaths at 0x6819a8). The nodes
// are in the reverse order: nodes.data[0] is the goal, and
// OBJINFO::pathindex is the index of the next node.
struct OBJPATH {
    ARRAY<unsigned short> nodes;                // +0x00
    int valid;                                  // +0x0c
    int unknown10;                              // +0x10
    VECTOR pos;                                 // +0x14, the goal of a cover path
};

extern OBJPATH g_ObjPaths[256];                              // 0x6819a8
extern OBJECT *g_Objects;                                    // 0x715900

#define OBJINDEX(o) (((unsigned int)(o) - (unsigned int)g_Objects) / sizeof(OBJECT))

extern "C" {
int InitPaths(void);                                         // 0x408540
void FreePaths(void);                                        // 0x4085c0
int FindNodePath(OBJECT *obj, unsigned short start, unsigned short goal); // 0x408620
int FindCoverPath(OBJECT *obj, unsigned short start, OBJECT *threat);     // 0x408a30
unsigned short PathGoal(OBJECT *obj);                        // 0x408f90
void AddLinkCost(unsigned short a, unsigned short b, int cost); // 0x4094d0
void DecayLinkCosts(void);                                   // 0x4095b0
}

#endif
