// PMCost.cpp : the progressive mesh's collapse costs (the retail code at
// 0x408780..0x408cc0): Melax's, with NovaLogic's limits on the triangles
// that a collapse changes and on the borders. Compiled with VC6 RTM, /G6,
// without the precompiled header (build.mk, .dsp).
//

#include "PMesh.h"

#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif
#ifndef max
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif

static List<Triangle *> sides;

// The cost of the collapse of u onto v. *cost2 is the cost without the
// change of the corner angles (CMesh::Simplify's limit)
float ComputeEdgeCollapseCost(Vertex *u, Vertex *v, float *cost2)
{
	int i, j;
	float edgelength = magnitude(v->position - u->position);
	float curvature;
	float angles;
	int count;
	float minnormal;

	*cost2 = 1e11f;
	sides.num = 0;
	curvature = 0.005f;
	for (i = 0; i < u->face.num; i++)
		if (u->face[i]->HasVertex(v))
			sides.Add(u->face[i]);
	angles = 0;
	count = 0;
	minnormal = 1;
	for (i = 0; i < u->face.num; i++) {
		float mincurv = 1;
		for (j = 0; j < sides.num; j++) {
			float dotprod = u->face[i]->normal ^ sides[j]->normal;
			mincurv = min(mincurv, (1 - dotprod) / 2.0f);
		}
		curvature = max(curvature, mincurv);
		if (!u->face[i]->HasVertex(v)) {
			float a = u->face[i]->AngleChange(u, v) * g_fSimplify + 1;
			float n;

			count++;
			angles += a * a * a;
			n = u->face[i]->NormalChange(u, v);
			if (n < minnormal)
				minnormal = n;
			if (u->face[i]->Extent(u, v) > g_fMaxExtent) {
				*cost2 = 1e9f;
				sides.num = 0;
				return 1e10f;
			}
		}
	}
	if (count)
		angles /= count;
	else
		angles = 1;
	*cost2 = edgelength * curvature;
	curvature *= angles;
	if (minnormal < 0.5f)
		curvature = 1;
	if (u->IsBorder()) {
		if (g_bBorders && v->IsBorder()) {
			int straight = 0;

			for (i = 0; i < u->neighbor.num; i++)
				if (u->neighbor[i] != v && u->neighbor[i]->IsBorder()
					&& (normalize(v->position - u->position)
						^ normalize(u->neighbor[i]->position - u->position)) > 0.999)
					straight = 1;
			if (!straight)
				curvature = 1e10f;
		} else
			curvature = 1e10f;
	}
	sides.num = 0;
	return edgelength * curvature;
}

void ComputeEdgeCostAtVertex(Vertex *v)
{
	if (v->neighbor.num == 0) {
		v->collapse = NULL;
		v->objdist2 = 0;
		v->objdist = -0.01f;
		return;
	}
	v->objdist = 1000000;
	v->objdist2 = 1000000;
	v->collapse = NULL;
	for (int i = 0; i < v->neighbor.num; i++) {
		float dist2;
		float dist = ComputeEdgeCollapseCost(v, v->neighbor[i], &dist2);

		if (dist < v->objdist) {
			v->collapse = v->neighbor[i];
			v->objdist = dist;
			v->objdist2 = dist2;
		}
	}
}

void ComputeAllEdgeCollapseCosts()
{
	for (int i = 0; i < vertices.num; i++)
		ComputeEdgeCostAtVertex(vertices[i]);
}
