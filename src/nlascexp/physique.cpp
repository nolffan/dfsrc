//***************************************************************************
//* physique.cpp	- dfsrc: the Physique vertex weights of nlascexp.dle
//*
//* NovaLogic's code (*MESH_WEIGHTS). See physique.h.
//***************************************************************************

#include "nlascexp.h"
#include "modstack.h"
#include "physique.h"

// 0x1000ccf0
PhysiqueWeights::PhysiqueWeights(INode* node) : m_verts(NULL)
{
	if (!node)
		return;
	INode* phyNode = HasPhysique(node);
	if (!phyNode)
		return;

	Matrix3 tm = node->GetNodeTM(0);
	Point3 pos = tm.GetTrans();
	m_pos.x = pos.x;
	m_pos.y = pos.y;
	m_pos.z = pos.z;

	Modifier* mod = FindPhysiqueModifier(node);
	if (!mod)
		return;

	m_verts = new TList<PhysVertex*>;
	Read(phyNode, mod, 0);
}

// 0x1000ce40
void PhysiqueWeights::Read(INode* node, Modifier* mod, TimeValue t)
{
	ObjectState os = node->EvalWorldState(t);

	IPhysiqueExport* phyExport = (IPhysiqueExport*)mod->GetInterface(I_PHYINTERFACE);
	if (phyExport) {
		IPhyContextExport* context = phyExport->GetContextInterface(node);
		if (context) {
			context->ConvertToRigid(FALSE);
			for (int i = 0; i < os.obj->NumPoints(); i++) {
				IPhyVertexExport* vtx = context->GetVertexInterface(i);
				PhysVertex* pv = new PhysVertex;
				if (vtx) {
					if (vtx->GetVertexType() & BLENDED_TYPE) {
						IPhyBlendedRigidVertex* bv = (IPhyBlendedRigidVertex*)vtx;
						for (int j = 0; j < bv->GetNumberNodes(); j++) {
							INode* bone = bv->GetNode(j);
							float weight = bv->GetWeight(j);
							if (weight > 0.0001 && bone) {
								while (bone && !IsBone(bone))
									bone = bone->GetParentNode();
								if (bone) {
									bone->GetName();
									pv->m_bones.PushBack(bone);
									pv->m_weights.PushBack(weight);
									pv->m_bones.Flush();
									pv->m_weights.Flush();
								}
							}
						}
					}
					else {
						IPhyRigidVertex* rv = (IPhyRigidVertex*)vtx;
						INode* bone = rv->GetNode();
						while (bone && !IsBone(bone))
							bone = bone->GetParentNode();
						if (bone) {
							bone->GetName();
							pv->m_bones.PushBack(bone);
							pv->m_weights.PushBack(1.0f);
							pv->m_bones.Flush();
							pv->m_weights.Flush();
						}
					}
					context->ReleaseVertexInterface(vtx);
				}
				m_verts->PushBack(pv);
			}
			phyExport->ReleaseContextInterface(context);
		}
		mod->ReleaseInterface(I_PHYINTERFACE, phyExport);
	}
}

// 0x1000d210
bool PhysiqueWeights::Write(FILE* stream, int indentLevel)
{
	if (!m_verts)
		return false;

	TSTR indent = AsciiExp::GetIndent(indentLevel + 1);
	int num = 0;
	PhysVertex* pv = m_verts->First();
	while (pv) {
		short bones[4];
		float weights[4];
		for (int k = 0; k < 4; k++) {
			if (pv->m_bones.Count()) {
				INode* bone = pv->m_bones.PopFront();
				bones[k] = (short)bone->GetNodeLong();
				weights[k] = pv->m_weights.PopFront();
			}
			else {
				bones[k] = -1;
				weights[k] = 0.0f;
			}
		}
		fprintf(stream, "%s\t%s\t%d\t%d\t%d\t%d\t%d\t%4.4f\t%4.4f\t%4.4f\t%4.4f\n",
			indent.data(), ID_MESH_WEIGHTSVERTEX, num,
			bones[0], bones[1], bones[2], bones[3],
			weights[0], weights[1], weights[2], weights[3]);
		pv = m_verts->Next();
		num++;
	}
	return true;
}

// 0x1000d5c0
INode* HasPhysique(INode* node)
{
	Object* obj = node->GetObjectRef();
	if (obj && obj->SuperClassID() == GEN_DERIVOB_CLASS_ID) {
		IDerivedObject* derived = (IDerivedObject*)obj;
		for (int i = 0; i < derived->NumModifiers(); i++) {
			if (derived->GetModifier(i)->ClassID() == Class_ID(PHYSIQUE_CLASS_ID_A, PHYSIQUE_CLASS_ID_B))
				return node;
		}
	}
	return NULL;
}

// 0x1000d640
Modifier* FindPhysiqueModifier(INode* node)
{
	node = HasPhysique(node);
	if (node) {
		IDerivedObject* derived = (IDerivedObject*)node->GetObjectRef();
		for (int i = 0; i < derived->NumModifiers(); i++) {
			Modifier* mod = derived->GetModifier(i);
			if (mod->ClassID() == Class_ID(PHYSIQUE_CLASS_ID_A, PHYSIQUE_CLASS_ID_B))
				return mod;
		}
	}
	return NULL;
}
