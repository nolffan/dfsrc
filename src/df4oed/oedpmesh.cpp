// oedpmesh.cpp -- the object editor: the reduction of a mesh (the lower
// levels of detail) by edge collapse.
// Reconstructed for dfsrc from df4oed.exe (0x437f40..0x439ae0). The
// algorithm is that of Stan Melax, "A Simple, Fast, and Effective Polygon
// Reduction Algorithm" (Game Developer, November 1998), with changes: the
// cost also looks at the change of the angles and at triangles that turn
// over, and the border edges are kept. The names of the file and of the
// functions that are not in that article are ours.

#include <windows.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// The retail code calls sqrt; it does not use the intrinsic. The retail
// code has no exception frames: cl must know that sqrt, new and delete do
// not throw.
#pragma function(sqrt)
void *__cdecl operator new(size_t) throw();
void __cdecl operator delete(void *) throw();
extern "C" double __cdecl sqrt(double) throw();

class Vector {
public:
    float x, y, z;
    Vector(float _x = 0.0f, float _y = 0.0f, float _z = 0.0f) { x = _x; y = _y; z = _z; }
};

inline Vector operator-(Vector v1, Vector v2) { return Vector(v1.x - v2.x, v1.y - v2.y, v1.z - v2.z); }
inline Vector operator-(Vector v) { return Vector(-v.x, -v.y, -v.z); }
// The cross product.
inline Vector operator*(Vector v1, Vector v2)
{
    return Vector(v1.y * v2.z - v1.z * v2.y, v1.z * v2.x - v1.x * v2.z, v1.x * v2.y - v1.y * v2.x);
}
// The dot product.
inline float operator^(Vector v1, Vector v2) { return v1.x * v2.x + v1.y * v2.y + v1.z * v2.z; }
inline float sqr(float a) { return a * a; }
inline float magnitude(Vector v) { return (float)sqrt(sqr(v.x) + sqr(v.y) + sqr(v.z)); }

// A growable list.
template <class Type> class List {
public:
    List(int s = 0);
    ~List();
    void allocate(int s);
    void SetSize(int s);
    void Add(Type t);
    void AddUnique(Type t);
    int Contains(Type t);
    void Remove(Type t);
    void DelIndex(int i);
    void Clear();

    Type *element;
    int num;
    int array_size;
};

// The input of the reduction: a point and a triangle.
struct PMVERT {
    PMVERT() {}
    Vector p;
    int unused;
};
struct PMTRI {
    int v[3];
};

#pragma auto_inline(off)
#pragma optimize("p", on)       // as /Op: no reciprocal for a division

class Triangle;
class Vertex;

int g_PMeshClearing;                            // 0x1cc3bdc
int g_PMeshBorders;                             // 0x1cc3be0
List<Vertex *> g_Vertices;                      // 0x1cc3bf0
List<Triangle *> g_Triangles;                   // 0x1cc3be4

class Triangle {
public:
    Triangle(Vertex *v0, Vertex *v1, Vertex *v2);
    ~Triangle();
    void ComputeNormal();
    float NormalDotIfMoved(Vertex *v, Vector *p);
    float AngleChangeIfMoved(Vertex *v, Vector *p);
    void ReplaceVertex(Vertex *vold, Vertex *vnew);
    int HasVertex(Vertex *v);

    Vertex *vertex[3];                          // +0x00
    Vector normal;                              // +0x0c
};

class Vertex {
public:
    Vertex(Vector v, int _id);
    ~Vertex();
    void RemoveIfNonNeighbor(Vertex *n);
    int IsBorder();

    Vector position;                            // +0x00
    int id;                                     // +0x0c
    int unused10;                               // +0x10
    List<Vertex *> neighbor;                    // +0x14
    List<Triangle *> face;                      // +0x20
    float objdist;                              // +0x2c
    Vertex *collapse;                           // +0x30
};

// 0x437f40
int Triangle::HasVertex(Vertex *v)
{
    return v == vertex[0] || v == vertex[1] || v == vertex[2];
}

// 0x437f60: the number of triangles that are left.
int PMeshNumTriangles(void)
{
    return g_Triangles.num;
}

// 0x437f70
template <class Type> int List<Type>::Contains(Type t)
{
    int i, count = 0;

    for (i = 0; i < num; i++)
        if (element[i] == t)
            count++;
    return count;
}

// 0x437f90
template <class Type> List<Type>::~List()
{
    if (element)
        free(element);
    element = NULL;
    num = 0;
    array_size = 0;
}

// 0x437f90 (the same code)
template <class Type> void List<Type>::Clear()
{
    if (element)
        free(element);
    element = NULL;
    num = 0;
    array_size = 0;
}

// 0x437fc0 (List<Vertex *>), 0x438080 (List<PMVERT>), 0x438110 (List<PMTRI>)
template <class Type> void List<Type>::allocate(int s)
{
    Type *old;

    if (element) {
        old = (Type *)malloc(s * sizeof(Type));
        memset(old, 0, s * sizeof(Type));
        if (array_size > s)
            array_size = s;
        memcpy(old, element, array_size * sizeof(Type));
        free(element);
        element = old;
        array_size = s;
    } else {
        element = (Type *)malloc(s * sizeof(Type));
        array_size = s;
    }
}

// 0x438050
template <class Type> void List<Type>::DelIndex(int i)
{
    num--;
    while (i < num) {
        element[i] = element[i + 1];
        i++;
    }
}

// 0x4381b0
Vector normalize(Vector v)
{
    float d = magnitude(v);

    if (d == 0)
        d = 0.1f;
    v.x /= d;
    v.y /= d;
    v.z /= d;
    return v;
}

// 0x438240
void Triangle::ComputeNormal()
{
    Vector v0 = vertex[0]->position;
    Vector v1 = vertex[1]->position;
    Vector v2 = vertex[2]->position;

    normal = (v1 - v0) * (v2 - v1);
    if (magnitude(normal) == 0)
        return;
    normal = normalize(normal);
}

// 0x4383c0: the dot product of the normal and the normal that the
// triangle has when v moves to p.
float Triangle::NormalDotIfMoved(Vertex *v, Vector *p)
{
    Vector v0 = vertex[0]->position;
    Vector v1 = vertex[1]->position;
    Vector v2 = vertex[2]->position;
    Vector n;

    if (v == vertex[0])
        v0 = *p;
    else if (v == vertex[1])
        v1 = *p;
    else
        v2 = *p;
    n = (v1 - v0) * (v2 - v1);
    if (magnitude(n) == 0)
        return 0;
    n = normalize(n);
    return n ^ normal;
}

// 0x4385c0: how much the largest angle cosine of the triangle changes when
// v moves to p.
// near (1436 of 1569 bytes): retail reads the positions of the vertices
// again for the first edges, and keeps more copies on the stack.
float Triangle::AngleChangeIfMoved(Vertex *v, Vector *p)
{
    Vector p0 = vertex[0]->position;
    Vector p1 = vertex[1]->position;
    Vector p2 = vertex[2]->position;
    Vector e0 = normalize(p1 - p0);
    Vector e1 = normalize(p2 - p1);
    Vector e2 = normalize(p0 - p2);
    float before, after, d;

    before = -e2 ^ e0;
    d = -e0 ^ e1;
    if (before < d)
        before = d;
    d = -e1 ^ e2;
    if (before < d)
        before = d;
    if (v == vertex[0]) {
        p0 = *p;
        e0 = normalize(p1 - p0);
        e2 = normalize(p0 - p2);
    } else if (v == vertex[1]) {
        p1 = *p;
        e0 = normalize(p1 - p0);
        e1 = normalize(p2 - p1);
    } else {
        p2 = *p;
        e1 = normalize(p2 - p1);
        e2 = normalize(p0 - p2);
    }
    after = -e2 ^ e0;
    d = -e0 ^ e1;
    if (after < d)
        after = d;
    d = -e1 ^ e2;
    if (after < d)
        after = d;
    return after - before;
}

// 0x438bf0: TRUE if an edge of the vertex has only one triangle.
int Vertex::IsBorder()
{
    int i, j;

    for (i = 0; i < neighbor.num; i++) {
        int count = 0;
        for (j = 0; j < face.num; j++)
            if (face.element[j]->HasVertex(neighbor.element[i]))
                count++;
        if (count == 1)
            return 1;
    }
    return 0;
}

// 0x438c50: the vertex with the lowest cost below 900000, or NULL.
Vertex *MinimumCostEdge(void)
{
    Vertex *mn = g_Vertices.element[0];
    int found = 0;
    int i;

    for (i = 0; i < g_Vertices.num; i++) {
        if (g_Vertices.element[i]->objdist <= mn->objdist && g_Vertices.element[i]->objdist < 900000.0f) {
            mn = g_Vertices.element[i];
            found = 1;
        }
    }
    return found ? mn : NULL;
}

// 0x438d80: writes the triangles that are left as three indices each.
void PMeshGetTriangles(short *out)
{
    int i;

    for (i = 0; i < g_Triangles.num; i++) {
        out[i * 3] = g_Triangles.element[i]->vertex[0]->id;
        out[i * 3 + 1] = g_Triangles.element[i]->vertex[1]->id;
        out[i * 3 + 2] = g_Triangles.element[i]->vertex[2]->id;
    }
}

// 0x438de0
template <class Type> void List<Type>::Add(Type t)
{
    if (num == array_size)
        allocate(array_size ? array_size * 2 : 4);
    element[num++] = t;
}

// 0x438e20
template <class Type> void List<Type>::AddUnique(Type t)
{
    if (!Contains(t))
        Add(t);
}

// 0x438e40
template <class Type> List<Type>::List(int s)
{
    num = 0;
    array_size = 0;
    element = NULL;
    if (s)
        allocate(s);
}

// 0x438e70
template <class Type> void List<Type>::SetSize(int s)
{
    if (s == 0) {
        if (element)
            free(element);
        element = NULL;
        array_size = 0;
    } else {
        allocate(s);
    }
    num = s;
}

// 0x438eb0
template <class Type> void List<Type>::Remove(Type t)
{
    int i;

    for (i = 0; i < num; i++)
        if (element[i] == t)
            break;
    if (i == num)
        return;
    DelIndex(i);
}

// 0x438fe0
Triangle::Triangle(Vertex *v0, Vertex *v1, Vertex *v2)
{
    int i, j;

    vertex[0] = v0;
    vertex[1] = v1;
    vertex[2] = v2;
    ComputeNormal();
    g_Triangles.Add(this);
    for (i = 0; i < 3; i++) {
        vertex[i]->face.Add(this);
        for (j = 0; j < 3; j++)
            if (i != j)
                vertex[i]->neighbor.AddUnique(vertex[j]);
    }
}

// 0x439060
Vertex::Vertex(Vector v, int _id)
{
    position = v;
    id = _id;
    unused10 = 0;
    g_Vertices.Add(this);
}

// 0x4390c0
Vertex::~Vertex()
{
    if (g_PMeshClearing) {
        face.Clear();
        neighbor.Clear();
        g_Vertices.Remove(this);
        return;
    }
    while (neighbor.num) {
        neighbor.element[0]->neighbor.Remove(this);
        neighbor.Remove(neighbor.element[0]);
    }
    g_Vertices.Remove(this);
}

// 0x439130
void Vertex::RemoveIfNonNeighbor(Vertex *n)
{
    int i;

    if (!neighbor.Contains(n))
        return;
    for (i = 0; i < face.num; i++)
        if (face.element[i]->HasVertex(n))
            return;
    neighbor.Remove(n);
}

// 0x439180
// near: only the stack slots of change, mindot and mincurv differ (retail
// 0x40, 0x48, 0x3c). Tried: each order of their declarations, mincurv in
// the loop, other names.
float ComputeEdgeCollapseCost(Vertex *u, Vertex *v)
{
    int i, j;
    float edgelength = magnitude(v->position - u->position);
    float curvature = 0.01f;
    float change, mindot, mincurv, c;
    List<Triangle *> sides;
    BOOL ok;

    for (i = 0; i < u->face.num; i++)
        if (u->face.element[i]->HasVertex(v))
            sides.Add(u->face.element[i]);
    change = 0;
    mindot = 1.0f;
    for (i = 0; i < u->face.num; i++) {
        mincurv = 1.0f;
        for (j = 0; j < sides.num; j++) {
            float dotprod = u->face.element[i]->normal ^ sides.element[j]->normal;
            mincurv = min(mincurv, (1.0f - dotprod) / 2.0f);
        }
        curvature = max(curvature, mincurv);
        if (!u->face.element[i]->HasVertex(v)) {
            c = u->face.element[i]->AngleChangeIfMoved(u, &v->position) * 0.01f + 1.0f;
            change = max(change, c);
            c = u->face.element[i]->NormalDotIfMoved(u, &v->position);
            if (c < mindot)
                mindot = c;
        }
    }
    curvature = change * curvature;
    if (mindot < 0.5f)
        curvature = 1.0f;
    if (u->IsBorder()) {
        if (!g_PMeshBorders || !v->IsBorder()) {
            curvature = 999999.0f;
        } else {
            ok = FALSE;
            for (i = 0; i < u->neighbor.num; i++) {
                if (u->neighbor.element[i] != v && u->neighbor.element[i]->IsBorder()) {
                    Vector a = normalize(v->position - u->position);
                    Vector b = normalize(u->neighbor.element[i]->position - u->position);
                    if ((a ^ b) > 0.999)
                        ok = TRUE;
                }
            }
            if (!ok)
                curvature = 999999.0f;
        }
    }
    if (curvature > 900000.0f)
        return curvature;
    return curvature * edgelength;
}

// 0x4395e0
void ComputeEdgeCostAtVertex(Vertex *v)
{
    int i;
    float dist;

    v->collapse = NULL;
    if (v->neighbor.num == 0) {
        v->objdist = -0.01f;
        return;
    }
    v->objdist = 1000000.0f;
    for (i = 0; i < v->neighbor.num; i++) {
        dist = ComputeEdgeCollapseCost(v, v->neighbor.element[i]);
        if (dist < v->objdist) {
            v->collapse = v->neighbor.element[i];
            v->objdist = dist;
        }
    }
}

// 0x439650
void ComputeAllEdgeCollapseCosts(void)
{
    int i;

    for (i = 0; i < g_Vertices.num; i++)
        ComputeEdgeCostAtVertex(g_Vertices.element[i]);
}

// 0x439680
void AddVertex(List<PMVERT> &vert)
{
    int i;

    g_Vertices.SetSize(vert.num);
    g_Vertices.num = 0;
    for (i = 0; i < vert.num; i++)
        new Vertex(vert.element[i].p, i);
}

// 0x4396f0
void AddFaces(List<PMTRI> &tri)
{
    int i;

    g_Triangles.SetSize(tri.num);
    g_Triangles.num = 0;
    for (i = 0; i < tri.num; i++)
        new Triangle(g_Vertices.element[tri.element[i].v[0]], g_Vertices.element[tri.element[i].v[1]], g_Vertices.element[tri.element[i].v[2]]);
}

// 0x439760: makes the mesh; returns the number of vertices.
int PMeshInit(List<PMVERT> &vert, List<PMTRI> &tri, int borders)
{
    g_PMeshBorders = borders;
    g_PMeshClearing = 1;
    g_Triangles.Clear();
    g_Vertices.Clear();
    g_PMeshClearing = 0;
    AddVertex(vert);
    AddFaces(tri);
    ComputeAllEdgeCollapseCosts();
    return g_Vertices.num;
}

// 0x4397c0: makes the mesh from arrays of points (with a stride) and of
// triangles.
int PMeshCreate(float *verts, int nverts, int stride, unsigned short *tris, int ntris)
{
    List<PMVERT> vert;
    List<PMTRI> tri;
    PMVERT pv;
    PMTRI pt;
    int i, n;

    for (i = 0; i < nverts; i++) {
        pv.p.x = verts[0];
        pv.p.y = verts[1];
        pv.p.z = verts[2];
        vert.Add(pv);
        verts = (float *)((char *)verts + stride);
    }
    for (i = 0; i < ntris; i++) {
        pt.v[0] = tris[i * 3];
        pt.v[1] = tris[i * 3 + 1];
        pt.v[2] = tris[i * 3 + 2];
        tri.Add(pt);
    }
    n = PMeshInit(vert, tri, 0);
    return n;
}

// 0x4398a0
Triangle::~Triangle()
{
    int i, i2;

    if (g_PMeshClearing) {
        g_Triangles.Remove(this);
        return;
    }
    for (i = 0; i < 3; i++)
        if (vertex[i])
            vertex[i]->face.Remove(this);
    g_Triangles.Remove(this);
    for (i = 0; i < 3; i++) {
        i2 = (i + 1) % 3;
        if (!vertex[i] || !vertex[i2])
            continue;
        vertex[i]->RemoveIfNonNeighbor(vertex[i2]);
        vertex[i2]->RemoveIfNonNeighbor(vertex[i]);
    }
}

// 0x439920
void Triangle::ReplaceVertex(Vertex *vold, Vertex *vnew)
{
    int i, j;

    if (vold == vertex[0])
        vertex[0] = vnew;
    else if (vold == vertex[1])
        vertex[1] = vnew;
    else
        vertex[2] = vnew;
    vold->face.Remove(this);
    vnew->face.Add(this);
    for (i = 0; i < 3; i++) {
        vold->RemoveIfNonNeighbor(vertex[i]);
        vertex[i]->RemoveIfNonNeighbor(vold);
    }
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            if (i != j)
                vertex[i]->neighbor.AddUnique(vertex[j]);
    ComputeNormal();
}

// 0x4399a0
void Collapse(Vertex *u, Vertex *v)
{
    int i;

    if (!v) {
        if (u) {
            u->Vertex::~Vertex();
            operator delete(u);
        }
        return;
    }
    List<Vertex *> tmp;
    for (i = 0; i < u->neighbor.num; i++)
        tmp.Add(u->neighbor.element[i]);
    for (i = u->face.num - 1; i >= 0; i--) {
        Triangle *t = u->face.element[i];
        if (t->HasVertex(v) && t) {
            t->Triangle::~Triangle();
            operator delete(t);
        }
    }
    for (i = u->face.num - 1; i >= 0; i--)
        u->face.element[i]->ReplaceVertex(u, v);
    u->Vertex::~Vertex();
    operator delete(u);
    for (i = 0; i < tmp.num; i++)
        ComputeEdgeCostAtVertex(tmp.element[i]);
}

// 0x439aa0: collapses edges until n vertices are left, or no edge can go.
void PMeshReduce(int n)
{
    Vertex *mn;
    int fails = 0;

    while (g_Vertices.num > n && fails < 10) {
        mn = MinimumCostEdge();
        if (mn && mn->collapse)
            Collapse(mn, mn->collapse);
        else
            fails++;
    }
}
