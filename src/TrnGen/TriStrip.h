// TriStrip.h : Microsoft's Xbox triangle stripper (mstristrip.cpp), as
// NovaLogic adapted it: no STL containers, and the vertex permutation in
// three steps over the groups of a mesh
//

#if !defined(AFX_TRISTRIP_H__TRNGEN__INCLUDED_)
#define AFX_TRISTRIP_H__TRNGEN__INCLUDED_

int Stripify(int numtris, WORD *ptriangles, int *pnumindices, WORD **ppstripindices);
void BeginVertexPermutation(unsigned int numverts);
void AddVertexPermutation(unsigned int numindices, WORD *pindices);
void EndVertexPermutation(WORD **ppvertexpermutation, WORD **ppinversepermutation);

#endif // !defined(AFX_TRISTRIP_H__TRNGEN__INCLUDED_)
