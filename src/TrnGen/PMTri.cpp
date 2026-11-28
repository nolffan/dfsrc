// PMTri.cpp : the progressive mesh's triangles and vertices (the retail code
// at 0x4070b0..0x408780): not reconstructed yet
//

#include "PMesh.h"

List<Vertex *> vertices;
List<Triangle *> triangles;

Triangle::Triangle(Vertex *v0, Vertex *v1, Vertex *v2)
{
}

Triangle::~Triangle()
{
}

void Triangle::ComputeNormal()
{
}

void Triangle::ReplaceVertex(Vertex *vold, Vertex *vnew)
{
}

Vertex::Vertex(Vector v, int _id) throw()
{
	position = v;
	id = _id;
	vertices.Add(this);
}

Vertex::~Vertex()
{
}

void Vertex::RemoveIfNonNeighbor(Vertex *n)
{
}
