// aipath.cpp -- the A* path search over the AI nodes: the open heap and
// the records of the search, the path of each object (to a node, or to
// the nearest node that gives cover from a threat), and a cache of extra
// costs on the links between nodes that decays with time.
// Reconstructed for dfsrc from dfbhd.exe (0x408530..0x409640); the fourth
// object of the link.

#include <stdlib.h>
#include <string.h>
#include <string>
#include "ainode.h"
#include "ai.h"
#include "aipath.h"

// A record of the search, and also an entry of the open heap (0x0c bytes).
struct PATHREC {
    unsigned short parent;                      // +0x00, the record it was reached from
    unsigned short node;                        // +0x02
    int g;                                      // +0x04, the cost from the start
    int f;                                      // +0x08, the estimated total cost
};

// An array that new[] grows (0x10 bytes).
struct RECARRAY {
    int count;
    int max;
    PATHREC *data;
    int unknown0c;
};

#define RECARRAY_GROW(a, n) \
    { \
        PATHREC *p = new PATHREC[(a).max + (n)]; \
        memcpy(p, (a).data, (a).count * sizeof(PATHREC)); \
        delete (a).data; \
        (a).max += (n); \
        (a).data = p; \
    }

// The state of the search. Its constructor does nothing (0x408530).
struct PATHSEARCH {
    RECARRAY records;                           // 0x680d88
    RECARRAY open;                              // 0x680d98, a heap by f
    PATHSEARCH() {}
};

// An extra cost on the link from node a to node b (8 bytes).
struct LINKCOST {
    unsigned short a;
    unsigned short b;
    int cost;
};

// The link costs of the nodes a with the same (a >> 4) & 0xff (0x0c bytes).
struct COSTBUCKET {
    LINKCOST *data;
    int count;
    int max;
};

#define ARRAY_ADD100(a, v) \
    { \
        if ((a).count + 1 >= (a).max) \
            ARRAY_GROW(a, 100, unsigned short); \
        (a).data[(a).count] = (v); \
        (a).count++; \
    }

extern "C" {
void *fmem_Alloc(int size, int align, char *tag);       // 0x5638f0
}

static unsigned short PopRecord(void);
static void PushRecord(unsigned short node, unsigned short parent, int g, int f);
static int NodeCost(unsigned short node, unsigned short rec, int cost, int h, int crowd, int extra);
static int CoverCost(unsigned short node, unsigned short rec, int cost, VECTOR *threat);

PATHSEARCH g_Search;                                         // 0x680d88
COSTBUCKET g_LinkCosts[256];                                 // 0x680da8
OBJPATH g_ObjPaths[256];                                     // 0x6819a8
char *g_Visited;                                             // 0x6839b0
int g_VisitedSize;                                           // 0x6839b4

// The extra cost of the link from a to b (0 if there is none).
inline int LinkCost(unsigned short a, unsigned short b)
{
    COSTBUCKET *c;
    int i;

    if (a == 0xffff || b == 0xffff)
        return 0;
    c = &g_LinkCosts[(a >> 4) & 0xff];
    for (i = 0; i < c->count; i++)
        if (c->data[i].a == a && c->data[i].b == b)
            break;
    if (i >= c->count)
        return 0;
    return c->data[i].cost;
}

// Clears the visited flag of each node (a new array if the count changed).
inline void ClearVisited(void)
{
    if (g_VisitedSize != NumAINodes() || !g_Visited) {
        if (g_Visited)
            fmem_Free(g_Visited);
        g_VisitedSize = NumAINodes();
        g_Visited = (char *)fmem_Alloc(g_VisitedSize, 0x20, 0);
    }
    memset(g_Visited, 0, g_VisitedSize);
}

// 0x408540
int InitPaths(void)
{
    int i;

    memset(g_LinkCosts, 0, sizeof(g_LinkCosts));
    for (i = 0; i < 256; i++) {
        ARRAY_GROW(g_ObjPaths[i].nodes, 100, unsigned short);
        g_ObjPaths[i].valid = 0;
    }
    return 1;
}

// 0x4085c0
void FreePaths(void)
{
    int i;

    for (i = 0; i < 256; i++)
        delete g_LinkCosts[i].data;
    memset(g_LinkCosts, 0, sizeof(g_LinkCosts));
    for (i = 0; i < 256; i++)
        ARRAY_FREE(g_ObjPaths[i].nodes);
}

// 0x408620: the path of obj from the node start to the node goal. The
// nodes that other soldiers use cost more, if the brain of obj has
// unknown10 clear.
// The search loop is `while (cur != goal)` with the test of the open list
// as its first break (retail ends it with jne top; jmp out). The rec of
// the loop in the block of the loop (and r after it) gives retail's slots.
int FindNodePath(OBJECT *obj, unsigned short start, unsigned short goal)
{
    int found = 0;
    OBJPATH *path = &g_ObjPaths[OBJINDEX(obj)];
    CAIBrain *brain;
    int crowd;
    unsigned short cur;
    unsigned short r;
    int i;
    unsigned short next;
    int cost;
    int h;

    g_Search.records.count = 0;
    g_Search.open.count = 0;
    path->nodes.count = 0;
    if (start == goal) {
        ARRAY_ADD100(path->nodes, goal);
        path->valid = 1;
        found = 1;
    } else {
        UnuseNode(obj);
        ClearVisited();
        brain = obj->info->brain;
        if (brain)
            crowd = brain->unknown10 == 0 ? 0x8000 : 0;
        else
            crowd = 0;
        cur = start;
        PushRecord(start, 0, 0, 0);
        while (cur != goal) {
            if (g_Search.open.count <= 0)
                break;
            unsigned short rec;

            cur = g_Search.open.data[0].node;
            rec = PopRecord();
            if (!g_Visited[cur] && cur != goal) {
                g_Visited[cur] = 1;
                for (i = 0; i < g_AINodes.data[cur].numlinks; i++) {
                    next = g_AINodes.data[cur].links[i];
                    if (!g_Visited[next]) {
                        cost = NodeDistance(cur, next);
                        h = NodeDistance(cur, goal) + g_Search.records.data[rec].g + cost;
                        PushRecord(next, rec, g_Search.records.data[rec].g + cost,
                                   NodeCost(cur, rec, cost, h, crowd,
                                            LinkCost(cur, g_AINodes.data[cur].links[i])));
                    }
                }
            }
        }
        if (cur == goal) {
            for (r = g_Search.records.count - 1; r; r = g_Search.records.data[r].parent)
                ARRAY_ADD100(path->nodes, g_Search.records.data[r].node);
            obj->info->pathindex = path->nodes.count - 1;
            found = 1;
        }
        if (obj)
            UseNode(obj);
    }
    if (found)
        path->valid = 1;
    else
        path->valid = 0;
    return found;
}

// 0x408a30: the path of obj from the node start to the node that gives
// the best cover from threat. The search stops at a cover of 1, and it
// does not go nearer to threat than half the distance of obj.
// The node of the loop is the parameter start (retail keeps it in the
// slot of start).
int FindCoverPath(OBJECT *obj, unsigned short start, OBJECT *threat)
{
    int found = 0;
    OBJPATH *path;
    unsigned short best;
    float bestcover;
    int half;
    unsigned short rec;
    float cover;
    int i;
    unsigned short next;
    AINODE *n;
    int cost;

    if (!threat)
        return 0;
    path = &g_ObjPaths[OBJINDEX(obj)];
    g_Search.records.count = 0;
    g_Search.open.count = 0;
    path->nodes.count = 0;
    if (start == obj->info->covernode && NodeCover(start, threat) > 0.0f) {
        ARRAY_ADD100(path->nodes, start);
        path->valid = 1;
        path->pos = *(VECTOR *)&g_AINodes.data[start];
        found = 1;
    } else {
        ClearVisited();
        PushRecord(start, 0, 0, 0);
        best = 0xffff;
        bestcover = 0.0f;
        half = DIST(obj->pos.x - threat->pos.x, obj->pos.y - threat->pos.y,
                    obj->pos.z - threat->pos.z) >> 1;
        while (1) {
            if (g_Search.open.count <= 0)
                break;
            start = g_Search.open.data[0].node;
            rec = PopRecord();
            cover = NodeCover(start, threat);
            if (cover > bestcover) {
                bestcover = cover;
                best = start;
            }
            if (best != 0xffff && best < g_AINodes.count)
                bestcover += 0.1f;
            if (!g_Visited[start]) {
                g_Visited[start] = 1;
                for (i = 0; i < g_AINodes.data[start].numlinks; i++) {
                    next = g_AINodes.data[start].links[i];
                    if (!g_Visited[next]) {
                        n = &g_AINodes.data[next];
                        if (DIST(n->x - threat->pos.x, n->y - threat->pos.y,
                                 n->z - threat->pos.z) < half)
                            break;
                        cost = NodeDistance(start, next);
                        PushRecord(next, rec, g_Search.records.data[rec].g + cost,
                                   CoverCost(start, rec,
                                             LinkCost(start, g_AINodes.data[start].links[i]) + cost,
                                             &threat->pos));
                    }
                }
            }
            if (bestcover >= 1.0f)
                break;
        }
        if (best != 0xffff && best < g_AINodes.count) {
            start = g_Search.records.count - 1;
            while (g_Search.records.data[start].node != best && start > 0)
                start--;
            for (; start; start = g_Search.records.data[start].parent)
                ARRAY_ADD100(path->nodes, g_Search.records.data[start].node);
            obj->info->pathindex = path->nodes.count - 1;
            found = 1;
            path->pos = *(VECTOR *)&g_AINodes.data[path->nodes.data[0]];
        }
    }
    if (found)
        path->valid = 1;
    else
        path->valid = 0;
    return found;
}

// 0x408f90: the last node of the path of obj (0xffff: it has none).
unsigned short PathGoal(OBJECT *obj)
{
    int i = OBJINDEX(obj);

    if (g_ObjPaths[i].valid)
        return g_ObjPaths[i].nodes.data[0];
    return 0xffff;
}

// Retail does not inline NodeCost and CoverCost into their callers, which
// come before them; cl 8966 does at /Ob2 (as it does in action.cpp). The
// compiler of this object did not inline forward (docs/DFBHD.md); the
// pragma gives its decision.
#pragma auto_inline(off)

// 0x408fd0: the estimated cost f of a node. A node that other soldiers
// use costs more by crowd (16.16) for each of them, to 20.
static int NodeCost(unsigned short node, unsigned short rec, int cost, int h, int crowd, int extra)
{
    int g;

    if (rec == 0xffff)
        g = 0;
    else {
        g = g_Search.records.data[rec].g + cost;
        if (crowd && g < 0x320000) {
            if (g_AINodes.data[node].users) {
                if (g_AINodes.data[node].users > 20)
                    g += ((0x320000 - g) >> 16) * crowd * 20 / 50;
                else
                    g += ((0x320000 - g) >> 16) * g_AINodes.data[node].users * crowd / 50;
            }
        }
    }
    return g + h + extra;
}

// 0x4090a0: the cost g of a node for a cover path: a move to the side of
// the threat costs more.
// Retail bug: it takes the node of index rec (a record of the search) as
// the node that the move comes from (docs/RETAIL_BUGS.md).
// near: retail returns g - d from its own exit; ours subtracts d from g in
// its stack slot before the one exit. Tried: "return g - d" in the if
// (and the if inverted, an else, a goto, ?:): two exits, but then VC6
// adds the three products in another order (10 blocks).
static int CoverCost(unsigned short node, unsigned short rec, int cost, VECTOR *threat)
{
    int g;
    AINODE *n;
    AINODE *from;
    VECTOR a;
    VECTOR b;
    int d;

    if (rec == 0xffff)
        return 0;
    g = g_Search.records.data[rec].g + cost;
    n = &g_AINodes.data[node];
    if (n->users > 3)
        g = (n->users - 3) * g;
#ifdef DFSRC_MODERN
    // the node of the record (retail takes the node of index rec, which
    // can be after the end of the nodes: RETAIL_BUGS.md)
    from = &g_AINodes.data[g_Search.records.data[rec].node];
#else
    from = &g_AINodes.data[rec];
#endif
    a.x = threat->x - from->x;
    a.y = threat->y - from->y;
    a.z = threat->z - from->z;
    b.x = from->x - n->x;
    b.y = from->y - n->y;
    b.z = from->z - n->z;
    d = FixedMul(a.x, b.x) + FixedMul(a.y, b.y) + FixedMul(a.z, b.z);
    if (d < 0)
        g -= d;
    return g;
}

#pragma auto_inline(on)

// 0x409180: takes the record of the least f from the open heap, and gives
// the index that it has in the records.
// near: the registers and the order of the blocks differ; retail keeps
// last.f in eax and c in a stack slot.
static unsigned short PopRecord(void)
{
    PATHREC top = g_Search.open.data[0];
    PATHREC last;
    unsigned short index;
    int i, c, c1;

    if (g_Search.records.count + 1 >= g_Search.records.max)
        RECARRAY_GROW(g_Search.records, 1000);
    g_Search.records.data[g_Search.records.count] = top;
    index = g_Search.records.count++;
    last = g_Search.open.data[g_Search.open.count - 1];
    g_Search.open.count--;
    i = 1;
    c = 2;
    c1 = 3;
    if (i >= g_Search.open.count)
        g_Search.open.data[0] = last;
    else
        while (i <= g_Search.open.count) {
            if (c - 1 >= g_Search.open.count || i == g_Search.open.count)
                goto place;
            if (c1 - 1 >= g_Search.open.count) {
                if (g_Search.open.data[c - 1].f <= last.f) {
                    g_Search.open.data[i - 1] = g_Search.open.data[c - 1];
                    g_Search.open.data[c - 1] = last;
                    return index;
                }
                goto place;
            }
            if (last.f < g_Search.open.data[c - 1].f && last.f < g_Search.open.data[c1 - 1].f)
                goto place;
            if (g_Search.open.data[c - 1].f < g_Search.open.data[c1 - 1].f) {
                g_Search.open.data[i - 1] = g_Search.open.data[c - 1];
                i = c;
            } else {
                g_Search.open.data[i - 1] = g_Search.open.data[c1 - 1];
                i = c1;
            }
            c = i * 2;
            c1 = i * 2 + 1;
        }
    return index;
place:
    g_Search.open.data[i - 1] = last;
    return index;
}

// 0x4093a0: puts a record on the open heap.
static void PushRecord(unsigned short node, unsigned short parent, int g, int f)
{
    PATHREC r;
    PATHREC t;
    int i, p;

    r.node = node;
    r.parent = parent;
    r.g = g;
    r.f = f;
    if (g_Search.open.count + 1 >= g_Search.open.max)
        RECARRAY_GROW(g_Search.open, 1000);
    g_Search.open.data[g_Search.open.count] = r;
    i = g_Search.open.count++;
    for (p = ((i + 1) >> 1) - 1; p >= 0 && g_Search.open.data[p].f > r.f; p = ((i + 1) >> 1) - 1) {
        t = g_Search.open.data[p];
        g_Search.open.data[p] = g_Search.open.data[i];
        g_Search.open.data[i] = t;
        i = p;
    }
}

// 0x4094d0: adds cost to the extra cost of the link from a to b.
// Retail bug: a new entry starts from 0 only when the bucket grows; else
// it keeps the cost of the entry that was there before
// (docs/RETAIL_BUGS.md).
void AddLinkCost(unsigned short a, unsigned short b, int cost)
{
    COSTBUCKET *c;
    LINKCOST *p;
    int i;

    if (a == 0xffff || b == 0xffff)
        return;
    c = &g_LinkCosts[(a >> 4) & 0xff];
    for (i = 0; i < c->count; i++)
        if (c->data[i].a == a && c->data[i].b == b)
            break;
    if (i >= c->count) {
        if (c->count >= c->max) {
            p = new LINKCOST[(c->count + 1) * 2];
            memcpy(p, c->data, c->count * sizeof(LINKCOST));
            c->max = c->count * 2 + 2;
            delete c->data;
            c->data = p;
            c->data[i].cost = 0;
        }
#ifdef DFSRC_MODERN
        c->data[i].cost = 0;    // also when the bucket does not grow
#endif
        c->count++;
    }
    c->data[i].a = a;
    c->data[i].b = b;
    c->data[i].cost += cost;
}

// 0x4095b0: takes 4.0 from each link cost, and removes the costs that
// are not more than 0.
void DecayLinkCosts(void)
{
    int k;
    int i;

    for (k = 0; k < 256; k++)
        for (i = 0; i < g_LinkCosts[k].count; i++) {
            g_LinkCosts[k].data[i].cost -= 0x40000;
            if (g_LinkCosts[k].data[i].cost <= 0) {
                memcpy(&g_LinkCosts[k].data[i], &g_LinkCosts[k].data[i + 1],
                       (g_LinkCosts[k].count - i - 1) * sizeof(LINKCOST));
                g_LinkCosts[k].count--;
                i--;
            }
        }
}
