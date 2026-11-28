// TriStrip.cpp : Microsoft's Xbox triangle stripper (mstristrip.cpp, 1999-
// 2000; the retail code at 0x405a20..0x406f20), as NovaLogic adapted it: a
// strip list is an array, and ComputeVertexPermutation is three functions
// that take the indices of every group of a mesh
//

#include <windows.h>
#include <string.h>
#include <limits.h>
#include <algorithm>
#include "TriStrip.h"

typedef WORD (*TRIANGLELIST)[3];

// A strip: its vertices, their count, and whether it starts clockwise
struct STRIPVERTS
{
	STRIPVERTS(int n)
	{
		len = n;
		pverts = new WORD[n];
	}
	~STRIPVERTS()
	{
		delete [] pverts;
	}

	WORD *pverts;
	unsigned int len;
	BOOL fcw;
};

// The list of strips: an array (for the number of triangles) in place of
// Microsoft's std::list
struct STRIPLIST
{
	STRIPLIST(int n)
	{
		pstrips = new STRIPVERTS *[n];
		count = 0;
	}
	~STRIPLIST()
	{
		delete [] pstrips;
	}
	unsigned int size()
	{
		return count;
	}
	STRIPVERTS **begin()
	{
		return count ? pstrips : NULL;
	}
	void push_back(STRIPVERTS *pstrip)
	{
		pstrips[count] = pstrip;
		count++;
	}
	// Frees the strip, too
	void erase(STRIPVERTS **istrip)
	{
		unsigned int i;

		for (i = 0; i < count; i++)
			if (&pstrips[i] == istrip)
				break;
		if (i == count)
			return;
		delete pstrips[i];
		count--;
		for (; i < count; i++)
			pstrips[i] = pstrips[i + 1];
	}

	STRIPVERTS **pstrips;
	unsigned int count;
};

struct TRIANGLEINFO
{
	int neighbortri[3];
	int neighboredge[3];
};

class CStripper
{
public:
	CStripper(int numtris, TRIANGLELIST ptriangles);
	~CStripper();

	void InitTriangleInfo(int tri, int vert);
	int CreateStrip(int tri, int vert, int maxlen, int *pswaps,
		BOOL flookahead, BOOL fstartcw, int *pstriptris, int *pstripverts);
	void BuildStrips(STRIPLIST *pstriplist, int maxlen, BOOL flookahead);
	int CreateLongStrip(STRIPLIST *pstriplist, WORD **ppstripindices);

	inline int GetNeighborCount(int tri)
	{
		int count = 0;
		for (int vert = 0; vert < 3; vert++) {
			int neighbortri = m_ptriinfo[tri].neighbortri[vert];
			count += (neighbortri != -1) && !m_pused[neighbortri];
		}
		return count;
	}

	int m_numtris;
	TRIANGLELIST m_ptriangles;
	TRIANGLEINFO *m_ptriinfo;
	int *m_pused;
};

class CVertCache
{
public:
	CVertCache()
		{ Reset(); }
	~CVertCache()
		{}
	void Reset()
	{
		m_iCachePtr = 0;
		m_cachehits = 0;
		memset(m_rgCache, 0xff, sizeof(m_rgCache));
	}
	int Add(int strip, int vertindex);
	int NumCacheHits() const
		{ return m_cachehits; }

	enum { CACHE_SIZE = 16 };

private:
	int m_cachehits;
	WORD m_rgCache[CACHE_SIZE];
	int m_rgCacheStrip[CACHE_SIZE];
	int m_iCachePtr;
};

int CStripper::CreateStrip(int tri, int vert, int maxlen, int *pswaps,
	BOOL flookahead, BOOL fstartcw, int *pstriptris, int *pstripverts)
{
	*pswaps = 0;
	if (m_pused[tri])
		return 0;
	m_pused[tri] = 1;
	int swaps = 0;
	pstriptris[0] = tri;
	pstriptris[1] = tri;
	pstriptris[2] = tri;
	if (fstartcw) {
		pstripverts[0] = (vert) % 3;
		pstripverts[1] = (vert + 1) % 3;
		pstripverts[2] = (vert + 2) % 3;
	} else {
		pstripverts[0] = (vert + 1) % 3;
		pstripverts[1] = (vert + 0) % 3;
		pstripverts[2] = (vert + 2) % 3;
	}
	fstartcw = !fstartcw;
	int edge = (fstartcw ? vert + 2 : vert + 1) % 3;
	int nexttri = m_ptriinfo[tri].neighbortri[edge];
	int nextvert = m_ptriinfo[tri].neighboredge[edge];
	int stripcount;
	for (stripcount = 3; stripcount < maxlen; stripcount++) {
		if (nexttri == -1 || m_pused[nexttri])
			break;
		tri = nexttri;
		vert = nextvert;
		fstartcw = !fstartcw;
		int edge = (fstartcw ? vert + 2 : vert + 1) % 3;
		nexttri = m_ptriinfo[tri].neighbortri[edge];
		nextvert = m_ptriinfo[tri].neighboredge[edge];
		BOOL fswap = FALSE;
		if (nexttri == -1 || m_pused[nexttri])
			fswap = TRUE;
		else if (flookahead) {
			int edgeswap = (fstartcw ? vert + 1 : vert + 2) % 3;
			int nexttriswap = m_ptriinfo[tri].neighbortri[edgeswap];
			int nextvertswap = m_ptriinfo[tri].neighboredge[edgeswap];
			if (nexttriswap != -1 && !m_pused[nexttriswap]) {
				if (GetNeighborCount(nexttriswap) < GetNeighborCount(nexttri))
					fswap = TRUE;
				else if (GetNeighborCount(nexttriswap) == GetNeighborCount(nexttri)) {
					edgeswap = (fstartcw ? nextvertswap + 2 : nextvertswap + 1) % 3;
					nexttriswap = m_ptriinfo[nexttriswap].neighbortri[edgeswap];
					int edge1 = (fstartcw ? nextvert + 1 : nextvert + 2) % 3;
					int nexttri1 = m_ptriinfo[nexttri].neighbortri[edge1];
					if (nexttri1 == -1 || m_pused[nexttri1])
						fswap = TRUE;
					else if (nexttriswap != -1 && !m_pused[nexttriswap]) {
						if (GetNeighborCount(nexttriswap) < GetNeighborCount(nexttri1))
							fswap = TRUE;
					}
				}
			}
		}
		if (fswap) {
			int edgeswap = (fstartcw ? vert + 1 : vert + 2) % 3;
			nexttri = m_ptriinfo[tri].neighbortri[edgeswap];
			nextvert = m_ptriinfo[tri].neighboredge[edgeswap];
			if (nexttri != -1 && !m_pused[nexttri]) {
				pstriptris[stripcount] = pstriptris[stripcount - 2];
				pstripverts[stripcount] = pstripverts[stripcount - 2];
				stripcount++;
				swaps++;
				fstartcw = !fstartcw;
			}
		}
		pstriptris[stripcount] = tri;
		pstripverts[stripcount] = (vert + 2) % 3;
		m_pused[tri] = 1;
	}
	for (int j = 2; j < stripcount; j++)
		m_pused[pstriptris[j]] = 0;
	*pswaps = swaps;
	return stripcount;
}

STRIPVERTS **FindBestCachedStrip(STRIPLIST *pstriplist, const CVertCache &vertcachestate)
{
	if (!pstriplist->size())
		return NULL;

	BOOL fFlipStrip = FALSE;
	int maxcachehits = -1;
	STRIPVERTS **istriplistbest = pstriplist->begin();
	unsigned int striplen = (*istriplistbest)->len;
	BOOL fstartcw = (*istriplistbest)->fcw;

	for (unsigned int istrip = 0; istrip < pstriplist->size(); istrip++) {
		BOOL fFlip = FALSE;
		STRIPVERTS &stripverts = *pstriplist->pstrips[istrip];
		unsigned int striplennew = stripverts.len;

		if ((stripverts.fcw == fstartcw) && ((striplen & 0x1) == (striplennew & 0x1))) {
			CVertCache vertcachenew = vertcachestate;
			for (unsigned int ivert = 0; ivert < striplennew; ivert++)
				vertcachenew.Add(2, stripverts.pverts[ivert]);
			if (!(striplennew & 0x1)) {
				CVertCache vertcacheflipped = vertcachestate;
				for (int ivert = stripverts.len - 1; ivert >= 0; ivert--)
					vertcacheflipped.Add(2, stripverts.pverts[ivert]);
				if (vertcacheflipped.NumCacheHits() > vertcachenew.NumCacheHits()) {
					vertcachenew = vertcacheflipped;
					fFlip = TRUE;
				}
			}
			int numcachehits = vertcachenew.NumCacheHits() - vertcachestate.NumCacheHits();
			if (numcachehits > maxcachehits) {
				maxcachehits = numcachehits;
				striplen = striplennew;
				istriplistbest = &pstriplist->pstrips[istrip];
				fFlipStrip = fFlip;
			}
		}
	}
	if (fFlipStrip) {
		STRIPVERTS &stripverts = **istriplistbest;
		for (int i = 0, j = stripverts.len - 1; i < j; i++, j--) {
			WORD w = stripverts.pverts[i];
			stripverts.pverts[i] = stripverts.pverts[j];
			stripverts.pverts[j] = w;
		}
	}
	if (istriplistbest != pstriplist->begin()) {
		STRIPVERTS *pstrip = *istriplistbest;
		*istriplistbest = *pstriplist->begin();
		*pstriplist->begin() = pstrip;
	}
	return pstriplist->begin();
}

int CStripper::CreateLongStrip(STRIPLIST *pstriplist, WORD **ppstripindices)
{
	int indexcount = (pstriplist->size() * 3) + 2;

	for (unsigned int i = 0; i < pstriplist->size(); i++)
		indexcount += pstriplist->pstrips[i]->len;
	WORD *pstripindices = new WORD [indexcount];
	CVertCache vertcache;
	int numstripindices = 0;

	STRIPVERTS **istriplist = pstriplist->begin();
	const STRIPVERTS &stripverts = **istriplist;
	for (unsigned int ivert = 0; ivert < stripverts.len; ivert++) {
		pstripindices[numstripindices++] = stripverts.pverts[ivert];
		vertcache.Add(1, stripverts.pverts[ivert]);
	}
	pstriplist->erase(istriplist);
	while (pstriplist->size()) {
		istriplist = FindBestCachedStrip(pstriplist, vertcache);
		STRIPVERTS &stripverts = **istriplist;
		short lastvert = pstripindices[numstripindices - 1];
		short firstvert = stripverts.pverts[0];

		if (firstvert != lastvert) {
			pstripindices[numstripindices++] = lastvert;
			pstripindices[numstripindices++] = firstvert;
		}
		if (stripverts.fcw != !(numstripindices & 0x1))
			pstripindices[numstripindices++] = firstvert;
		for (unsigned int ivert = 0; ivert < stripverts.len; ivert++) {
			pstripindices[numstripindices++] = stripverts.pverts[ivert];
			vertcache.Add(1, stripverts.pverts[ivert]);
		}
		pstriplist->erase(istriplist);
	}
	*ppstripindices = pstripindices;
	return numstripindices;
}

void CStripper::BuildStrips(STRIPLIST *pstriplist, int maxlen, BOOL flookahead)
{
	const int ctmpverts = 1024;
	int pstripverts[ctmpverts + 1];
	int pstriptris[ctmpverts + 1];

	memset(m_pused, 0, sizeof(m_pused[0]) * m_numtris);
	BOOL fstartcw = TRUE;
	for (;;) {
		int besttri;
		int bestvert;
		float bestratio = 2.0f;
		int bestneighborcount = INT_MAX;
		int tri;

		for (tri = 0; tri < m_numtris; tri++) {
			if (m_pused[tri])
				continue;
			int curneightborcount = GetNeighborCount(tri);
			if (!curneightborcount)
				curneightborcount = 4;
			if (curneightborcount > bestneighborcount)
				continue;
			for (int vert = 0; vert < 3; vert++) {
				int swaps;
				int len = CreateStrip(tri, vert, maxlen, &swaps, flookahead,
					fstartcw, pstriptris, pstripverts);
				int striplen = len - swaps;
				float ratio = (len == 3) ? 1.0f : (float)swaps / len;

				if ((curneightborcount < bestneighborcount)
					|| ((curneightborcount == bestneighborcount) && (ratio < bestratio))) {
					bestneighborcount = curneightborcount;
					besttri = tri;
					bestvert = vert;
					bestratio = ratio;
				}
			}
		}
		if (bestneighborcount == INT_MAX)
			break;
		int swaps;
		int len = CreateStrip(besttri, bestvert, maxlen,
			&swaps, flookahead, fstartcw, pstriptris, pstripverts);
		for (tri = 0; tri < len; tri++)
			m_pused[pstriptris[tri]] = 1;
		STRIPVERTS *pstripvertices = new STRIPVERTS(len);
		for (tri = 0; tri < len; tri++)
			pstripvertices->pverts[tri] = m_ptriangles[pstriptris[tri]][pstripverts[tri]];
		pstripvertices->fcw = fstartcw;
		pstriplist->push_back(pstripvertices);
		if ((len & 0x1))
			fstartcw = !fstartcw;
	}
}

unsigned int EstimateStripCost(STRIPLIST *pstriplist)
{
	unsigned int count = (pstriplist->size() - 1) * 2;

	for (unsigned int i = 0; i < pstriplist->size(); i++)
		count += pstriplist->pstrips[i]->len;
	return count;
}

void CStripper::InitTriangleInfo(int tri, int vert)
{
	WORD *ptriverts = &m_ptriangles[tri + 1][0];
	int vert1 = m_ptriangles[tri][(vert + 1) % 3];
	int vert2 = m_ptriangles[tri][vert];

	for (int itri = tri + 1; itri < m_numtris; itri++, ptriverts += 3) {
		if (m_pused[itri] != 0x7) {
			for (int ivert = 0; ivert < 3; ivert++) {
				if ((ptriverts[ivert] == vert1)
					&& (ptriverts[(ivert + 1) % 3] == vert2)) {
					m_ptriinfo[tri].neighbortri[vert] = itri;
					m_ptriinfo[tri].neighboredge[vert] = ivert;
					m_pused[tri] |= (1 << vert);
					m_ptriinfo[itri].neighbortri[ivert] = tri;
					m_ptriinfo[itri].neighboredge[ivert] = vert;
					m_pused[itri] |= (1 << ivert);
					return;
				}
			}
		}
	}
}

CStripper::CStripper(int numtris, TRIANGLELIST ptriangles)
{
	m_numtris = numtris;
	m_ptriangles = ptriangles;
	m_pused = new int[numtris];
	m_ptriinfo = new TRIANGLEINFO[numtris];
	int itri;
	for (itri = 0; itri < numtris; itri++) {
		m_ptriinfo[itri].neighbortri[0] = -1;
		m_ptriinfo[itri].neighbortri[1] = -1;
		m_ptriinfo[itri].neighbortri[2] = -1;
	}
	memset(m_pused, 0, sizeof(m_pused[0]) * m_numtris);
	for (itri = 0; itri < numtris; itri++) {
		for (int ivert = 0; ivert < 3; ivert++) {
			if (!(m_pused[itri] & (1 << ivert)))
				InitTriangleInfo(itri, ivert);
		}
	}
	memset(m_pused, 0, sizeof(m_pused[0]) * m_numtris);
}

CStripper::~CStripper()
{
	delete [] m_pused;
	m_pused = NULL;
	delete [] m_ptriinfo;
	m_ptriinfo = NULL;
}

int CVertCache::Add(int strip, int vertindex)
{
	for (int iCache = 0; iCache < CACHE_SIZE; iCache++) {
		if (vertindex == m_rgCache[iCache]) {
			if (strip != m_rgCacheStrip[iCache]) {
				m_cachehits++;
				m_rgCacheStrip[iCache] = strip;
				return TRUE;
			}
			return FALSE;
		}
	}
	m_rgCache[m_iCachePtr] = vertindex;
	m_rgCacheStrip[m_iCachePtr] = strip;
	m_iCachePtr = (m_iCachePtr + 1) % CACHE_SIZE;
	return TRUE;
}

int Stripify(int numtris, WORD *ptriangles, int *pnumindices, WORD **ppstripindices)
{
	if (!numtris || !ptriangles)
		return 0;

	CStripper stripper(numtris, (TRIANGLELIST)ptriangles);
	STRIPLIST *pstriplistbest = NULL;
	struct ARGMAP
	{
		int maxlen;
		BOOL flookahead;
	} rgargmap[] =
	{
		{ 1024, TRUE },
		{ 1024, FALSE },
	};
	static const int cargmaps = sizeof(rgargmap) / sizeof(rgargmap[0]);
	unsigned int bestlistcost = 0;

	for (int imap = 0; imap < cargmaps; imap++) {
		STRIPLIST *pstriplist = new STRIPLIST(numtris);

		stripper.BuildStrips(pstriplist, rgargmap[imap].maxlen,
			rgargmap[imap].flookahead);
		unsigned int listcost = EstimateStripCost(pstriplist);
		if (!bestlistcost || (listcost < bestlistcost)) {
			delete pstriplistbest;
			pstriplistbest = pstriplist;
			bestlistcost = listcost;
		} else
			delete pstriplist;
	}
	int numindices = stripper.CreateLongStrip(pstriplistbest, ppstripindices);
	delete pstriplistbest;
	if (pnumindices)
		*pnumindices = numindices;
	return numindices;
}

struct SortEntry
{
public:
	int iFirstUsed;
	int iOrigIndex;
	bool operator<(const SortEntry &rhs)
	{
		return iFirstUsed < rhs.iFirstUsed;
	}
};

static unsigned int s_numverts;
static SortEntry *s_pSortTable;

// ComputeVertexPermutation in three steps: the table, then the first use of
// each vertex in each group (CTpm::Optimise calls it from the last group),
// then the sort and both permutations
void BeginVertexPermutation(unsigned int numverts)
{
	s_pSortTable = new SortEntry[numverts];
	s_numverts = numverts;
	for (unsigned int i = 0; i < numverts; i++) {
		s_pSortTable[i].iOrigIndex = i;
		s_pSortTable[i].iFirstUsed = -1;
	}
}

void AddVertexPermutation(unsigned int numindices, WORD *pindices)
{
	for (unsigned int i = 0; i < numindices; i++) {
		int index = pindices[i];
		if (s_pSortTable[index].iFirstUsed == -1)
			s_pSortTable[index].iFirstUsed = i;
	}
}

void EndVertexPermutation(WORD **ppvertexpermutation, WORD **ppinversepermutation)
{
	std::sort(s_pSortTable, s_pSortTable + s_numverts);
	*ppvertexpermutation = new WORD[s_numverts];
	unsigned int i;
	for (i = 0; i < s_numverts; i++)
		(*ppvertexpermutation)[i] = s_pSortTable[i].iOrigIndex;
	*ppinversepermutation = new WORD[s_numverts];
	for (i = 0; i < s_numverts; i++)
		(*ppinversepermutation)[s_pSortTable[i].iOrigIndex] = i;
	delete [] s_pSortTable;
}
