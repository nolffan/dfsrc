//***************************************************************************
//* Bones.cpp	- NovaLogic bone numbering for the ASCII exporter
//*
//* This module gives each bone node a number and a hierarchy depth.
//* The exporter keeps the two values in the node long:
//*   high word = depth in the bone hierarchy (1 = the top)
//*   low word  = the bone number (0xffff = no number)
//*
//* Two naming schemes are known:
//*   - "BN<n>" in the node name gives the bone number n+1.
//*   - Legacy (Character Studio biped): the "Bip01 ..." names map to
//*     fixed bone numbers.
//***************************************************************************

#include "nlascexp.h"

// The class IDs of the biped controllers (bipexp.h is not in the SDK).
#define BIPSLAVE_CONTROL_CLASS_ID	Class_ID(0x9154, 0)
#define BIPBODY_CONTROL_CLASS_ID	Class_ID(0x9156, 0)

BOOL g_legacyBones;		// 0x10013530
BOOL g_option30;		// 0x10013534

int SetBoneDepth(INode* node, int depth);
int BipedBoneIndex(INode* node);
int NumberBonesAtDepth(INode* node, int depth, int index);
const char* BipName();
bool IsBipedObject(INode* node);

// Find tag in name (no case) and read the signed number after it.
// 0x10003d80
int ParseBoneNumber(const char* name, const char* tag, int* found)
{
	char buf[128];
	int neg = 0;
	int n = 0;
	int ok = 0;

	strcpy(buf, name);
	char* p = _tcsstr(_tcsupr(buf), tag);
	if (p) {
		p += strlen(tag);
		ok = 1;
		if (*p == '-')
			neg = 1;
		else if (*p >= '0' && *p <= '9')
			n = *p - '0';
		else if (found) {
			*found = 0;
			return 0;
		}
		for (p++; *p >= '0' && *p <= '9'; p++)
			n = n * 10 + *p - '0';
	}
	if (found)
		*found = ok;
	if (neg)
		n = -n;
	return n;
}

// 0x10003e70
void NumberBones(INode* root)
{
	int index = -1;
	int depth = SetBoneDepth(root, 1);
	for (int i = 1; i <= depth; i++)
		index = NumberBonesAtDepth(root, i, index);
}

// 0x10003eb0
int SetBoneDepth(INode* node, int depth)
{
	int maxDepth = depth;

	if (IsBone(node) || IsBipedNode(node))
		node->SetNodeLong(depth << 16);

	for (int i = 0; i < node->NumberOfChildren(); i++) {
		INode* child = node->GetChildNode(i);
		if (IsBone(child) || (g_legacyBones && BipedBoneIndex(child))) {
			int d = SetBoneDepth(child, depth + 1);
			if (d > maxDepth)
				maxDepth = d;
		}
		else {
			int d = SetBoneDepth(child, depth);
			if (d > maxDepth)
				maxDepth = d;
		}
	}
	return maxDepth;
}

// 0x10003f80
int BipedBoneIndex(INode* node)
{
	char buf[256];
	char* name = node->GetName();

	if (!stricmp(BipName(), name)) return -1;
	sprintf(buf, "%s%s", BipName(), " PELVIS");
	if (!stricmp(buf, name)) return 0;
	sprintf(buf, "%s%s", BipName(), " SPINE");
	if (!stricmp(buf, name)) return 1;
	sprintf(buf, "%s%s", BipName(), " HEAD");
	if (!stricmp(buf, name)) return 2;
	sprintf(buf, "%s%s", BipName(), " R UPPERARM");
	if (!stricmp(buf, name)) return 3;
	sprintf(buf, "%s%s", BipName(), " L UPPERARM");
	if (!stricmp(buf, name)) return 4;
	sprintf(buf, "%s%s", BipName(), " R FOREARM");
	if (!stricmp(buf, name)) return 5;
	sprintf(buf, "%s%s", BipName(), " L FOREARM");
	if (!stricmp(buf, name)) return 6;
	sprintf(buf, "%s%s", BipName(), " R HAND");
	if (!stricmp(buf, name)) return 7;
	sprintf(buf, "%s%s", BipName(), " L HAND");
	if (!stricmp(buf, name)) return 8;
	sprintf(buf, "%s%s", BipName(), " R THIGH");
	if (!stricmp(buf, name)) return 9;
	sprintf(buf, "%s%s", BipName(), " L THIGH");
	if (!stricmp(buf, name)) return 10;
	sprintf(buf, "%s%s", BipName(), " R CALF");
	if (!stricmp(buf, name)) return 11;
	sprintf(buf, "%s%s", BipName(), " L CALF");
	if (!stricmp(buf, name)) return 12;
	sprintf(buf, "%s%s", BipName(), " R FOOT");
	if (!stricmp(buf, name)) return 13;
	sprintf(buf, "%s%s", BipName(), " L FOOT");
	if (!stricmp(buf, name)) return 14;
	sprintf(buf, "%s%s", BipName(), " R CLAVICLE");
	if (!stricmp(buf, name)) return 1;
	sprintf(buf, "%s%s", BipName(), " L CLAVICLE");
	if (!stricmp(buf, name)) return 1;
	sprintf(buf, "%s%s", BipName(), " NECK");
	if (!stricmp(buf, name)) return 1;
	sprintf(buf, "%s%s", BipName(), " R FINGER");
	if (!strnicmp(buf, name, strlen(buf))) return 7;
	sprintf(buf, "%s%s", BipName(), " L FINGER");
	if (!strnicmp(buf, name, strlen(buf))) return 8;
	sprintf(buf, "%s%s", BipName(), " R TOE");
	if (!strnicmp(buf, name, strlen(buf))) return 13;
	sprintf(buf, "%s%s", BipName(), " L TOE");
	if (!strnicmp(buf, name, strlen(buf))) return 14;
	return 0;
}

// 0x100044b0
int NumberBonesAtDepth(INode* node, int depth, int index)
{
	if ((IsBone(node) || IsBipedNode(node)) &&
		depth == (int)node->GetNodeLong() >> 16 &&
		!(node->GetNodeLong() & 0xffff)) {
		if (g_legacyBones) {
			node->SetNodeLong(BipedBoneIndex(node) + (depth << 16));
			index++;
		}
		else {
			int found = 0;
			char* name = node->GetName();
			int n = ParseBoneNumber(name, "BN", &found) - 1;
			if (found)
				node->SetNodeLong(n + (depth << 16));
			else
				node->SetNodeLong((depth << 16) | 0xffff);
			index++;
		}
	}
	for (int i = 0; i < node->NumberOfChildren(); i++) {
		INode* child = node->GetChildNode(i);
		index = NumberBonesAtDepth(child, depth, index);
	}
	return index;
}

// 0x100045d0
const char* BipName()
{
	return "Bip01";
}

// 0x100045e0
bool IsBipedObject(INode* node)
{
	char dum[256];
	char name[256];

	strcpy(dum, "DUM");
	strcpy(name, node->GetName());
	name[strlen(dum)] = '\0';
	if (stricmp(name, dum)) {
		if (node->GetTMController()) {
			if (node->GetTMController()->ClassID() == BIPBODY_CONTROL_CLASS_ID ||
				node->GetTMController()->ClassID() == BIPSLAVE_CONTROL_CLASS_ID)
				return true;
		}
	}
	return false;
}

// 0x100046f0
int IsBone(INode* node)
{
	char buf[256];

	if (!g_legacyBones) {
		int found;
		ParseBoneNumber(node->GetName(), "BN", &found);
		return found;
	}

	char* name = node->GetName();
	if (!stricmp(BipName(), name)) return 1;
	sprintf(buf, "%s%s", BipName(), " PELVIS");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " SPINE");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " HEAD");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " R UPPERARM");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " L UPPERARM");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " R FOREARM");
	if (!stricmp(buf, name)) return 1;
	sprintf(buf, "%s%s", BipName(), " L FOREARM");
	if (!stricmp(buf, name)) return 1;
	sprintf(buf, "%s%s", BipName(), " R HAND");
	if (!stricmp(buf, name)) return 1;
	sprintf(buf, "%s%s", BipName(), " L HAND");
	if (!stricmp(buf, name)) return 1;
	sprintf(buf, "%s%s", BipName(), " R THIGH");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " L THIGH");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " R CALF");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " L CALF");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " R FOOT");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " L FOOT");
	if (!stricmp(buf, name)) return !g_option30;
	return 0;
}

// 0x10004ae0
int IsBipedNode(INode* node)
{
	char buf[256];
	char* name = node->GetName();

	if (!g_legacyBones) {
		int found;
		ParseBoneNumber(node->GetName(), "BN", &found);
		if (found)
			return 1;
		if (IsBipedObject(node))
			return 1;
		return !stricmp(BipName(), node->GetName());
	}

	if (!stricmp(BipName(), name)) return 1;
	sprintf(buf, "%s%s", BipName(), " PELVIS");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " R CLAVICLE");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " L CLAVICLE");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " SPINE");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " HEAD");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " NECK");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " R UPPERARM");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " L UPPERARM");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " R FOREARM");
	if (!stricmp(buf, name)) return 1;
	sprintf(buf, "%s%s", BipName(), " L FOREARM");
	if (!stricmp(buf, name)) return 1;
	sprintf(buf, "%s%s", BipName(), " R HAND");
	if (!stricmp(buf, name)) return 1;
	sprintf(buf, "%s%s", BipName(), " L HAND");
	if (!stricmp(buf, name)) return 1;
	sprintf(buf, "%s%s", BipName(), " R FINGER");
	if (!strnicmp(buf, name, strlen(buf))) return 1;
	sprintf(buf, "%s%s", BipName(), " L FINGER");
	if (!strnicmp(buf, name, strlen(buf))) return 1;
	sprintf(buf, "%s%s", BipName(), " R THIGH");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " L THIGH");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " R CALF");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " L CALF");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " R FOOT");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " L FOOT");
	if (!stricmp(buf, name)) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " R TOE");
	if (!strnicmp(buf, name, strlen(buf))) return !g_option30;
	sprintf(buf, "%s%s", BipName(), " L TOE");
	if (!strnicmp(buf, name, strlen(buf))) return !g_option30;
	return 0;
}
