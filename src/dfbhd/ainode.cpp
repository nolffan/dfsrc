// ainode.cpp -- the AI nodes: the ".ain" file of a map (the points that the
// soldiers move between and take cover at), the k-d tree that finds the
// nearest node to a position, the lists of nodes of each team and the
// node queries of the AI.
// Reconstructed for dfsrc from dfbhd.exe (0x406690..0x408530); the third
// object of the link.

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "ainode.h"

#define RAD2ANGLE 683565275.57643158                // 0x611420, 2^31/pi

// A position with a constructor (0x0c bytes).
struct POS3 {
    int x, y, z;
    POS3() { x = 0; y = 0; z = 0; }
};

extern OBJECT *g_Objects;                                    // 0x715900
extern int g_NumObjects;                                     // 0x683f10
extern char g_9f1f62[];                                      // 0x9f1f62

// Functions of other objects.
extern "C" {
void ListInit(LIST *list, int size);                         // 0x467540
void ListFree(LIST *list);                                   // 0x467560
LINK *ListAdd(LIST *list);                                   // 0x4675b0
int ListCount(LIST *list);                                   // 0x467620
void ResetSoldierPath(OBJECT *obj);                               // 0x4759c0
int ScFalse(LIST *list);                                   // 0x494cf0
int Visible(int a, OBJECT *obj, AINODE *node, VECTOR *pos, int b); // 0x4c3e30
int VisibleParts(OBJECT *obj, int a, AINODE *node, VECTOR *pos, int dist, int b, int c); // 0x4c3fa0
void *fmem_TempAlloc(int size);                               // 0x563980
void fmem_TempFree(void *p);                                  // 0x5639f0
int file_CloseEx(void);                                       // 0x5641e0
int file_ExistsEx(char *name);                                // 0x564200
int file_OpenEx(char *name);                                  // 0x564380
int file_ReadEx(void *buf, int size);                          // 0x564610
int file_FileSizeEx(char *name);                              // 0x5646d0
}

ARRAY<AINODE> g_AINodes;                                     // 0x680090
VECTOR *g_SortPos;                                           // 0x68009c
ARRAY<int> g_Array6800a8;                                    // 0x6800a8
unsigned short g_Node6800b4;                                          // 0x6800b4
struct NODEVAR {
    int value;                                  // bit 0: the room is to be attacked
    int unknown[2];
} g_NodeVars[256];                                           // 0x6800b8
unsigned short g_Node680cd0;                                          // 0x680cd0
POS3 g_Pos680cd8;                                            // 0x680cd8
POS3 g_Pos680cf8;                                            // 0x680cf8
int g_unk680d04;
int g_unk680d08;
int g_unk680d0c;
int g_unk680d10;
int g_unk680d14;
int g_unk680d18;
int g_unk680d1c;
int g_unk680d20;
int g_unk680d24;
int g_unk680d28;
int g_unk680d2c;
int g_unk680d30;
int g_unk680d34;
int g_unk680d38;
int g_unk680d3c;
int g_unk680d40;
int g_unk680d44;
int g_unk680d48;
int g_unk680d4c;
int g_unk680d50;
int g_unk680d54;
int g_unk680d58;
int g_unk680d5c;
int g_unk680d60;
int g_unk680d64;
KDNODE *g_NodeTree;                                          // 0x680d68
TEAMNODES g_TeamNodes[256];                                  // 0x67ac90
int g_unk61f838 = 2;                                         // 0x61f838
int g_unk61f83c = 1;
int g_unk61f840 = 0x24;
int g_unk61f844 = 8;
// The vector of rotor.cpp that is zero at the start (0x7f2e18).
struct ZVECTOR {
    int x, y, z;
    ZVECTOR() { x = 0; y = 0; z = 0; }
};
extern ZVECTOR g_7f2e18;                                     // 0x7f2e18 (rotor.cpp)
#define g_unk7f2e18 (g_7f2e18.x)                             // 0x7f2e18
#define g_unk7f2e1c (g_7f2e18.y)                             // 0x7f2e1c
#define g_unk7f2e20 (g_7f2e18.z)                             // 0x7f2e20

// 0x4066d0
int ResetAINodes(void)
{
    ARRAY_FREE(g_AINodes);
    ARRAY_FREE(g_Array6800a8);
    g_unk680d04 = 0;
    g_unk61f838 = 2;
    g_unk680d08 = 0;
    g_Node6800b4 = 0xffff;
    g_Node680cd0 = 0xffff;
    g_unk680d0c = 0;
    g_unk680d10 = 0;
    g_unk61f83c = 1;
    g_unk680d14 = 0;
    g_unk7f2e20 = g_unk7f2e1c = g_unk7f2e18 = 0;
    g_unk680d18 = 0;
    g_unk680d1c = 0;
    g_unk680d20 = 0;
    g_unk680d24 = 0;
    g_unk680d28 = 0;
    g_unk680d2c = 0;
    g_unk680d30 = 0;
    g_unk61f840 = 0x24;
    g_unk680d34 = 0;
    g_unk61f844 = 8;
    g_unk680d38 = 0;
    g_unk680d3c = 0;
    g_unk680d40 = 0;
    g_unk680d44 = 0;
    g_Pos680cd8.x = g_Pos680cd8.y = g_Pos680cd8.z = 0;
    g_unk680d48 = 0;
    g_Pos680cf8.x = g_Pos680cf8.y = g_Pos680cf8.z = 0;
    g_unk680d4c = 0;
    g_unk680d50 = 0;
    g_unk680d54 = 0;
    g_unk680d58 = 0;
    g_unk680d5c = 0;
    g_unk680d60 = 0;
    g_unk680d64 = 0;
    FreeNodeTree(g_NodeTree);
    g_NodeTree = 0;
    return 1;
}

// 0x406860
void FreeAINodes(void)
{
    int i;

    for (i = 0; i < 256; i++) {
        fmem_Free(g_TeamNodes[i].c.data);
        fmem_Free(g_TeamNodes[i].b.data);
        fmem_Free(g_TeamNodes[i].a.data);
        fmem_Free(g_TeamNodes[i].e.data);
        fmem_Free(g_TeamNodes[i].d.data);
        fmem_Free(g_TeamNodes[i].f.data);
        fmem_Free(g_TeamNodes[i].g.data);
    }
    memset(g_NodeVars, 0, sizeof(g_NodeVars));
    memset(g_TeamNodes, 0, sizeof(g_TeamNodes));
    FreeNodeTree(g_NodeTree);
    g_NodeTree = 0;
    ARRAY_FREE(g_AINodes);
    ARRAY_FREE(g_Array6800a8);
}

// 0x406950
void FreeNodeTree(KDNODE *tree)
{
    if (tree) {
        FreeNodeTree(tree->left);
        FreeNodeTree(tree->right);
        ListFree(&tree->nodes);
        delete tree;
    }
}

// near: register and stack-slot allocation of the box (retail keeps miny
// in the slot of tree and minx in edi).
// 0x406990: splits a leaf of more than 32 nodes in two, across the longest
// side of the box of its nodes, if that side is longer than 2.0. A node
// within 4.0 of the split goes to both sides.
// near: retail reads the first node before the test of first->next, keeps
// link in edx and minx in edi and in a frame slot (its frame is 4 bytes
// larger); here link is in a frame slot. "maxx = minx = ..." is closer
// than "minx = maxx = ...". Tried: x, y, z read first, separate stores.
int SplitNodeTree(KDNODE *tree)
{
    int count;
    LINK *first;
    LINK *link;
    AINODE *node;
    int minx, maxx, miny, maxy, minz, maxz;
    int x, y, z;
    int dx, dy, dz;
    int lcount, rcount;

    count = ListCount(&tree->nodes);
    if (count > 32) {
        first = tree->nodes.head;
        node = &g_AINodes.data[first->node];
        maxx = minx = node->x;
        maxy = miny = node->y;
        maxz = minz = node->z;
        for (link = first->next; link; link = link->next) {
            node = &g_AINodes.data[link->node];
            y = node->y;
            x = node->x;
            z = node->z;
            if (x < minx)
                minx = x;
            else if (x > maxx)
                maxx = x;
            if (y < miny)
                miny = y;
            else if (y > maxy)
                maxy = y;
            if (z < minz)
                minz = z;
            else if (z > maxz)
                maxz = z;
        }
        dx = maxx - minx;
        dy = maxy - miny;
        dz = maxz - minz;
        if (dx > 0x20000 || dy > 0x20000 || dz > 0x20000) {
            tree->left = new KDNODE;
            tree->right = new KDNODE;
            memset(tree->left, 0, sizeof(KDNODE));
            memset(tree->right, 0, sizeof(KDNODE));
            ListInit(&tree->left->nodes, 0xc);
            ListInit(&tree->right->nodes, 0xc);
            if (dx > dy && dx > dz) {
                tree->axis = 1;
                tree->split = minx + dx / 2;
                for (link = first; link; link = link->next) {
                    if (g_AINodes.data[link->node].x < tree->split + 0x40000)
                        ListAdd(&tree->left->nodes)->node = link->node;
                    if (g_AINodes.data[link->node].x >= tree->split - 0x40000)
                        ListAdd(&tree->right->nodes)->node = link->node;
                }
            } else if (dy > dz) {
                tree->axis = 2;
                tree->split = miny + dy / 2;
                for (link = first; link; link = link->next) {
                    if (g_AINodes.data[link->node].y < tree->split + 0x40000)
                        ListAdd(&tree->left->nodes)->node = link->node;
                    if (g_AINodes.data[link->node].y >= tree->split - 0x40000)
                        ListAdd(&tree->right->nodes)->node = link->node;
                }
            } else {
                tree->axis = 3;
                tree->split = minz + dz / 2;
                for (link = first; link; link = link->next) {
                    if (g_AINodes.data[link->node].z < tree->split + 0x40000)
                        ListAdd(&tree->left->nodes)->node = link->node;
                    if (g_AINodes.data[link->node].z >= tree->split - 0x40000)
                        ListAdd(&tree->right->nodes)->node = link->node;
                }
            }
            lcount = ListCount(&tree->left->nodes);
            rcount = ListCount(&tree->right->nodes);
            if (lcount != count && rcount != count
                && (count >= 64 || lcount <= count - 8 || rcount <= count - 8)) {
                ListFree(&tree->nodes);
                SplitNodeTree(tree->left);
                if (SplitNodeTree(tree->right))
                    return 1;
                return 1;
            }
            ListFree(&tree->left->nodes);
            delete tree->left;
            tree->left = 0;
            ListFree(&tree->right->nodes);
            delete tree->right;
            tree->right = 0;
            tree->axis = 0;
        }
    }
    return 1;
}

// 0x406d60
int NumAINodes(void)
{
    return g_AINodes.count;
}

// 0x406d70
int NodeRadius(unsigned short node)
{
    return g_AINodes.data[node].radius << 12;
}

// near: retail keeps cover in a stack slot (fsts) and reloads it at the
// end; ours folds the constant.
// 0x406da0: how much cover the node gives against obj: 0 if obj is not in
// one of its cover sectors or can see the node, else 1.0 (for at most three
// users) or 3.0 / users.
float NodeCover(unsigned short n, OBJECT *obj)
{
    float cover = 0.0f;
    AINODE *node;
    unsigned char sector;
    unsigned char from, to;
    int x, y, ox;

    if (!obj)
        return 0.0f;
    node = &g_AINodes.data[n];
    if (node->sectors) {
        y = node->y;
        x = node->x;
        ox = obj->pos.x;
        sector = (unsigned int)(int)(atan2((double)(y - obj->pos.y), (double)(x - ox)) * RAD2ANGLE) >> 28;
        DIST(ox - x, obj->pos.y - y, obj->pos.z - node->z);
        node = &g_AINodes.data[n];
        from = node->sectors >> 4;
        to = node->sectors & 0xf;
        if (from < to ? (from < sector && sector < to) : (sector > from || sector < to))
            goto hit;
        if (!(node->flags & 2))
            return cover;
        sector += 8;
        if (from < to ? (from < sector && sector < to) : (sector > from || sector < to))
            goto hit;
        return cover;
hit:
        if (Visible(0, obj, node, &obj->pos, 0))
            return cover;
        if (g_AINodes.data[n].users <= 3)
            return 1.0f;
        return 3.0f / g_AINodes.data[n].users;
    }
    return cover;
}

// The distance in the plane from the edge of a node, plus the height
// difference above 1.0.
#define NODEDIST(n, p) \
    (MAX(DIST((n)->x - (p)->x, (n)->y - (p)->y, 0) - ((n)->radius << 12), 0) \
     + MAX(abs((n)->z - (p)->z) - 0x10000, 0))
void AiTrace(int a, int b);                 // never defined: no call is emitted

#define NODEDIST3(n, p) DIST((n)->x - (p)->x, (n)->y - (p)->y, (n)->z - (p)->z)

// near: retail computes abs(0) at run time for the z of the planar
// distance (kept in ebx) and keeps best in the slot of pos; ours folds it.
// 0x406f00: the nearest node to pos (0xffff: none within maxdist). With
// obj, the node must also be visible to obj; else the second nearest.
unsigned short FindNearestNode(VECTOR *pos, int maxdist, OBJECT *obj)
{
    KDNODE *tree;
    LINK *link;
    unsigned short best, second;
    int bestdist, dist;
    AINODE *node;

    if (!pos || !g_NodeTree || !g_AINodes.count)
        return 0xffff;
    tree = g_NodeTree;
    while (tree->axis) {
        switch (tree->axis) {
        case 1:
            if (pos->x < tree->split)
                tree = tree->left;
            else
                tree = tree->right;
            break;
        case 2:
            if (pos->y < tree->split)
                tree = tree->left;
            else
                tree = tree->right;
            break;
        case 3:
            if (pos->z < tree->split)
                tree = tree->left;
            else
                tree = tree->right;
            break;
        default:
            tree = tree->left;
            break;
        }
    }
    if (ScFalse(&tree->nodes))
        return 0xffff;
    best = tree->nodes.head->node;
    second = best;
    link = tree->nodes.head->next;
    if (link) {
        node = &g_AINodes.data[best];
        bestdist = NODEDIST(node, pos);
        for (; link; link = link->next) {
            if (link->node != 0xffff && link->node < g_AINodes.count) {
                node = &g_AINodes.data[link->node];
                dist = NODEDIST(node, pos);
                if (dist == 0 && bestdist == 0) {
                    if (NODEDIST3(&g_AINodes.data[best], pos) > NODEDIST3(&g_AINodes.data[link->node], pos)) {
                        second = best;
                        best = link->node;
                        bestdist = dist;
                    }
                } else if (dist < bestdist) {
                    second = best;
                    best = link->node;
                    bestdist = dist;
                }
            }
        }
        if (bestdist > maxdist)
            return 0xffff;
        if (obj && !VisibleParts(obj, 0, &g_AINodes.data[best], pos, 0x2000, 1, 0)) {
            best = second;
            if (best != 0xffff && !VisibleParts(obj, 0, &g_AINodes.data[best], pos, 0x2000, 1, 0))
                best = 0xffff;
        }
    }
    return best;
}

// 0x4072d0
int GetUnk680d0c(void)
{
    return g_unk680d0c;
}

// 0x4072e0
void UseNode(OBJECT *obj)
{
    unsigned short node = *(unsigned short *)((char *)obj->info + 0x158);

    if (node != 0xffff && node < g_AINodes.count)
        g_AINodes.data[node].users++;
}

// 0x407320
void UnuseNode(OBJECT *obj)
{
    unsigned short node = *(unsigned short *)((char *)obj->info + 0x158);

    if (node != 0xffff && node < g_AINodes.count)
        g_AINodes.data[node].users--;
}

// 0x407360
int NodeDistance(unsigned short a, unsigned short b)
{
    AINODE *na = &g_AINodes.data[a];
    AINODE *nb = &g_AINodes.data[b];

    return NODEDIST3(na, nb);
}

// 0x4073c0: the qsort order of nodes by their distance from g_SortPos.
// The dead use of the two indices (a branch that only the back end
// removes) keeps retail's 16-bit loads (mov (%ecx),%cx; and $0xffff).
int CompareNodes(const void *a, const void *b)
{
    unsigned short ia, ib;
    AINODE *na, *nb;
    int db;

    ia = *(unsigned short *)a;
    ib = *(unsigned short *)b;
    { int trace = 0; if (trace) AiTrace(ia, ib); }
    nb = &g_AINodes.data[ib];
    na = &g_AINodes.data[ia];
    db = NODEDIST3(g_SortPos, nb);
    return NODEDIST3(g_SortPos, na) - db;
}

// 0x407470: the index of the link from node a to node b, or -1.
int FindNodeLink(unsigned short a, unsigned short b)
{
    int i;
    AINODE *node;

    if (b != 0xffff && b < g_AINodes.count) {
        i = 0;
        node = &g_AINodes.data[a];
        for (; i < node->numlinks; i++) {
            if (node->links[i] == b)
                return i;
        }
    }
    return -1;
}

// 0x4074d0
unsigned char NodeLinkFlags(unsigned short n, int link)
{
    AINODE *node = &g_AINodes.data[n];

    if (link < node->numlinks && link >= 0)
        return node->linkflags[link];
    return 0;
}

// 0x407510: sorts the nodes by their distance from pos.
void SortNodes(VECTOR *pos, unsigned short *nodes, int count)
{
    g_SortPos = pos;
    qsort(nodes, count, 2, CompareNodes);
}

// 0x407540
TEAMNODES *GetTeamNodes(int team)
{
    // RETAIL BUG: the test lets 256 through, one past the table.
#ifdef DFSRC_MODERN
    if (team < 0 || team >= 256)
#else
    if (team < 0 || team > 256)
#endif
        return 0;
    return &g_TeamNodes[team];
}

// 0x407570: loads the AI nodes of a map from its ".ain" file ("NAI2",
// "NAI1", "NAI0" or the first format, which has no magic), then the node
// variables, and builds the team lists and the k-d tree.
int LoadAINodes(char *name)
{
    unsigned int size;
    int magic;
    int count;
    int i, j;
    AINODE0 *nodes0;
    AINODEOLD *old;
    OBJECT *obj;

    obj = g_Objects;
    for (i = 0; i < g_NumObjects; i++, obj++) {
        if (obj->info)
            ResetSoldierPath(obj);
    }
    for (i = 0; i < g_AINodes.count; i++)
        g_AINodes.data[i].users = 0;
    ResetAINodes();
    if (!file_ExistsEx(name))
        return 0;
    size = file_FileSizeEx(name);
    file_OpenEx(name);
    file_ReadEx(&magic, 4);
    if (magic == '2IAN') {
        file_ReadEx(&magic, 4);
        ARRAY_GROW(g_AINodes, magic, AINODE);
        if (!g_AINodes.data)
            return 0;
        file_ReadEx(g_AINodes.data, magic * sizeof(AINODE));
        g_AINodes.count = magic;
    } else if (magic == '1IAN') {
        file_ReadEx(&magic, 4);
        ARRAY_GROW(g_AINodes, magic, AINODE);
        if (!g_AINodes.data)
            return 0;
        file_ReadEx(g_AINodes.data, magic * sizeof(AINODE));
        g_AINodes.count = magic;
        for (i = 0; i < magic; i++)
            g_AINodes.data[i].flags &= ~1;
    } else if (magic == '0IAN') {
        file_ReadEx(&magic, 4);
        nodes0 = (AINODE0 *)fmem_TempAlloc(magic * sizeof(AINODE0));
        if (nodes0) {
            file_ReadEx(nodes0, magic * sizeof(AINODE0));
            ARRAY_GROW(g_AINodes, magic, AINODE);
            g_AINodes.count = magic;
            for (i = 0; i < magic; i++) {
                *(AINODE0 *)&g_AINodes.data[i] = nodes0[i];
                g_AINodes.data[i].sectors = (nodes0[i].sector0 & 0xf0) | (nodes0[i].sector1 >> 4);
                g_AINodes.data[i].team2 = g_AINodes.data[i].team;
                g_AINodes.data[i].flags &= ~1;
            }
            fmem_TempFree(nodes0);
        }
#ifdef DFSRC_MODERN
        else
            return 0;   // retail goes on with the count of the file (RETAIL_BUGS.md)
#endif
    } else {
        old = (AINODEOLD *)fmem_TempAlloc(magic * sizeof(AINODEOLD));
        if (old) {
            file_ReadEx(old, magic * sizeof(AINODEOLD));
            ARRAY_GROW(g_AINodes, magic, AINODE);
            g_AINodes.count = magic;
            for (i = 0; i < magic; i++) {
                *(VECTOR *)&g_AINodes.data[i] = old[i].pos;
                g_AINodes.data[i].flags = old[i].flags;
                g_AINodes.data[i].kind = old[i].kind;
                g_AINodes.data[i].team = old[i].team;
                g_AINodes.data[i].radius = old[i].radius;
                g_AINodes.data[i].sectors = (old[i].sector0 & 0xf0) | (old[i].sector1 >> 4);
                g_AINodes.data[i].team2 = old[i].team;
                g_AINodes.data[i].users = old[i].users;
                g_AINodes.data[i].numlinks = old[i].numlinks;
#ifdef DFSRC_MODERN
                if (g_AINodes.data[i].numlinks > 10)    // the size of links
                    g_AINodes.data[i].numlinks = 10;
#endif
                for (j = 0; j < g_AINodes.data[i].numlinks; j++) {
                    g_AINodes.data[i].links[j] = old[i].links[j].node;
                    g_AINodes.data[i].linkflags[j] = (unsigned char)old[i].linkflags[j];
                }
                g_AINodes.data[i].flags &= ~1;
            }
            fmem_TempFree(old);
        }
#ifdef DFSRC_MODERN
        else
            return 0;
#endif
    }
    memset(g_NodeVars, 0, sizeof(g_NodeVars));
    if (magic * sizeof(AINODE) + 4 < size) {
#ifdef DFSRC_MODERN
        // the count comes from the file: at most the 256 variables
        if (file_ReadEx(&count, 4) > 0 && count > 0)
            file_ReadEx(g_NodeVars, (count > 256 ? 256 : count) * sizeof(g_NodeVars[0]));
#else
        if (file_ReadEx(&count, 4) > 0)
            file_ReadEx(g_NodeVars, count * sizeof(g_NodeVars[0]));
#endif
    } else {
        count = 0;
    }
    memset(g_TeamNodes, 0, sizeof(g_TeamNodes));
    for (i = 0; i < g_AINodes.count; i++) {
        if (g_AINodes.data[i].flags & 4)
            ARRAY_ADD(g_TeamNodes[g_AINodes.data[i].team].a, i, unsigned short);
        if (g_AINodes.data[i].flags & 8)
            ARRAY_ADD(g_TeamNodes[g_AINodes.data[i].team].b, i, unsigned short);
        if (g_AINodes.data[i].flags & 0x10)
            ARRAY_ADD(g_TeamNodes[g_AINodes.data[i].team].c, i, unsigned short);
        if (g_AINodes.data[i].kind == 7)
            ARRAY_ADD(g_TeamNodes[g_AINodes.data[i].team].d, i, unsigned short);
        if (g_AINodes.data[i].kind == 6)
            ARRAY_ADD(g_TeamNodes[g_AINodes.data[i].team].e, i, unsigned short);
        if (g_AINodes.data[i].kind == 8)
            ARRAY_ADD(g_TeamNodes[g_AINodes.data[i].team].f, i, unsigned short);
        if (g_AINodes.data[i].kind == 9)
            ARRAY_ADD(g_TeamNodes[g_AINodes.data[i].team].g, i, unsigned short);
    }
    file_CloseEx();
    FreeNodeTree(g_NodeTree);
    g_NodeTree = new KDNODE;
    memset(g_NodeTree, 0, sizeof(KDNODE));
    ListInit(&g_NodeTree->nodes, 0xc);
    for (i = 0; i < g_AINodes.count; i++)
        ListAdd(&g_NodeTree->nodes)->node = i;
    SplitNodeTree(g_NodeTree);
    return 1;
}

// 0x408430: loads the ".ain" file of the current map.
void LoadMapAINodes(void)
{
    char name[32];

    strcpy(name, g_9f1f62);
    strtok(name, ".");
    strcat(name, ".ain");
    LoadAINodes(name);
}

// 0x4084b0: copies the values of the node variables to vars (if not 0)
// and gives the size of the copy.
int GetNodeVars(int *vars)
{
    int i;

    if (vars) {
        for (i = 0; i < 256; i++)
            vars[i] = g_NodeVars[i].value;
    }
    return 0x400;
}

// 0x4084e0
void SetNodeVars(int *vars, int size)
{
    int i;

    if (size == 0x400) {
        for (i = 0; i < 256; i++)
            g_NodeVars[i].value = vars[i];
    }
}
