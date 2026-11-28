// PMesh.h : the progressive mesh, Stan Melax's polygon reduction ("A Simple,
// Fast, and Effective Polygon Reduction Algorithm", Game Developer, 1998)
// as NovaLogic adapted it: the lists are file globals, a list is freed with
// free(), and the reduction stops at a cost or a vertex count. CMesh::Simplify
// uses it. (The retail code at 0x4070b0..0x4091d0, in three files:
// PMTri.cpp, PMCost.cpp and the start of Mesh.cpp.)
//

#if !defined(AFX_PMESH_H__TRNGEN__INCLUDED_)
#define AFX_PMESH_H__TRNGEN__INCLUDED_

#include <windows.h>
#include <stdlib.h>
#include <string.h>

class Vector
{
public:
	Vector(float _x = 0.0f, float _y = 0.0f, float _z = 0.0f)
	{
		x = _x;
		y = _y;
		z = _z;
	}

	float x, y, z;
};

// Melax's list: element, num, array_size
template <class Type> class List
{
public:
	List()
	{
		num = 0;
		array_size = 0;
		element = NULL;
	}
	~List()
	{
		if (element != NULL)
			free(element);
		element = NULL;
		num = 0;
		array_size = 0;
	}
	void allocate(int s)
	{
		Type *e;

		if (element != NULL) {
			e = (Type *)malloc(s * sizeof(Type));
			memset(e, 0, s * sizeof(Type));
			if (array_size > s)
				array_size = s;
			memcpy(e, element, array_size * sizeof(Type));
			free(element);
			element = e;
			array_size = s;
		} else {
			element = (Type *)malloc(s * sizeof(Type));
			array_size = s;
		}
	}
	void Clear()
	{
		if (element != NULL)
			free(element);
		element = NULL;
		num = 0;
		array_size = 0;
	}
	void SetSize(int s)
	{
		if (s == 0) {
			if (element != NULL)
				free(element);
			element = NULL;
			array_size = 0;
		} else
			allocate(s);
		num = 0;
	}
	void Add(Type t)
	{
		if (num == array_size)
			allocate(array_size ? array_size * 2 : 4);
		element[num++] = t;
	}
	void DelIndex(int i)
	{
		num--;
		for (; i < num; i++)
			element[i] = element[i + 1];
	}
	Type &operator[](int i)
	{
		return element[i];
	}

	Type *element;
	int num;
	int array_size;
};

class Triangle;
class Vertex;

class Triangle
{
public:
	Triangle(Vertex *v0, Vertex *v1, Vertex *v2);
	~Triangle();
	void ComputeNormal();
	void ReplaceVertex(Vertex *vold, Vertex *vnew);
	int HasVertex(Vertex *v)
	{
		return v == vertex[0] || v == vertex[1] || v == vertex[2];
	}

	Vertex *vertex[3];			// +0
	Vector normal;				// +0xc
};

class Vertex
{
public:
	Vertex(Vector v, int _id) throw();
	~Vertex();
	void RemoveIfNonNeighbor(Vertex *n);

	Vector position;			// +0
	int id;						// +0xc
	List<Vertex *> neighbor;	// +0x10
	List<Triangle *> face;		// +0x1c
	float objdist;				// +0x28: the cost of the cheapest collapse
	float objdist2;				// +0x2c: the cost the reduction stops at
	Vertex *collapse;			// +0x30: the vertex to collapse to
};

struct tridata
{
	int v[3];
};

extern List<Vertex *> vertices;
extern List<Triangle *> triangles;

float ComputeEdgeCollapseCost(Vertex *u, Vertex *v);
void ComputeEdgeCostAtVertex(Vertex *v);
void ComputeAllEdgeCollapseCosts();
void Collapse(Vertex *u, Vertex *v);
void AddVertex(List<Vector> &vert);
void AddFaces(List<tridata> &tri);
Vertex *MinimumCostEdge();
int ProgressiveMesh(List<Vector> &vert, List<tridata> &tri, int unknown);
void ReduceByCost(int n, float cost);
void ReduceTo(int n);

#endif // !defined(AFX_PMESH_H__TRNGEN__INCLUDED_)
