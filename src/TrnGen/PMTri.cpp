// PMTri.cpp : the progressive mesh's triangles and vertices (the retail code
// at 0x4070b0..0x408780), Melax's in his order. Compiled with VC6 RTM, /G6,
// without the precompiled header (build.mk, .dsp).
//

#include <math.h>
#include "PMesh.h"

List<Vertex *> vertices;
List<Triangle *> triangles;

// Set while ProgressiveMesh frees the lists of the last mesh: a triangle
// then only leaves the list of triangles
int g_bClearing;

Triangle::Triangle(Vertex *v0, Vertex *v1, Vertex *v2)
{
	vertex[0] = v0;
	vertex[1] = v1;
	vertex[2] = v2;
	ComputeNormal();
	triangles.Add(this);
	for (int i = 0; i < 3; i++) {
		vertex[i]->face.Add(this);
		for (int j = 0; j < 3; j++)
			if (i != j)
				vertex[i]->neighbor.AddUnique(vertex[j]);
	}
}

Triangle::~Triangle()
{
	int i;

	if (g_bClearing) {
		triangles.Remove(this);
		return;
	}
	for (i = 0; i < 3; i++)
		if (vertex[i])
			vertex[i]->face.Remove(this);
	triangles.Remove(this);
	for (i = 0; i < 3; i++) {
		int i2 = (i + 1) % 3;
		if (!vertex[i] || !vertex[i2])
			continue;
		vertex[i]->RemoveIfNonNeighbor(vertex[i2]);
		vertex[i2]->RemoveIfNonNeighbor(vertex[i]);
	}
}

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

// The cosine between the normal and the normal that the triangle gets when
// vold moves to vnew (0 if the triangle then has no area)
float Triangle::NormalChange(Vertex *vold, Vertex *vnew)
{
	Vector v0 = vertex[0]->position;
	Vector v1 = vertex[1]->position;
	Vector v2 = vertex[2]->position;
	Vector n;

	if (vold == vertex[0])
		v0 = vnew->position;
	else if (vold == vertex[1])
		v1 = vnew->position;
	else
		v2 = vnew->position;
	n = (v1 - v0) * (v2 - v1);
	if (magnitude(n) == 0)
		return 0;
	return normalize(n) ^ normal;
}

// The largest difference of two corners on one axis when vold moves to vnew
float Triangle::Extent(Vertex *vold, Vertex *vnew)
{
	Vector v0 = vertex[0]->position;
	Vector v1 = vertex[1]->position;
	Vector v2 = vertex[2]->position;
	float m = 0;
	float d;

	if (vold == vertex[0])
		v0 = vnew->position;
	else if (vold == vertex[1])
		v1 = vnew->position;
	else
		v2 = vnew->position;
	d = (float)fabs(v0.x - v1.x);
	if (d > m)
		m = d;
	d = (float)fabs(v1.x - v2.x);
	if (d > m)
		m = d;
	d = (float)fabs(v2.x - v0.x);
	if (d > m)
		m = d;
	d = (float)fabs(v0.y - v1.y);
	if (d > m)
		m = d;
	d = (float)fabs(v1.y - v2.y);
	if (d > m)
		m = d;
	d = (float)fabs(v2.y - v0.y);
	if (d > m)
		m = d;
	d = (float)fabs(v0.z - v1.z);
	if (d > m)
		m = d;
	d = (float)fabs(v1.z - v2.z);
	if (d > m)
		m = d;
	d = (float)fabs(v2.z - v0.z);
	if (d > m)
		m = d;
	return m;
}

// How much the sharpest corner gets sharper when vold moves to vnew: the
// difference of the cubes of the largest corner cosines, with the heights
// scaled by a quarter
float Triangle::AngleChange(Vertex *vold, Vertex *vnew)
{
	Vector p0 = vertex[0]->position;
	Vector p1 = vertex[1]->position;
	Vector p2 = vertex[2]->position;
	Vector e0, e1, e2;
	float before, after, d;

	p0.y *= 0.25f;
	p1.y *= 0.25f;
	p2.y *= 0.25f;
	e0 = normalize(p1 - p0);
	e1 = normalize(p2 - p1);
	e2 = normalize(p0 - p2);
	before = e0 ^ -e2;
	d = e1 ^ -e0;
	if (d > before)
		before = d;
	d = e2 ^ -e1;
	if (d > before)
		before = d;
	if (vold == vertex[0]) {
		p0 = vnew->position;
		p0.y *= 0.25f;
		e0 = normalize(p1 - p0);
		e2 = normalize(p0 - p2);
	} else if (vold == vertex[1]) {
		p1 = vnew->position;
		p1.y *= 0.25f;
		e0 = normalize(p1 - p0);
		e1 = normalize(p2 - p1);
	} else {
		p2 = vnew->position;
		p2.y *= 0.25f;
		e1 = normalize(p2 - p1);
		e2 = normalize(p0 - p2);
	}
	after = e0 ^ -e2;
	d = e1 ^ -e0;
	if (d > after)
		after = d;
	d = e2 ^ -e1;
	if (d > after)
		after = d;
	return after * after * after - before * before * before;
}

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

Vertex::Vertex(Vector v, int _id) throw()
{
	position = v;
	id = _id;
	vertices.Add(this);
}

// dfsrc: retail inlines every List::Remove here but the last one, whose
// DelIndex it calls out of line (0x40a2b0): VC6 stops inlining when the
// function has grown to a limit. The source that the retail build had
// here is not known. A Remove that is never compiled in makes the
// function reach the same limit at the same call, and gives the retail
// code (with the exception frame that the out-of-line call needs).
#define PM_CHECKS 0

Vertex::~Vertex()
{
	if (g_bClearing) {
		if (PM_CHECKS)
			face.Remove(NULL);
		face.Clear();
		neighbor.Clear();
		vertices.Remove(this);
	} else {
		while (neighbor.num) {
			neighbor[0]->neighbor.Remove(this);
			neighbor.Remove(neighbor[0]);
		}
		vertices.Remove(this);
	}
}

void Vertex::RemoveIfNonNeighbor(Vertex *n)
{
	if (!neighbor.Contains(n))
		return;
	for (int i = 0; i < face.num; i++)
		if (face[i]->HasVertex(n))
			return;
	neighbor.Remove(n);
}

// 1 if an edge to a neighbour is on one triangle only
int Vertex::IsBorder()
{
	int i, j;

	for (i = 0; i < neighbor.num; i++) {
		int count = 0;
		for (j = 0; j < face.num; j++)
			if (face[j]->HasVertex(neighbor[i]))
				count++;
		if (count == 1)
			return 1;
	}
	return 0;
}
