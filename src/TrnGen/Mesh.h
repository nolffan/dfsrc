// Mesh.h : a triangle mesh, which a sector of the terrain is simplified as
// (the retail code at 0x4070b0..0x40a430, not reconstructed yet: only what
// the build stages use of it)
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

extern float g_fSimplify;

class CMesh
{
public:
	CMesh();
	~CMesh();
	void Alloc(int nVerts, int nTris);
	void SetVert(int i, MESHVERT *vert);
	void SetTri(int i, WORD a, WORD b, WORD c);
	void Prepare();
	void Simplify(int maxVerts, int minVerts, float a, float b);
	void Add(CMesh *mesh, int flags);
	void Merge(CMesh *mesh, int flags);

	int m_nVerts;
	BYTE m_Unknown04[0x1c];
	MESHVERT *m_pVerts;			// +0x20
	BYTE m_Unknown24[0x8];
	MESHTRI *m_pTris;			// +0x2c
	int m_nTris;				// +0x30
	BYTE m_Unknown34[0x8];
	int m_nMinVerts;			// +0x3c
	BYTE m_Unknown40[0x1a0];
	int m_nCurVerts;			// +0x1e0
	BYTE m_Unknown1e4[0x8];
};

#endif // !defined(AFX_MESH_H__TRNGEN__INCLUDED_)
