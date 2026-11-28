// Mesh.cpp : a triangle mesh, which a sector of the terrain is simplified as
// (the retail code at 0x4070b0..0x40a430: not reconstructed yet)
//

#include "stdafx.h"
#include "Mesh.h"

float g_fSimplify = 0.01f;

CMesh::CMesh()
{
	memset(this, 0, sizeof(CMesh));
}

CMesh::~CMesh()
{
}

void CMesh::Alloc(int nVerts, int nTris)
{
}

void CMesh::SetVert(int i, MESHVERT *vert)
{
}

void CMesh::SetTri(int i, WORD a, WORD b, WORD c)
{
}

void CMesh::Prepare()
{
}

void CMesh::Simplify(int maxVerts, int minVerts, float a, float b)
{
}

void CMesh::Add(CMesh *mesh, int flags)
{
}

void CMesh::Merge(CMesh *mesh, int flags)
{
}
