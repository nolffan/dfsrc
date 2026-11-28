// Build.cpp : the build of a terrain, which runs in a thread of its own
//

#include "stdafx.h"
#include "TrnGen.h"
#include "TrnGenDlg.h"
#include "Build.h"
#include "BitStream.h"
#include "Mesh.h"
#include "TriStrip.h"

BUILDINFO g_Build;
char g_szOutput[260];
char g_szExt[260];
char g_szPath[260];
int g_nBuilt;
CQuad *g_pRoot;
PROGRESS g_Progress;

UINT BuildThread(LPVOID pParam)
{
	CTrnGenDlg *pDlg = (CTrnGenDlg *)pParam;
	CFile file;
	CFileException e;
	CFileStatus status;
	BYTE *data;
	WORD *heights;
	WORD *p;
	int x;
	int y;
	PROGRESS progress;

	g_Build.m_bBuilding = 1;
	if (file.Open(g_Build.m_DepthMap, CFile::modeRead | CFile::shareDenyNone | CFile::typeBinary, &e) == FALSE)
	{
		pDlg->AddLog("Error:  Could not open Input file");
		g_Build.m_bBuilding = 0;
		return -1;
	}
	file.GetStatus(status);
	data = new BYTE[status.m_size];
	file.Read(data, status.m_size);
	file.Close();
	g_Build.m_DepthMapTime = status.m_mtime;

	// the depth map, 1024 x 1024 bytes, as heights: each the sum of a 2 x 2
	// block of it (wrapping at the edges), times 32
	heights = new WORD[1024 * 1024];
	p = heights;
	for (y = 0; y < 1024; y++)
		for (x = 0; x < 1024; x++)
			*p++ = (WORD)((data[((y & 0x3ff) << 10) + (x & 0x3ff)] + data[(((y + 1) & 0x3ff) << 10) + (x & 0x3ff)]
				+ data[((y & 0x3ff) << 10) + ((x + 1) & 0x3ff)] + data[(((y + 1) & 0x3ff) << 10) + ((x + 1) & 0x3ff)]) << 5);

	pDlg->AddLog("Triangulating Depth Map");
	TriangulateDepthMap(&g_Build, heights, 1024, g_Build.m_DepthMapTime);
	progress.pProgress = &pDlg->m_Progress1;
	progress.pStatus = &pDlg->m_Status1;
	BuildLOD(g_Build.m_SectorSize, g_Build.m_TileSize, &progress);
	if (g_bStopBuild)
	{
		pDlg->AddLog("Build Stopped");
		g_Build.m_bBuilding = 0;
		return -1;
	}

	pDlg->AddLog("Exporting CPT");
	progress.pProgress = &pDlg->m_Progress2;
	progress.pStatus = &pDlg->m_Status2;
	ExportCPT(g_Build.m_Path, "tml", g_Build.m_Output, g_Build.m_SectorSize, g_Build.m_TileSize, &progress);
	if (g_bStopBuild)
	{
		pDlg->AddLog("Build Stopped");
		g_Build.m_bBuilding = 0;
		return -1;
	}

	pDlg->AddLog("Converting to Strips");
	progress.pProgress = &pDlg->m_Progress3;
	progress.pStatus = &pDlg->m_Status3;
	ConvertToStrips(g_Build.m_Path, g_Build.m_SectorSize, g_Build.m_TileSize, &progress);
	if (g_bStopBuild)
	{
		pDlg->AddLog("Build Stopped");
		g_Build.m_bBuilding = 0;
		return -1;
	}

	pDlg->AddLog("Exporting CPT");
	progress.pProgress = &pDlg->m_Progress4;
	progress.pStatus = &pDlg->m_Status4;
	ExportCPT(g_Build.m_Path, "tms", g_Build.m_Output, g_Build.m_SectorSize, g_Build.m_TileSize, &progress);
	delete data;
	delete heights;
	pDlg->AddLog("Build Completed");
	g_Build.m_bBuilding = 0;
	return 0;
}

// The number of bits n needs
int NumBits(unsigned int n)
{
	int bits = 0;

	while (n)
	{
		n >>= 1;
		bits++;
	}
	return bits;
}

// The terrain's .cpt file: the header, the depth map ("DPTH", Output.dep
// as it is) and the sectors' meshes ("POLY"), level by level of the
// quadtree, from the largest sector to the smallest, each from the level's
// one file (S<n>.<ext>) if it has one, or else from a file per sector
// (S<n>_<x>_<y>.<ext>). The meshes are written in bit fields: the indices
// in runs of 48, each with its own minimum and width.
void ExportCPT(CString path, CString ext, CString output, int sectorSize, int tileSize, PROGRESS *progress)
{
	CPTHEADER hdr;
	char name[256];
	char msg[256];
	int done;
	int level;
	int start;
	int single;
	int y;
	int g;
	int remaining;
	int nLevels;
	int size;
	int total;
	int x;
	int n;
	int i;
	int count;
	int min;
	int max;
	int bits;
	int sector;
	char *buf;
	FILE *fp;

	size = sectorSize;
	level = 0;
	done = 0;
	sprintf(g_szPath, path);
	sprintf(g_szExt, ext);
	sprintf(g_szOutput, output);

	nLevels = 0;
	n = 1;
	for (i = sectorSize, total = 0; i >= tileSize; i >>= 1)
	{
		nLevels++;
		total += n;
		n <<= 2;
	}
	progress->pProgress->SetRange(0, total);

	CBitStream bs(0x1900000);
	memset(&hdr, 0, sizeof(hdr));
	hdr.dwMagic = *(DWORD *)"CPT1";
	strncpy(hdr.szName, g_Build.m_TerrainName, 63);
	strncpy(hdr.szCreator, g_Build.m_Creator, 63);
	strncpy(hdr.szUser, g_Build.m_User, 15);
	bs.Write(&hdr, sizeof(hdr));

	bs.AlignDword();
	bs.Write("DPTH", 4);
	buf = new char[0x200000];
	sprintf(name, "%sOutput.dep", g_szPath);
	fp = fopen(name, "rb");
	fread(buf, 0x200000, 1, fp);
	bs.Write(buf, 0x200000);
	fclose(fp);
	delete buf;

	bs.AlignDword();
	bs.Write("POLY", 4);
	for (; size >= tileSize; size >>= 1, level++)
	{
		for (y = 0; y < sectorSize; y += size)
		{
			for (x = 0; x < sectorSize; x += size)
			{
				CTpm tpm;

				sector = level;
				if (sector == 0)
					sector = nLevels - 1;
				single = 1;
				sprintf(name, "%sS%ld.%s", g_szPath, sector, g_szExt);
				if (tpm.Load(name))
				{
					single = 0;
					sprintf(name, "%sS%ld_%02x_%02x.%s", g_szPath, sector, x >> 4, y >> 4, g_szExt);
					if (tpm.Load(name))
						continue;
				}

				bs.AlignDword();
				bits = NumBits(size);
				bs.Write(10, tpm.m_x);
				bs.Write(10, tpm.m_y);
				bs.Write(16, tpm.m_nVerts);
				bs.Write(4, bits);
				bs.Write(7, 8);
				bs.Write(1, single != 0);
				bs.Write(8, 48);
				bs.SetBits(bits);
				for (i = 0; i < tpm.m_nVerts; i++)
				{
					bs.Put(tpm.m_pVerts[i].x);
					bs.Put(tpm.m_pVerts[i].y);
				}
				bs.AlignDword();

				// (every other group only: see README.md)
				for (g = 0; g < 16; g += 2)
				{
					if (tpm.m_Groups[g].wFlags & 2)
						n = tpm.m_Groups[g].nIndices;
					else
						n = tpm.m_Groups[g].nIndices * 3;
					bs.AlignByte();
					bs.Write(16, n);
					bs.Write(15, tpm.m_Groups[g].wRange);
					if (tpm.m_Groups[g].wFlags & 2)
						bs.Write(1, 1);
					else
						bs.Write(1, 0);
					for (start = 0, remaining = n; remaining > 0; remaining -= 48, start += count)
					{
						max = 0;
						min = 0x40000000;
						if (remaining > 48)
							count = 48;
						else
							count = remaining;
						for (i = 0; i < count; i++)
						{
							if (tpm.m_Groups[g].pIndices[start + i] < min)
								min = tpm.m_Groups[g].pIndices[start + i];
							if (tpm.m_Groups[g].pIndices[start + i] > max)
								max = tpm.m_Groups[g].pIndices[start + i];
						}
						if (min > 0xfff)
							min = 0xfff;
						bits = NumBits(max - min + 1);
						bs.Write(4, bits);
						bs.Write(12, min);
						bs.SetBits(bits);
						for (i = 0; i < count; i++)
							bs.Put(tpm.m_Groups[g].pIndices[start + i] - min);
					}
				}

				if (single)
					done += (sectorSize / size) * (sectorSize / size);
				else
					done++;
				progress->pProgress->SetPos(done);
				sprintf(msg, "%ld of %ld", done, total);
				progress->pStatus->SetWindowText(msg);
				if (single)
					break;
			}
			if (single)
				break;
		}
	}

	hdr.wLevels = level;
	hdr.wSize = sectorSize;
	bs.Seek(0, 0);
	bs.Write(&hdr, sizeof(hdr));
	sprintf(name, "%s", g_szOutput);
	bs.Save(name);
}

// Each sector's triangle lists (.tml) as strips (.tms), where the strips
// file is missing or older than the lists file. The largest sector's level
// (level 0) is not converted: its strips file is written empty.
void ConvertToStrips(CString path, int sectorSize, int tileSize, PROGRESS *progress)
{
	int size;
	int total;
	int single;
	int x;
	int y;
	int hasList;
	char msg[256];
	char listName[256];
	char stripName[256];
	CFileStatus listStatus;
	CFileStatus stripStatus;
	int done;
	int level;
	int n;
	int i;
	int hasStrip;

	size = sectorSize;
	level = 0;
	done = 0;
	sprintf(g_szPath, path);

	n = 1;
	for (i = sectorSize, total = 0; i >= tileSize; i >>= 1)
	{
		total += n;
		n <<= 2;
	}
	progress->pProgress->SetRange(0, total);

	for (; size >= tileSize; size >>= 1, level++)
	{
		if (g_bStopBuild)
			break;
		for (y = 0; y < sectorSize; y += size)
		{
			for (x = 0; x < sectorSize; x += size)
			{
				if (g_bStopBuild)
					break;
				Sleep(0);
				progress->pProgress->SetPos(done);
				sprintf(msg, "%ld of %ld", done, total);
				progress->pStatus->SetWindowText(msg);

				single = 1;
				sprintf(listName, "%sS%ld.tml", g_szPath, level);
				sprintf(stripName, "%sS%ld.tms", g_szPath, level);
				if (!CFile::GetStatus(listName, listStatus))
				{
					single = 0;
					sprintf(listName, "%sS%ld_%02x_%02x.tml", g_szPath, level, x >> 4, y >> 4);
					sprintf(stripName, "%sS%ld_%02x_%02x.tms", g_szPath, level, x >> 4, y >> 4);
				}
				hasList = CFile::GetStatus(listName, listStatus);
				hasStrip = CFile::GetStatus(stripName, stripStatus);
				if (!hasList)
					continue;
				if (hasStrip && stripStatus.m_mtime >= listStatus.m_mtime)
				{
					// up to date
					if (single)
					{
						done += (sectorSize / size) * (sectorSize / size);
						break;
					}
					done++;
					continue;
				}

				CTpm tpm;
				if (level)
				{
					if (tpm.Load(listName))
						continue;
					tpm.Strip();
				}
				tpm.Save(stripName);
				if (single)
					done += (sectorSize / size) * (sectorSize / size);
				else
					done++;
				sprintf(msg, "%ld of %ld", done, total);
				progress->pStatus->SetWindowText(msg);
				if (single)
					break;
			}
			if (single)
				break;
		}
	}
	progress->pProgress->SetPos(done);
	sprintf(msg, "%ld of %ld", done, total);
	progress->pStatus->SetWindowText(msg);
	if (g_bStopBuild)
		progress->pStatus->SetWindowText("Aborted");
}

CTime g_DepthMapTime;			// a sector's mesh file older than the depth map is built again
char g_szDir[260];
int g_nTotal;
int g_nMapSize;
WORD *g_pHeights;				// the heights the meshes are made of
WORD *g_pOutHeights;			// the heights of the meshes, Output.dep
CTpm *g_pTemplates[4];
int g_nDepth;
int g_nMaxDepth;
int g_nTileSize;
int g_nRootSize;
int g_nDone;

CQuad::CQuad(int size, int tileSize, int x, int y)
{
	int half;

	g_nTileSize = tileSize;
	g_nRootSize = size;
	g_nMaxDepth = 0;
	g_nDepth = 1;
	memset(this, 0, sizeof(CQuad));
	m_nSize = size;
	m_x = x;
	m_y = y;
	m_nDepth = 0;
	half = size >> 1;
	m_pChild[0] = new CQuad(half, x, y);
	m_pChild[1] = new CQuad(half, x + half, y);
	m_pChild[2] = new CQuad(half, x, y + half);
	m_pChild[3] = new CQuad(half, x + half, y + half);
}

CQuad::CQuad(int size, int x, int y)
{
	int half;

	memset(this, 0, sizeof(CQuad));
	m_x = x;
	m_y = y;
	m_nSize = size;
	m_nDepth = g_nDepth;
	if (g_nMaxDepth < g_nDepth)
		g_nMaxDepth = g_nDepth;
	if (m_nSize > g_nTileSize)
	{
		half = m_nSize >> 1;
		g_nDepth++;
		m_pChild[0] = new CQuad(half, x, y);
		m_pChild[1] = new CQuad(half, x + half, y);
		m_pChild[2] = new CQuad(half, x, y + half);
		m_pChild[3] = new CQuad(half, x + half, y + half);
		g_nDepth--;
	}
	else
		m_bLeaf = 1;
}

CQuad::~CQuad()
{
	if (m_pChild[0])
		delete m_pChild[0];
	if (m_pChild[1])
		delete m_pChild[1];
	if (m_pChild[2])
		delete m_pChild[2];
	if (m_pChild[3])
		delete m_pChild[3];
	if (m_pMesh)
	{
		delete m_pMesh;
		m_pMesh = NULL;
	}
}

// The sector's mesh from its .tml file (the level's one file, or the
// sector's), if the file is newer than the depth map. 0 if it is loaded.
int CQuad::Load()
{
	CTpm tpm;
	CFile file;
	char name[256];
	CFileStatus status;

	sprintf(name, "%sS%ld.tml", g_szDir, m_nDepth);
	if (CFile::GetStatus(name, status) && status.m_mtime >= g_DepthMapTime && tpm.Load(name) == 0)
	{
		tpm.m_y = (WORD)m_y;
		tpm.m_x = (WORD)m_x;
		tpm.ToMesh(m_pMesh, g_pHeights, 0xff7f7f7f, 0);
		return 0;
	}
	sprintf(name, "%sS%ld_%02x_%02x.tml", g_szDir, m_nDepth, m_x >> 4, m_y >> 4);
	if (CFile::GetStatus(name, status) && status.m_mtime >= g_DepthMapTime && tpm.Load(name) == 0)
	{
		tpm.ToMesh(m_pMesh, g_pHeights, 0xff7f7f7f, 0);
		return 0;
	}
	return -1;
}

void CQuad::Save()
{
	CTpm tpm(m_pMesh);
	char name[256];

	sprintf(name, "%sS%ld_%02x_%02x.tml", g_szDir, m_nDepth, m_x >> 4, m_y >> 4);
	tpm.Save(name);
}

void SaveOutput()
{
	char name[256];
	FILE *fp;

	sprintf(name, "%sOutput.dep", g_szDir);
	fp = fopen(name, "wb+");
	fwrite(g_pOutHeights, 0x200000, 1, fp);
	fclose(fp);
}

// The mesh's heights into Output.dep's: each triangle's plane over the
// points of the map inside it
void CQuad::Rasterize()
{
	int t;
	MESHTRI *tri;
	MESHVERT *v0;
	MESHVERT *v1;
	MESHVERT *v2;
	int x0;
	int x1;
	int z0;
	int z1;
	int x;
	int z;
	int i;
	float a;
	float b;
	float c;
	float d;
	float h;

	for (t = 0; t < m_pMesh->m_Levels[0].nTris; t++)
	{
		tri = &m_pMesh->m_Levels[0].pTris[t];
		v0 = &m_pMesh->m_pVerts[tri->a];
		v1 = &m_pMesh->m_pVerts[tri->b];
		v2 = &m_pMesh->m_pVerts[tri->c];
		x0 = x1 = (int)v0->x;
		i = (int)v1->x;
		if (i < x0)
			x0 = i;
		if (i > x1)
			x1 = i;
		i = (int)v2->x;
		if (i < x0)
			x0 = i;
		if (i > x1)
			x1 = i;
		z0 = z1 = (int)v0->z;
		i = (int)v1->z;
		if (i < z0)
			z0 = i;
		if (i > z1)
			z1 = i;
		i = (int)v2->z;
		if (i < z0)
			z0 = i;
		if (i > z1)
			z1 = i;
		a = (v2->z - v0->z) * (v1->y - v0->y) - (v2->y - v0->y) * (v1->z - v0->z);
		b = (v2->x - v0->x) * (v1->z - v0->z) - (v2->z - v0->z) * (v1->x - v0->x);
		c = (v2->y - v0->y) * (v1->x - v0->x) - (v2->x - v0->x) * (v1->y - v0->y);
		d = -(v0->x * a + v0->y * b + v0->z * c);
		if (x0 < 0)
			x0 = 0;
		if (z0 < 0)
			z0 = 0;
		if (x1 > 1023)
			x1 = 1023;
		if (z1 > 1023)
			z1 = 1023;
		for (x = x0; x <= x1; x++)
			for (z = z0; z <= z1; z++)
			{
				h = -((z * c + x * a + d) / b);
				if ((x - v0->x) * (v1->z - v0->z) - (z - v0->z) * (v1->x - v0->x) >= 0.0
					&& (v2->z - v1->z) * (x - v1->x) - (z - v1->z) * (v2->x - v1->x) >= 0.0
					&& (x - v2->x) * (v0->z - v2->z) - (z - v2->z) * (v0->x - v2->x) >= 0.0
					&& h >= 0.0 && h <= 128.0)
					g_pOutHeights[z * 1024 + x] = (WORD)(int)h;
			}
	}
}

// The four meshes of a 64 x 64 sector that the leaves are made of, one for
// each way its edges join: bit 0 of the variant puts the coarse edge at the
// last column (else at the first), bit 1 at the last row (else at the first).
// The cells along the coarse edges are refined from 4 x 4 to 1 x 1 in two
// levels, which join the 4 x 4 cells of the next sector.
void MakeTemplates()
{
	int i;
	int z;
	int x;
	int n;
	int ex;
	int ey;
	int level;
	int off;
	int end;
	int step;
	int h;
	int xs;
	int xe;
	int ys;
	int ye;
	int v;
	int c;
	float fx;
	float fz;
	MESHVERT vert;
	CMesh mesh;

	for (i = 0; i < 4; i++)
	{
		if (g_pTemplates[i])
		{
			delete g_pTemplates[i];
			g_pTemplates[i] = NULL;
		}
		mesh.Alloc(65 * 65, 0x2000);
		n = 0;
		for (z = 0; n <= 64 * 65; z++)
		{
			fz = (float)z;
			for (x = 0; x <= 64; x++)
			{
				fx = (float)x;
				vert.x = fx;
				if ((x & 3) == 2 && (z & 3) == 2)
					vert.y = 0.1f;
				else if (x & z & 3)
					vert.y = 0.0f;
				else
					vert.y = 0.0f;
				vert.z = fz;
				vert.nx = 0.0f;
				vert.ny = 1.0f;
				vert.nz = 0.0f;
				vert.u = fx / 1024.0f;
				vert.v = fz / 1024.0f;
				vert.u2 = fx / 4.0f;
				vert.v2 = fz / 4.0f;
				mesh.SetVert(n, &vert);
				n++;
			}
		}

		// the cells of 1 x 1 away from the coarse edges
		n = 0;
		ex = i & 1;
		ey = i & 2;
		xs = ex ? 0 : 3;
		ys = ey ? 0 : 3;
		xe = ex ? 61 : 64;
		ye = ey ? 61 : 64;
		for (z = ys; z < ye; z++)
		{
			for (x = xs; x < xe; x++)
			{
				v = z * 65 + x;
				if ((x ^ z) & 1)
				{
					mesh.SetTri(n++, v + 1, v + 65, v + 66);
					mesh.SetTri(n++, v + 1, v, v + 65);
				}
				else
				{
					mesh.SetTri(n++, v, v + 66, v + 1);
					mesh.SetTri(n++, v, v + 65, v + 66);
				}
			}
		}

		// the cells of 4 x 4, then 2 x 2, along the coarse edges, each a fan
		// around its centre
		off = 0;
		end = 64;
		for (level = 2; level > 0; level--)
		{
			step = 1 << level;
			h = step >> 1;
			xs = ex ? 0 : off;
			ys = ey ? 0 : off;
			xe = ex ? end : 64;
			ye = ey ? end : 64;
			for (z = ys; z < ye; z += step)
			{
				for (x = xs; x < xe; x += step)
				{
					v = z * 65 + x;
					c = (z + h) * 65 + x + h;
					if (z == ys && !ey)
					{
						mesh.SetTri(n++, v, c, c - h * 64);
						if (x > xs || ex)
							mesh.SetTri(n++, v, c - h, c);
						if (x < xe - step || !ex)
							mesh.SetTri(n++, c - h * 64, c, c + h);
					}
					if (z >= ye - step && ey)
					{
						mesh.SetTri(n++, c, c + h * 64, c + h * 66);
						if (x > xs || ex)
							mesh.SetTri(n++, c - h, c + h * 64, c);
						if (x < xe - step || !ex)
							mesh.SetTri(n++, c, c + h * 66, c + h);
					}
					if (x == xs && !ex)
					{
						mesh.SetTri(n++, v, c + h * 64, c);
						if (z > ys || ey)
							mesh.SetTri(n++, v, c, c - h * 65);
						if (z < ye - step || !ey)
							mesh.SetTri(n++, c + h * 64, c + h * 65, c);
					}
					if (x >= xe - step && ex)
					{
						mesh.SetTri(n++, c, c + h * 66, c - h * 64);
						if (z > ys || ey)
							mesh.SetTri(n++, c, c - h * 64, c - h * 65);
						if (z < ye - step || !ey)
							mesh.SetTri(n++, c, c + h * 65, c + h * 66);
					}
				}
			}
			off += h;
			end -= h;
		}

		g_fSimplify = 0.01f;
		mesh.Prepare(65 * 65, 65 * 65 - 1);
		g_pTemplates[i] = new CTpm(&mesh);
	}
}

void CQuad::Build(int mapSize)
{
	CMesh *mesh;
	int loaded;
	int target;
	int n;
	int limit;
	int i;
	float size;
	float a;
	float b;
	char msg[256];
	char text[256];

	Sleep(0);
	if (g_bStopBuild)
		return;
	if (!m_bLeaf)
	{
		m_pChild[0]->Build(mapSize);
		m_pChild[1]->Build(mapSize);
		m_pChild[2]->Build(mapSize);
		m_pChild[3]->Build(mapSize);
		if (g_bStopBuild)
			return;
	}
	m_pMesh = new CMesh;
	if (Load() == 0)
	{
		loaded = 1;
		sprintf(msg, "Loaded in Sector %ld   %02x,%02x", m_nDepth, m_x >> 4, m_y >> 4);
	}
	else
	{
		loaded = 0;
		if (!m_bLeaf)
		{
			for (i = 0; i < 4; i++)
				m_pMesh->Merge(m_pChild[i]->m_pMesh, 0xe);
		}
		else
		{
			mesh = new CMesh;
			i = (((DWORD)m_x >> 6) & 1) + (((DWORD)m_y >> 5) & 2);
			g_pTemplates[i]->m_x = (WORD)m_x;
			g_pTemplates[i]->m_y = (WORD)m_y;
			g_pTemplates[i]->ToMesh(mesh, g_pHeights, 0xff7f7f7f, 0);
			m_pMesh->Add(mesh, 0);
			if (mesh)
				delete mesh;
		}
		size = (float)(m_nSize * 2);
		if (m_bLeaf)
		{
			target = (m_nSize * m_nSize >> 8) + m_nSize * 5;
			n = target;
			a = size * 0.0005f + 0.06f;
		}
		else
		{
			target = (m_nSize * m_nSize >> 8) + m_nSize * 5;
			n = m_pMesh->m_nVerts;
			a = size * 0.0005f + 0.15f;
		}
		b = size * 0.001f + 0.3f;
		limit = (int)(n * 0.8);
		if (target > limit)
			target = limit;
		if (g_bStopBuild)
			return;
		g_fSimplify = 2.0f;
		m_pMesh->Simplify(n - ((n - target) >> 4), target, a * 0.8f, b * 0.8f);
		Save();
		sprintf(msg, "Generating Data %ld   %02x/%02x VRange:%ld-%ld (%ld%%)", m_nDepth, m_x >> 4, m_y >> 4,
			m_pMesh->m_Levels[0].nVerts, m_pMesh->m_Levels[15].nVerts, m_pMesh->m_Levels[15].nVerts * 100 / target);
		Log(msg);
	}
	if (m_bLeaf)
		Rasterize();
	Sleep(2);
	if (!m_bLeaf)
	{
		if (m_pChild[0])
			delete m_pChild[0];
		m_pChild[0] = NULL;
		if (m_pChild[1])
			delete m_pChild[1];
		m_pChild[1] = NULL;
		if (m_pChild[2])
			delete m_pChild[2];
		m_pChild[2] = NULL;
		if (m_pChild[3])
			delete m_pChild[3];
		m_pChild[3] = NULL;
	}
	g_nBuilt++;
	if ((!loaded || !m_bLeaf) && (g_nBuilt & 1))
	{
		g_Progress.pProgress->SetPos(g_nDone);
		sprintf(text, "%ld of %ld", g_nDone, g_nTotal);
		g_Progress.pStatus->SetWindowText(text);
	}
	g_nDone++;
}

void TriangulateDepthMap(BUILDINFO *build, WORD *heights, int size, CTime time)
{
	g_pHeights = new WORD[size * size];
	memcpy(g_pHeights, heights, size * size * sizeof(WORD));
	g_pOutHeights = new WORD[size * size];
	memcpy(g_pOutHeights, heights, size * size * sizeof(WORD));
	g_nMapSize = size;
	g_nDone = 0;
	g_DepthMapTime = time;
	strcpy(g_szDir, build->m_Path);
}

void BuildLOD(int sectorSize, int tileSize, PROGRESS *progress)
{
	int mapSize;
	int n;
	int i;
	char msg[256];

	mapSize = g_nMapSize;
	n = 1;
	for (i = sectorSize, g_nTotal = 0; i >= tileSize; i >>= 1)
	{
		g_nTotal += n;
		n <<= 2;
	}
	g_Progress = *progress;
	sprintf(msg, "Total Data Blocks: %ld", g_nTotal);
	Log(msg);
	progress->pProgress->SetRange(0, g_nTotal);
	g_pRoot = new CQuad(sectorSize, tileSize, 0, 0);
	MakeTemplates();
	g_pRoot->Build(mapSize);
	if (g_bStopBuild)
	{
		delete g_pHeights;
		delete g_pOutHeights;
		g_pHeights = NULL;
		g_pOutHeights = NULL;
		g_Progress.pStatus->SetWindowText("Aborted");
		SaveOutput();
	}
	else
	{
		SaveOutput();
		delete g_pHeights;
		delete g_pOutHeights;
		g_pHeights = NULL;
		g_pOutHeights = NULL;
	}
}

CTpm::~CTpm()
{
	int i;

	delete m_pVerts;
	for (i = 0; i < 16; i++)
		if (m_Groups[i].pIndices)
			delete m_Groups[i].pIndices;
}

CTpm::CTpm()
{
	memset(this, 0, sizeof(CTpm));
}

// The mesh as a TPM: its vertices from the corner of the smallest x and z,
// and each level as strips, or as triangle lists if more of the levels have
// triangle lists than strips (it counts only every other level)
CTpm::CTpm(CMesh *mesh)
{
	int i;
	int x;
	int y;
	int minX;
	int minY;
	int lists;
	int strips;

	memset(this, 0, sizeof(CTpm));
	m_nVerts = mesh->m_Levels[0].nVerts;
	m_pVerts = new TPMVERT[m_nVerts];
	minX = 0x40000000;
	minY = 0x40000000;
	for (i = 0; i < m_nVerts; i++)
	{
		x = (int)mesh->m_pVerts[i].x;
		y = (int)mesh->m_pVerts[i].z;
		if (x < minX)
			minX = x;
		if (y < minY)
			minY = y;
	}
	m_x = (WORD)minX;
	m_y = (WORD)minY;
	for (i = 0; i < m_nVerts; i++)
	{
		y = (int)mesh->m_pVerts[i].z;
		x = (int)mesh->m_pVerts[i].x;
		m_pVerts[i].x = (WORD)x - m_x;
		m_pVerts[i].y = (WORD)y - m_y;
	}
	lists = 0;
	strips = 0;
	for (i = 0; i < 16; i += 2)
	{
		if (mesh->m_Levels[i].pTris)
			lists++;
		if (mesh->m_Levels[i].pIndices)
			strips++;
	}
	if (strips >= lists)
	{
		for (i = 0; i < 16; i++)
		{
			x = mesh->m_Levels[i].nIndices;
			m_Groups[i].pIndices = new WORD[x];
			m_Groups[i].nIndices = x;
			m_Groups[i].wRange = (WORD)mesh->m_Levels[i].nVerts;
			m_Groups[i].wFlags = 2;
			memcpy(m_Groups[i].pIndices, mesh->m_Levels[i].pIndices, x * sizeof(WORD));
		}
	}
	else
	{
		for (i = 0; i < 16; i++)
		{
			x = mesh->m_Levels[i].nTris;
			y = x * 3;
			m_Groups[i].pIndices = new WORD[y];
			m_Groups[i].nIndices = x;
			m_Groups[i].wRange = (WORD)mesh->m_Levels[i].nVerts;
			m_Groups[i].wFlags = 1;
			memcpy(m_Groups[i].pIndices, mesh->m_Levels[i].pTris, y * sizeof(WORD));
		}
	}
}

// The indices of a group, three in 3 bytes (all below 256)
BYTE *CTpm::Pack8(WORD *indices, int count, int *size)
{
	int bytes;
	BYTE *buf;
	BYTE *p;
	int i;

	bytes = (count + 2) / 3 * 3;
	buf = new BYTE[bytes];
	p = buf;
	for (i = 0; i < count; i += 3, p += 3)
	{
		if (i < count)
			p[0] = (BYTE)indices[i];
		if (i + 1 < count)
			p[1] = (BYTE)indices[i + 1];
		if (i + 2 < count)
			p[2] = (BYTE)indices[i + 2];
	}
	*size = bytes;
	return buf;
}

// The files' bytes are rotated left, each by the low 3 bits of a key that
// rotates one bit a byte (hand-written, as the retail code is: a naked
// function with its own frame).
__declspec(naked) void CTpm::Encrypt(void *buf, int len)
{
	__asm
	{
		push	ebp
		mov		ebp, esp
		mov		eax, [ebp + 12]
		test	eax, eax
		jle		done
		push	ebx
		push	esi
		mov		ebx, 0xa55b1eed
		mov		esi, [ebp + 8]
		mov		edx, [ebp + 12]
next:
		mov		ecx, ebx
		and		ecx, 7
		mov		al, [esi]
		rol		al, cl
		mov		[esi], al
		inc		esi
		rol		ebx, 1
		dec		edx
		jg		next
		pop		esi
		pop		ebx
done:
		pop		ebp
		ret		8
	}
}

__declspec(naked) void CTpm::Decrypt(void *buf, int len)
{
	__asm
	{
		push	ebp
		mov		ebp, esp
		mov		eax, [ebp + 12]
		test	eax, eax
		jle		done
		push	ebx
		push	esi
		mov		ebx, 0xa55b1eed
		mov		esi, [ebp + 8]
		mov		edx, [ebp + 12]
next:
		mov		ecx, ebx
		and		ecx, 7
		mov		al, [esi]
		ror		al, cl
		mov		[esi], al
		inc		esi
		rol		ebx, 1
		dec		edx
		jg		next
		pop		esi
		pop		ebx
done:
		pop		ebp
		ret		8
	}
}

// The indices of a group, three in a dword (all below 1024): 10 bits, 11
// bits and the rest
DWORD *CTpm::Pack10(WORD *indices, int count, int *size)
{
	int bytes;
	DWORD *buf;
	DWORD *p;
	int i;

	bytes = (count + 2) / 3;
	buf = new DWORD[bytes];
	p = buf;
	for (i = 0; i < count; i += 3, p++)
	{
		if (i < count)
			*p = indices[i] & 0x3ff;
		if (i + 1 < count)
			*p |= (indices[i + 1] & 0x7ff) << 10;
		if (i + 2 < count)
			*p |= indices[i + 2] << 21;
	}
	*size = bytes * 4;
	return buf;
}

WORD *Unpack8(BYTE *data, int count)
{
	WORD *indices;
	WORD *p;
	int i;
	int n;

	indices = new WORD[count];
	p = indices;
	i = 0;
	for (n = (count + 2) / 3; n > 0; n--, data += 3)
	{
		if (i < count)
		{
			*p++ = data[0];
			i++;
			if (i < count)
			{
				*p++ = data[1];
				i++;
				if (i < count)
				{
					*p++ = data[2];
					i++;
				}
			}
		}
	}
	return indices;
}

WORD *Unpack10(DWORD *data, int count)
{
	WORD *indices;
	WORD *p;
	int i;
	int n;

	indices = new WORD[count];
	p = indices;
	i = 0;
	for (n = (count + 2) / 3; n > 0; n--, data++)
	{
		if (i < count)
		{
			*p++ = (WORD)(*data & 0x3ff);
			i++;
			if (i < count)
			{
				*p++ = (WORD)((*data >> 10) & 0x3ff);
				i++;
				if (i < count)
				{
					*p++ = (WORD)((*data >> 21) & 0x3ff);
					i++;
				}
			}
		}
	}
	return indices;
}


void CTpm::Read(HFILE file, void *data, int size)
{
	_lread(file, data, size);
	Decrypt(data, size);
}

void CTpm::Write(HFILE file, void *data, int size)
{
	Encrypt(data, size);
	_lwrite(file, (LPCSTR)data, size);
	Decrypt(data, size);
}

void CTpm::Save(char *filename)
{
	TPMHEADER hdr;
	HFILE file;
	int size;
	int g;
	int n;
	void *buf;
	TPMGROUP *grp;

	file = _lcreat(filename, 0);
	if (file == HFILE_ERROR)
		return;
	hdr.dwMagic = *(DWORD *)"TPM1";
	hdr.wX = m_x;
	hdr.wY = m_y;
	hdr.wVerts = (WORD)m_nVerts;
	hdr.wPad = 0;
	_lwrite(file, (LPCSTR)&hdr, sizeof(hdr));
	Write(file, m_pVerts, m_nVerts * 4);
	// (every other group only: see README.md)
	for (g = 0; g < 16; g += 2)
	{
		grp = &m_Groups[g];
		_lwrite(file, (LPCSTR)grp, sizeof(TPMGROUP));
		n = grp->nIndices;
		if (!(grp->wFlags & 2))
			n *= 3;
		if (grp->wRange <= 0x100)
		{
			buf = Pack8(grp->pIndices, n, &size);
			Write(file, buf, size);
			delete buf;
		}
		else if (grp->wRange <= 0x400)
		{
			buf = Pack10(grp->pIndices, n, &size);
			Write(file, buf, size);
			delete buf;
		}
		else
			Write(file, grp->pIndices, n * 2);
	}
	_lclose(file);
}

// 0 if it is loaded
int CTpm::Load(char *filename)
{
	HFILE file;
	TPMHEADER hdr;
	TPMGROUP *grp;
	int g;
	int n;
	int words;
	BYTE *buf;

	file = _lopen(filename, OF_READ);
	if (file == HFILE_ERROR)
		return -1;
	_lread(file, &hdr, sizeof(hdr));
	if (hdr.dwMagic != *(DWORD *)"TPM1")
		return -1;
	m_x = hdr.wX;
	m_y = hdr.wY;
	m_nVerts = hdr.wVerts;
	m_pVerts = new TPMVERT[m_nVerts];
	Read(file, m_pVerts, m_nVerts * 4);
	// (every other group only: see README.md)
	for (g = 0; g < 16; g += 2)
	{
		grp = &m_Groups[g];
		_lread(file, grp, sizeof(TPMGROUP));
		n = grp->nIndices;
		if (!(grp->wFlags & 2))
			n *= 3;
		words = (n + 2) / 3;
		if (grp->wRange <= 0x100)
		{
			buf = new BYTE[words * 3];
			Read(file, buf, words * 3);
			grp->pIndices = Unpack8(buf, n);
			delete buf;
		}
		else if (grp->wRange <= 0x400)
		{
			buf = new BYTE[words * 4];
			Read(file, buf, words * 4);
			grp->pIndices = Unpack10((DWORD *)buf, n);
			delete buf;
		}
		else
		{
			grp->pIndices = new WORD[n];
			Read(file, grp->pIndices, n * 2);
		}
	}
	_lclose(file);
	return 0;
}

// Makes the mesh of the sector: the heights from the depth map (a corner
// of the map that is locked wraps in its own 512 x 512 quarter), and the
// levels of detail from the groups
void CTpm::ToMesh(CMesh *mesh, WORD *heights, DWORD color, int flags)
{
	int *lock;
	int xmask;
	int xbase;
	int ymask;
	int ybase;
	int i;
	int x;
	int y;
	int g;
	float fx;
	float fy;
	MESHVERT v;

	if (m_x < 0x200)
	{
		if (m_y < 0x200)
			lock = g_Build.m_LockTopLeft;
		else
			lock = g_Build.m_LockBottomLeft;
	}
	else
	{
		if (m_y < 0x200)
			lock = g_Build.m_LockTopRight;
		else
			lock = g_Build.m_LockBottomRight;
	}
	if (lock[0])
	{
		xmask = 0x1ff;
		xbase = m_x & 0x200;
	}
	else
	{
		xmask = 0x3ff;
		xbase = 0;
	}
	if (lock[1])
	{
		ymask = 0x1ff;
		ybase = m_y & 0x200;
	}
	else
	{
		ymask = 0x3ff;
		ybase = 0;
	}
	for (i = 0; i < m_nVerts; i++)
	{
		x = m_pVerts[i].x + m_x;
		y = m_pVerts[i].y + m_y;
		fx = (float)x;
		v.x = fx;
		fy = (float)y;
		v.z = fy;
		v.y = heights[(x & xmask) + xbase + ((y & ymask) + ybase) * 1024] / 256.0f;
		v.nx = 0;
		v.ny = 0.5f;
		if ((color & 0xffffff) != 0x7f7f7f)
			v.ny = 1.0f;
		v.nz = 0;
		v.u = fx / 1024.0f;
		v.v = fy / 1024.0f;
		v.u2 = fx / 4.0f;
		v.v2 = fy / 4.0f;
		mesh->SetVert(i, &v);
	}
	for (g = 0; g < 16; g++)
	{
		if (m_Groups[g].wFlags & 2)
			mesh->SetLevelIndices(g, m_Groups[g].pIndices, m_Groups[g].nIndices);
		else
			mesh->SetLevelTris(g, m_Groups[g].pIndices, m_Groups[g].nIndices);
		mesh->m_Levels[g].nVerts = m_Groups[g].wRange;
	}
}

// not reconstructed yet (0x404480)
// Makes strips of the triangle lists (TriStrip.cpp), then puts the vertices
// in the order of their first use, from the last group. Only every second
// group (RETAIL_BUGS.md); the strip that Stripify returns is not freed
void CTpm::Optimise()
{
	int g;
	int n;
	int i;
	int max;
	WORD *strip;
	WORD *order;
	WORD *remap;
	TPMVERT *verts;

	for (g = 0; g < 16; g += 2)
		if (!(m_Groups[g].wFlags & 2))
		{
			n = Stripify(m_Groups[g].nIndices, m_Groups[g].pIndices, NULL, &strip);
			delete m_Groups[g].pIndices;
			m_Groups[g].pIndices = new WORD[n];
			m_Groups[g].nIndices = n;
			m_Groups[g].wFlags = 2;
			memcpy(m_Groups[g].pIndices, strip, n * sizeof(WORD));
		}
	BeginVertexPermutation(m_nVerts);
	for (g = 14; g >= 0; g -= 2)
		AddVertexPermutation(m_Groups[g].nIndices, m_Groups[g].pIndices);
	EndVertexPermutation(&order, &remap);
	verts = new TPMVERT[m_nVerts];
	memcpy(verts, m_pVerts, m_nVerts * sizeof(TPMVERT));
	for (i = 0; i < m_nVerts; i++)
		verts[i] = m_pVerts[order[i]];
	delete m_pVerts;
	m_pVerts = verts;
	for (g = 0; g < 16; g += 2)
	{
		max = 0;
		for (i = 0; i < m_Groups[g].nIndices; i++)
		{
			m_Groups[g].pIndices[i] = remap[m_Groups[g].pIndices[i]];
			if (m_Groups[g].pIndices[i] > max)
				max = m_Groups[g].pIndices[i];
		}
		m_Groups[g].wRange = max + 1;
	}
	delete order;
	delete remap;
}

void CTpm::Strip()
{
	Optimise();
}
