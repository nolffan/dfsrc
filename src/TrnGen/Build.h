// Build.h : the build of a terrain, which runs in a thread of its own
//

#if !defined(AFX_BUILD_H__TRNGEN__INCLUDED_)
#define AFX_BUILD_H__TRNGEN__INCLUDED_

struct BUILDINFO
{
	CString m_Path;
	CString m_DepthMap;
	CTime m_DepthMapTime;		// sector meshes older than this are built again
	CString m_Output;
	CString m_TerrainName;
	CString m_Creator;
	CString m_User;
	int m_SectorSize;
	int m_TileSize;
	int m_bBuilding;
	int m_LockTopLeft[2];
	int m_LockTopRight[2];
	int m_LockBottomLeft[2];
	int m_LockBottomRight[2];
};

extern BUILDINFO g_Build;
extern int g_bStopBuild;
extern char g_szPath[260];

// What a build stage reports its progress in: a bar and a status box of the
// dialog
struct PROGRESS
{
	CProgressCtrl *pProgress;
	CEdit *pStatus;
};

class CMesh;

// A sector of the quadtree that the depth map is built in
class CQuad
{
public:
	CQuad(int size, int tileSize, int x, int y);
	CQuad(int size, int x, int y);
	~CQuad();
	int Load();
	void Save();
	void Rasterize();
	void Build(int mapSize);

	int m_bLeaf;
	int m_nDepth;
	int m_x;
	int m_y;
	int m_nSize;
	CQuad *m_pChild[4];
	CMesh *m_pMesh;
};

UINT BuildThread(LPVOID pParam);
int NumBits(unsigned int n);
void ExportCPT(CString path, CString ext, CString output, int sectorSize, int tileSize, PROGRESS *progress);
void ConvertToStrips(CString path, int sectorSize, int tileSize, PROGRESS *progress);
void TriangulateDepthMap(BUILDINFO *build, WORD *heights, int size, CTime time);
void BuildLOD(int sectorSize, int tileSize, PROGRESS *progress);

// The .cpt file's header
struct CPTHEADER
{
	DWORD dwMagic;			// "CPT1"
	WORD wSize;				// the terrain's size (the largest sector's)
	WORD wLevels;			// the levels of the quadtree
	DWORD dwReserved[2];
	char szName[64];
	char szCreator[64];
	char szUser[16];
};

// A .tml or .tms file's header
struct TPMHEADER
{
	DWORD dwMagic;			// "TPM1"
	WORD wX;
	WORD wY;
	WORD wVerts;
	WORD wPad;
};

// A sector's mesh in a .tml (triangle lists) or .tms (strips) file: "TPM1"
struct TPMGROUP
{
	WORD *pIndices;
	int nIndices;
	WORD wRange;			// the indices are below it
	WORD wFlags;			// 1: a triangle list, 2: strips
};

struct TPMVERT
{
	WORD x;
	WORD y;
};

class CTpm
{
public:
	CTpm();
	~CTpm();
	void Encrypt(void *buf, int len);
	void Decrypt(void *buf, int len);
	void Read(HFILE file, void *data, int size);
	void Write(HFILE file, void *data, int size);
	BYTE *Pack8(WORD *indices, int count, int *size);
	DWORD *Pack10(WORD *indices, int count, int *size);
	int Load(char *filename);
	void Save(char *filename);
	void Optimise();
	void Strip();
	CTpm(CMesh *mesh);
	void ToMesh(CMesh *mesh, WORD *heights, DWORD color, int flags);

	WORD m_x;
	WORD m_y;
	TPMVERT *m_pVerts;		// from m_x and m_y
	int m_nVerts;
	TPMGROUP m_Groups[16];
};
void Log(char *text);

#endif // !defined(AFX_BUILD_H__TRNGEN__INCLUDED_)
