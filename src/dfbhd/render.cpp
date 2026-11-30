// render.cpp -- the lists of the things to draw: the objects of the
// world, the planes of the clip (render_TOC, render_VPT) and the items of
// the render.
// Reconstructed for dfsrc from dfbhd.exe (0x521600..0x526f80).

#include <string.h>
#include "render.h"

// An item of the render (0x88 bytes, at 0xdef320).
struct RITEM {
    int a;                                      // +0x00
    int time;                                   // +0x04
    char unknown08[0x6c - 0x08];
    int b;                                      // +0x6c
    int c;                                      // +0x70
    int c3;                                     // +0x74, c * 3
    int unknown78;                              // +0x78
    int d;                                      // +0x7c
    int unknown80;                              // +0x80
    int unknown84;                              // +0x84
};

D3DXMATRIX g_RenderView;                                     // (an empty constructor, 0x521600)
D3DXMATRIX g_RenderProj;                                     // (an empty constructor, 0x521610)
RITEM g_RenderItems[0x80];                                   // 0xdef320
int g_NumRenderItems2;                                       // 0xdf3720
int g_NumRenderItems;                                        // 0xdf3724
int g_ObjectMasks[0x4b1];                                    // 0xdc3e54

extern OBJECT *g_Player;                                     // 0x96c290
extern OBJECT *g_Objects2;                                   // 0x715908
extern int g_7f2dd4;                                         // 0x7f2dd4
extern int g_Frame;                                          // 0x9f374c

#define OBJHELD(obj) (*(unsigned int *)((char *)(obj) + 0x234))

// 0x5220c0: draws the player when he is in or on obj.
void DrawPlayerIn(OBJECT *obj)
{
    int saved = g_7f2dd4;

    g_7f2dd4 = 0;
    if (g_Player->carrier == obj
        || (OBJHELD(g_Player) && &g_Objects2[OBJHELD(g_Player) >> 20] == obj))
        DrawObject(g_Player, 0xc80000, 0);
    g_7f2dd4 = saved;
}

// 0x5240b0 (near: the order of the stores of the corners): a quad over the whole view in the colour color; mode
// selects the blend (0: material 3, 1 and 2: material 2).
void DrawViewQuad(int a, int b, int c, DWORD color, int mode)
{
    static GVERTEX v[4];
    RECT r;

    Ghw_GetViewport(&r);
    v[2].x = v[0].x = (float)r.left;
    v[1].y = v[0].y = (float)r.top;
    v[1].x = v[3].x = (float)r.right;
    v[3].y = v[2].y = (float)r.bottom;
    v[0].z = v[1].z = v[2].z = v[3].z = 0.5f;
    v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1.0f;
    v[0].diffuse = v[1].diffuse = v[2].diffuse = v[3].diffuse = color;
    v[0].specular = v[1].specular = v[2].specular = v[3].specular = 0;
    switch (mode) {
    case 0:
        Ghw_SelectMaterial(Ghw_GetMaterial(3), 0x300000);
        break;
    case 1:
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
        break;
    case 2:
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
        break;
    }
    Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, v, 4);
}

// 0x524c10: not 0 when the bit of the object is set (and for an object
// out of the table).
int ObjectMask(OBJECT *obj, int bit)
{
    int i = obj - g_Objects2;

    if (i < 0)
        return 1;
    if (i > 0x4b0)
        return 1;
    return (g_ObjectMasks[i] & (1 << bit)) != 0;
}

// 0x526060
void ClearRenderItems(void)
{
    g_NumRenderItems = 0;
    g_NumRenderItems2 = 0;
}

// 0x526070
int AddRenderItem(int a, int b, int c, int d)
{
    RITEM *p = &g_RenderItems[g_NumRenderItems++];

    memset(p, 0, sizeof(RITEM));
    p->a = a;
    p->c = c;
    p->b = b;
    p->c3 = c * 3;
    p->d = d;
    p->time = g_Frame;
    p->unknown80 = 0;
    p->unknown84 = 0;
    return (p - g_RenderItems) | 0x8000;
}
