// Mesh.h : a triangle mesh, which a sector of the terrain is simplified as,
// with 16 levels of detail (the retail code at 0x4070b0..0x40a370)
//

#if !defined(AFX_MESH_H__TRNGEN__INCLUDED_)
#define AFX_MESH_H__TRNGEN__INCLUDED_

// A vertex: its position (x and z on the terrain, y the height), its
// normal, and two sets of texture coordinates
struct MESHVERT
{
	float x, y, z;
	float nx, ny, nz;
	float u, v;
	float u2, v2;
};

struct MESHTRI
{
	WORD a, b, c;
};

// One level of detail: its triangles, its index list, its vertex count
struct MESHLEVEL
{
	MESHTRI *pTris;				// +0
	int nTris;					// +4
	WORD *pIndices;				// +8
	int nIndices;				// +0xc
	int nVerts;					// +0x10
	int nUnknown14;
	int nUnknown18;
};

extern float g_fSimplify;

class CMesh
{
public:
	CMesh();
	~CMesh();
	int Alloc(int nVerts, int nTris);
	int SetVert(int i, MESHVERT *vert);
	int SetTri(int i, WORD a, WORD b, WORD c);
	void Prepare();
	void Simplify(int maxVerts, int minVerts, float a, float b);
	void Add(CMesh *mesh, int flags);
	void Merge(CMesh *mesh, int flags);
	int SetLevelTris(int level, MESHTRI *tris, int count);
	int SetLevelIndices(int level, WORD *indices, int count);

	int m_nVerts;				// +0
	int m_nTris;				// +4
	int m_nMaxVerts;			// +8
	int m_nMaxTris;				// +0xc
	CMesh *m_pNext;				// +0x10: the list of every mesh (s_pList)
	int m_Unknown14[3];
	MESHVERT *m_pVerts;			// +0x20
	MESHTRI *m_pTris;			// +0x24
	BYTE *m_pUnknown28;			// +0x28
	MESHLEVEL m_Levels[16];		// +0x2c

	static CMesh *s_pList;
};

// A growing array of ints (the simplification's lists)
class CIntArray
{
public:
	~CIntArray();
	void RemoveAt(int i);
	void SetSize(int size);

	int *m_pData;
	int m_nCount;
	int m_nSize;
};

#endif // !defined(AFX_MESH_H__TRNGEN__INCLUDED_)
