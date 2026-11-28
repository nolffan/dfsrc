// Mesh.cpp : a triangle mesh, which a sector of the terrain is simplified as
// (the retail code at 0x4070b0..0x40a370), with 16 levels of detail.
// Compiled with VC6 RTM, /G6, without the precompiled header (build.mk, .dsp).
//

#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "Mesh.h"

float g_fSimplify = 0.01f;

CMesh *CMesh::s_pList;

CMesh::CMesh()
{
	memset(this, 0, sizeof(CMesh));
	m_pNext = s_pList;
	s_pList = this;
}

CMesh::~CMesh()
{
	CMesh *mesh;
	int i;

	if (m_pVerts != NULL)
		free(m_pVerts);
	if (m_pTris != NULL)
		free(m_pTris);
	m_pVerts = NULL;
	m_pTris = NULL;
	for (i = 0; i < 16; i++) {
		if (m_Levels[i].pTris != NULL)
			free(m_Levels[i].pTris);
		if (m_Levels[i].pIndices != NULL)
			free(m_Levels[i].pIndices);
		m_Levels[i].pTris = NULL;
		m_Levels[i].pIndices = NULL;
	}
	if (m_pUnknown28 != NULL) {
		delete m_pUnknown28;
		m_pUnknown28 = NULL;
	}
	if (s_pList == this) {
		s_pList = m_pNext;
		return;
	}
	for (mesh = s_pList; mesh != NULL; mesh = mesh->m_pNext)
		if (mesh->m_pNext == this)
			mesh->m_pNext = m_pNext;
}

int CMesh::Alloc(int nVerts, int nTris)
{
	if (nVerts != -1) {
		m_pVerts = (MESHVERT *)realloc(m_pVerts, nVerts * sizeof(MESHVERT));
		m_nMaxVerts = nVerts;
	}
	if (nTris != -1) {
		m_pTris = (MESHTRI *)realloc(m_pTris, nTris * sizeof(MESHTRI));
		m_nMaxTris = nTris;
	}
	if (m_pVerts != NULL && m_pTris != NULL)
		return 0;
	return -1;
}

int CMesh::SetVert(int i, MESHVERT *vert)
{
	if (m_pVerts == NULL || i >= m_nMaxVerts) {
		m_pVerts = (MESHVERT *)realloc(m_pVerts, (i + 1) * sizeof(MESHVERT));
		m_nMaxVerts = i + 1;
	}
	if (m_pVerts == NULL)
		return -1;
	m_pVerts[i] = *vert;
	if (i + 1 > m_nVerts)
		m_nVerts = i + 1;
	return 0;
}

int CMesh::SetTri(int i, int a, int b, int c)
{
	if (m_pTris == NULL || i >= m_nMaxTris) {
		m_pTris = (MESHTRI *)realloc(m_pTris, (i + 1) * sizeof(MESHTRI));
		m_nMaxTris = i + 1;
	}
	if (m_pTris == NULL)
		return -1;
	m_pTris[i].a = (WORD)a;
	m_pTris[i].b = (WORD)b;
	m_pTris[i].c = (WORD)c;
	if (i + 1 > m_nTris)
		m_nTris = i + 1;
	return 0;
}

void CMesh::Prepare()
{
}

void CMesh::Simplify(int maxVerts, int minVerts, float a, float b)
{
}

// Appends a level of another mesh: its vertices and its triangles
int CMesh::Add(CMesh *mesh, int level)
{
	int nTris = m_nTris;
	MESHLEVEL *l = &mesh->m_Levels[level];
	int nVerts = m_nVerts;
	int i;

	Alloc(m_nVerts + l->nVerts, m_nTris + l->nTris);
	for (i = 0; i < l->nVerts; i++)
		SetVert(nVerts + i, &mesh->m_pVerts[i]);
	for (i = 0; i < l->nTris; i++)
		SetTri(nTris + i, l->pTris[i].a + nVerts, l->pTris[i].b + nVerts,
			   l->pTris[i].c + nVerts);
	return 0;
}

// Appends a level of another mesh, as one vertex each vertex of it that this
// mesh does not have already (RETAIL_BUGS.md: the normals are compared with
// the wrong vertex)
int CMesh::Merge(CMesh *mesh, int level)
{
	int nTris = m_nTris;
	MESHLEVEL *l = &mesh->m_Levels[level];
	int nVerts;
	int *remap;
	int i, j;

	Alloc(m_nVerts + l->nVerts, m_nTris + l->nTris);
	nVerts = m_nVerts;
	remap = new int[l->nVerts];
	for (i = 0; i < l->nVerts; i++) {
		remap[i] = -1;
		for (j = 0; j < m_nVerts; j++)
			if (mesh->m_pVerts[i].x == m_pVerts[j].x &&
				mesh->m_pVerts[i].y == m_pVerts[j].y &&
				mesh->m_pVerts[i].z == m_pVerts[j].z &&
				mesh->m_pVerts[i].u == m_pVerts[j].u &&
				mesh->m_pVerts[i].v == m_pVerts[j].v &&
				mesh->m_pVerts[i].u2 == m_pVerts[j].u2 &&
				mesh->m_pVerts[i].v2 == m_pVerts[j].v2 &&
				mesh->m_pVerts[i].nx == m_pVerts[i].nx &&
				mesh->m_pVerts[i].ny == m_pVerts[i].ny &&
				mesh->m_pVerts[i].nz == m_pVerts[i].nz)
				remap[i] = j;
		if (remap[i] == -1) {
			remap[i] = nVerts;
			m_pVerts[nVerts] = mesh->m_pVerts[i];
			nVerts++;
		}
	}
	if (nVerts > m_nVerts)
		m_nVerts = nVerts;
	Alloc(nVerts, -1);
	for (i = 0; i < l->nTris; i++)
		SetTri(nTris + i, remap[l->pTris[i].a], remap[l->pTris[i].b], remap[l->pTris[i].c]);
	delete remap;
	return 0;
}

int CMesh::SetLevelTris(int level, MESHTRI *tris, int count)
{
	MESHLEVEL *l = &m_Levels[level];

	l->pTris = (MESHTRI *)realloc(l->pTris, count * sizeof(MESHTRI));
	memcpy(l->pTris, tris, count * sizeof(MESHTRI));
	l->nTris = count;
	return 0;
}

int CMesh::SetLevelIndices(int level, WORD *indices, int count)
{
	m_Levels[level].pIndices = (WORD *)realloc(m_Levels[level].pIndices, count * sizeof(WORD));
	memcpy(m_Levels[level].pIndices, indices, count * sizeof(WORD));
	m_Levels[level].nIndices = count;
	return 0;
}

CIntArray::~CIntArray()
{
	if (m_pData != NULL)
		free(m_pData);
	m_pData = NULL;
	m_nCount = 0;
	m_nSize = 0;
}

void CIntArray::RemoveAt(int i)
{
	m_nCount--;
	for (; i < m_nCount; i++)
		m_pData[i] = m_pData[i + 1];
}

void CIntArray::SetSize(int size)
{
	int *data;

	if (m_pData != NULL) {
		data = (int *)malloc(size * sizeof(int));
		memset(data, 0, size * sizeof(int));
		if (m_nSize > size)
			m_nSize = size;
		memcpy(data, m_pData, m_nSize * sizeof(int));
		free(m_pData);
		m_pData = data;
		m_nSize = size;
	} else {
		m_pData = (int *)malloc(size * sizeof(int));
		m_nSize = size;
	}
}
