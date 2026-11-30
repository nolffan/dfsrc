// rendutil.cpp -- the renderer, small parts: the meshes of the GRM models
// ("xxx") and the clip rectangle. Reconstructed for dfsrc from dfbhd.exe
// (0x4f8500..0x4f8ec0). The name of the file is ours.

#include <string.h>
#include "render1.h"

RECT g_RendRect;                                             // 0xb79e28

// 0x4f87d0
void GRMMESH::SetUnknown378(int a, int b)
{
    unknown378 = a;
    unknown37c = b;
}

// 0x4f87f0
void SetRendRect(RECT *r)
{
    g_RendRect = *r;
}
