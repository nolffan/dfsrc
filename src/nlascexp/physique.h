//***************************************************************************
//* physique.h	- dfsrc: the Physique vertex weights of nlascexp.dle
//*
//* NovaLogic's code, as the image shows it. The names are ours.
//*
//* TList: a list with a lock (std::list and a critical section). Additions
//* and removals can wait in two more lists until Flush. Next() takes the
//* first item, puts it at the end and returns it; m_pos counts the items
//* that Next() has not returned yet. At the end, Next() returns m_end.
//*
//* PhysiqueWeights reads, for each vertex of a node's mesh, the bones of the
//* Physique modifier and their weights (a PhysVertex each), and writes them
//* as *MESH_WEIGHTSVERTEX lines.
//***************************************************************************

#ifndef __PHYSIQUE__H
#define __PHYSIQUE__H

#pragma warning(disable: 4786)
#include <list>

// The Physique export interface of Character Studio (phyexp.h is not in the
// 3ds Max SDK): only the slots that the exporter uses.
#define PHYSIQUE_CLASS_ID_A		0x00100
#define PHYSIQUE_CLASS_ID_B		0x00000
#define I_PHYINTERFACE			0x00100100

#define RIGID_TYPE				1
#define DEFORMABLE_TYPE			2
#define BLENDED_TYPE			4
#define FLOATING_TYPE			8

class IPhyVertexExport
{
public:
	virtual ~IPhyVertexExport() {}
	virtual int GetVertexType() = 0;
	virtual void SetVertexInterface() = 0;
};

class IPhyRigidVertex : public IPhyVertexExport
{
public:
	virtual INode* GetNode() = 0;
};

class IPhyBlendedRigidVertex : public IPhyVertexExport
{
public:
	virtual int GetNumberNodes() = 0;
	virtual INode* GetNode(int i) = 0;
	virtual Point3 GetOffsetVector(int i) = 0;
	virtual float GetWeight(int i) = 0;
};

class IPhyContextExport
{
public:
	virtual ~IPhyContextExport() {}
	virtual int GetNumberVertices() = 0;
	virtual void ConvertToRigid(BOOL flag = TRUE) = 0;
	virtual void AllowBlending(BOOL flag = TRUE) = 0;
	virtual IPhyVertexExport* GetVertexInterface(int i) = 0;
	virtual void ReleaseVertexInterface(IPhyVertexExport* vertexExport) = 0;
};

class IPhysiqueExport
{
public:
	virtual int Version() = 0;
	virtual IPhyContextExport* GetContextInterface(INode* nodePtr) = 0;
	virtual bool ReleaseContextInterface(IPhyContextExport* contextExport) = 0;
};

template <class T> class TList
{
public:
	std::list<T>		m_items;	// 0x00
	std::list<T>		m_adds;		// 0x0c
	std::list<T>		m_removes;	// 0x18
	CRITICAL_SECTION	m_cs;		// 0x24
	T					m_cur;		// 0x3c
	T					m_end;		// 0x40
	unsigned int		m_pos;		// 0x44

	__forceinline TList() : m_cur(0), m_end(0), m_pos(0) {
		InitializeCriticalSection(&m_cs);
	}
	TList(T end) : m_cur(end), m_end(end), m_pos(0) {
		InitializeCriticalSection(&m_cs);
	}
	~TList() {
		Flush();
		Count();
	}


	int Count() {
		EnterCriticalSection(&m_cs);
		int n = m_items.size();
		LeaveCriticalSection(&m_cs);
		return n;
	}
	void PushBack(T v) {
		EnterCriticalSection(&m_cs);
		m_items.push_back(v);
		LeaveCriticalSection(&m_cs);
	}
	T PopFront() {
		EnterCriticalSection(&m_cs);
		T v = m_items.front();
		m_items.pop_front();
		LeaveCriticalSection(&m_cs);
		return v;
	}
	T Remove(T r) {
		for (unsigned int i = 0; i < m_items.size(); i++) {
			T v = m_items.front();
			m_items.pop_front();
			if (v == r)
				return r;
			m_items.push_back(v);
		}
		return r;
	}
	void Flush() {
		EnterCriticalSection(&m_cs);
		while (m_removes.size()) {
			Remove(m_removes.front());
			m_removes.pop_front();
			if (m_pos)
				m_pos--;
		}
		while (m_pos--)
			PushBack(PopFront());
		m_pos = 0;
		while (m_adds.size()) {
			m_items.push_back(m_adds.front());
			m_adds.pop_front();
		}
		LeaveCriticalSection(&m_cs);
	}
	T First() {
		Flush();
		m_pos = Count();
		return Next();
	}
	T Next() {
		if (m_pos--) {
			EnterCriticalSection(&m_cs);
			T v = m_items.front();
			m_items.pop_front();
			LeaveCriticalSection(&m_cs);
			m_cur = v;
			PushBack(v);
			return m_cur;
		}
		m_pos = 0;
		return m_end;
	}
};

// One vertex: its bones and their weights (0x94 bytes).
class PhysVertex
{
public:
	TList<INode*>	m_bones;	// 0x04
	TList<float>	m_weights;	// 0x4c

	PhysVertex() : m_weights(0.0f) {}
	// dfsrc: Read calls this. With the two Flush calls one level down,
	// VC6 calls TList<INode*>::Flush (0x1000da50) out of line, as retail
	// does; written in Read, it puts each one inline.
	void Flush() {
		m_bones.Flush();
		m_weights.Flush();
	}
	// dfsrc: retail's destructor (0x1000e050) first empties the two lists:
	//	while (m_bones.Count()) { m_bones.PopFront(); m_weights.PopFront(); }
	// With that body our build also emits ~TList<float> out of line (for the
	// unwind of the body), and retail does not. Not solved yet.
	virtual ~PhysVertex() {}
};

class PhysiqueWeights
{
public:
	TList<PhysVertex*>*	m_verts;	// 0x04
	Point3				m_pos;		// 0x08: the translation of the node at 0

	PhysiqueWeights(INode* node);
	virtual ~PhysiqueWeights() {
		if (m_verts) {
			while (m_verts->Count()) {
				PhysVertex* v = m_verts->PopFront();
				if (v)
					delete v;
			}
			delete m_verts;
			m_verts = NULL;
		}
	}

	void Read(INode* node, Modifier* mod, TimeValue t);
	bool Write(FILE* stream, int indentLevel);
};

INode* HasPhysique(INode* node);
Modifier* FindPhysiqueModifier(INode* node);

#endif
