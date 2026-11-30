// grm.cpp -- the GRM models: the models that are loaded (GRMMODEL, with
// their meshes), the models of the objects (GRMINST), the render targets
// of the model shadows, the .GRM, .MDT and .TGA files. Reconstructed for
// dfsrc from dfbhd.exe (0x4f6150..0x4f75e0). The name of the file is ours.

#include <string.h>
#include "glib.h"
#include "render1.h"

extern "C" {
void *fmem_Free(void *p);                                    // 0x563a20
void *file_LoadFileEx(char *name);                           // 0x564890
}

// Static members of their classes: their destructors at exit have the
// guard bits 1 and 2 of 0xb63df8.
GRMINST GRMINST::all[256];                                   // 0xb63e10 (0x4f6150)
GRMMODEL GRMMODEL::all[64];                                  // 0xb6a230 (0x4f61b0)

int g_Unknownb63dfc;                                         // 0xb63dfc
int g_Unknownb6a214;                                         // 0xb6a214
int g_NumModels;                                             // 0xb63e00
int g_Unknownb6a210;                                         // 0xb6a210
int g_TargetSize[3];                                         // 0xb63e04
GTarget *g_TargetA[3];                                       // 0xb6a218
GTarget *g_TargetB[3];                                       // 0xb6a224

// 0x4f6540
void ResetModels(void)
{
    g_Unknownb6a210 = 0;
    g_NumModels = 0;
}

// 0x4f6550
void ResetUnknownb6a210(void)
{
    g_Unknownb6a210 = 0;
}

// 0x4f6560
void Unknown4f6560(void)
{
    int i;

    for (i = 0; i < g_NumModels; i++)
        GRMMODEL::all[i].mesh.FreeBufs();
}

// 0x4f6590
void Unknown4f6590(void)
{
    int i;

    for (i = 0; i < g_NumModels; i++)
        GRMMODEL::all[i].mesh.LoadTextures();
}

// 0x4f65c0
void Unknown4f65c0(void)
{
    int i;

    for (i = 0; i < g_NumModels; i++)
        GRMMODEL::all[i].mesh.FreeTextures();
}

// 0x4f65f0
void CreateModelTargets(void)
{
    int i;
    int size;

    Ghw_GetDevice();
    size = 0x100;
    for (i = 0; i < 3; i++) {
        g_TargetA[i] = GTarget_NewDepth(size, size, 0);
        g_TargetB[i] = GTarget_NewDepth(size, size, 0);
        g_TargetSize[i] = size;
        size >>= 1;
    }
}

// 0x4f6640
void FreeModelTargets(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (g_TargetA[i]) {
            GTarget_Delete(g_TargetA[i]);
            g_TargetA[i] = 0;
        }
        if (g_TargetB[i]) {
            GTarget_Delete(g_TargetB[i]);
            g_TargetB[i] = 0;
        }
    }
}

// 0x4f6690
void FreeModelInst(GRMOWNER *owner)
{
    if (owner->inst) {
        memset(&GRMINST::all[owner->inst & 0x7fff], 0, sizeof(GRMINST));
        owner->inst = 0;
    }
}

extern "C" void Unknown4f6860(void);                         // 0x4f6860

// 0x4f69c0
void SetInstPos(int index, GRMPOS *pos)
{
    int b = pos->pos.b;
    int a = pos->pos.a;
    GRMINST *inst = &GRMINST::all[index & 0x7fff];

    inst->pos.a = a;
    inst->pos.b = b;
}

// 0x4f69f0
void Unknown4f69f0(void)
{
    int i;

    for (i = 0; i < g_Unknownb6a210; i++) {
        if (GRMINST::all[i].unknown0c)
            GRMINST::all[i].Unknown4f6260();
    }
}

// 0x4f6a20
void Unknown4f6a20(void)
{
    int i;

    g_Unknownb63dfc++;
    g_Unknownb6a214++;
    Unknown4f6860();
    for (i = 0; i < g_Unknownb6a210; i++) {
        if (GRMINST::all[i].unknown0c && GRMINST::all[i].unknown00)
            GRMINST::all[i].Unknown4f63a0();
    }
}

// 0x4f6a80
void SelectInstTargets(int index)
{
    GRMINST *inst = &GRMINST::all[index & 0x7fff];

    if (inst->unknown00) {
        SetModelTarget(g_TargetA[inst->target]);
        SetModelTarget2(g_TargetB[inst->target]);
    } else {
        SetModelTarget(0);
        SetModelTarget2(0);
    }
}

// 0x4f6ae0
void ClearModelTargets(void)
{
    SetModelTarget(0);
    SetModelTarget2(0);
}

// The blend modes by name (.rdata 0x611b30).
static const char s_BlendModes[9][64] = {
    "NORMAL",
};

// 0x4f6b00
int FindBlendMode(char *name)
{
    int i;

    for (i = 0; i < 9; i++) {
        if (!_stricmp(name, s_BlendModes[i]))
            return i;
    }
    return -1;
}

// 0x4f6b40
void InitFont(GAMEFONT *font)
{
    memset(font, 0, sizeof(*font));
}

// 0x4f6b60
void FreeFont(GAMEFONT *font)
{
    if (font->font) {
        GFont *f = font->font;
        f->Free();
        delete f;
        font->font = 0;
    }
    InitFont(font);
}

// 0x4f6ba0: scale is in 1/64 (?)
void LoadFont(char *name, GAMEFONT *font, unsigned scale)
{
    GFont *f = new GFont;
    GFONTFILE *data = (GFONTFILE *)file_LoadFileEx(name);

    f->Load(data);
    fmem_Free(data);
    font->font = f;
    font->sy = font->sx = scale * (1.0f / 64);
}

// 0x4f6c10
void DrawTextAt(GAMEFONT *font, int x, int y, char *text, int color, int flags)
{
    ViewPoint(&g_Viewport, &x, &y);
    DrawFontText(font, x, y, text, color, flags);
}

// 0x4f6c50
void DrawTextAt2(GAMEFONT *font, int x, int y, char *text, int color, int flags)
{
    ViewPoint(&g_Viewport, &x, &y);
    DrawFontText2(font, x, y, text, color, flags);
}

// 0x4f6c90
void DrawTextAt3(GAMEFONT *font, int x, int y, char *text, int color, int flags)
{
    ViewPoint(&g_Viewport, &x, &y);
    DrawFontText3(font, x, y, text, color, flags);
}

float g_TextZ;                                               // 0x64b438

// Not inlined into DrawTextAt (see docs/DFBHD.md: the functions that are
// defined after their caller).
#pragma auto_inline(off)
// 0x4f6cd0: the colour at half its brightness, opaque.
void DrawFontText(GAMEFONT *font, int x, int y, char *text, int color, int flags)
{
    GFont *f = font->font;
    DWORD fl;

    fl = 0;
    color = (color >> 1) & 0x7f7f7f;
    if (flags & 0x100)
        fl = 0x100;
    if (flags & 2)
        f->Draw((float)x, (float)y, color | 0xff000000, (unsigned char *)text,
                font->sx, font->sy, fl | 4, g_TextZ, 0);
    else
        f->Draw((float)x, (float)y, color | 0xff000000, (unsigned char *)text,
                font->sx, font->sy, fl, 0.5f, 0);
}

// 0x4f6dc0: the same, centred (?)
void DrawFontText2(GAMEFONT *font, int x, int y, char *text, int color, int flags)
{
    GFont *f = font->font;
    DWORD fl;

    fl = 1;
    color = (color >> 1) & 0x7f7f7f;
    if (flags & 0x100)
        fl = 0x101;
    if (flags & 2)
        f->Draw((float)x, (float)y, color | 0xff000000, (unsigned char *)text,
                font->sx, font->sy, fl | 4, g_TextZ, 0);
    else
        f->Draw((float)x, (float)y, color | 0xff000000, (unsigned char *)text,
                font->sx, font->sy, fl, 0.5f, 0);
}

// 0x4f6eb0: the same, centred (?)
void DrawFontText3(GAMEFONT *font, int x, int y, char *text, int color, int flags)
{
    GFont *f = font->font;
    DWORD fl;

    fl = 2;
    color = (color >> 1) & 0x7f7f7f;
    if (flags & 0x100)
        fl = 0x102;
    if (flags & 2)
        f->Draw((float)x, (float)y, color | 0xff000000, (unsigned char *)text,
                font->sx, font->sy, fl | 4, g_TextZ, 0);
    else
        f->Draw((float)x, (float)y, color | 0xff000000, (unsigned char *)text,
                font->sx, font->sy, fl, 0.5f, 0);
}

#pragma auto_inline(on)

// 0x4f6d50: the same with the alpha of the colour. near (also 0x4f6e40,
// 0x4f6f30): retail pushes the z in the branches and shares the rest of
// the call (with `fl | 4` in esi); ours has two calls.
void DrawFontTextA(GAMEFONT *font, int x, int y, char *text, int color, int flags)
{
    GFont *f;
    DWORD fl;

    color = ((color >> 1) & 0x7f7f7f) + (color & 0xff000000);
    f = font->font;
    fl = 0;
    if (flags & 0x100)
        fl = 0x100;
    if (flags & 2)
        f->Draw((float)x, (float)y, color, (unsigned char *)text,
                font->sx, font->sy, fl | 4, g_TextZ, 0);
    else
        f->Draw((float)x, (float)y, color, (unsigned char *)text,
                font->sx, font->sy, fl, 0.5f, 0);
}

// 0x4f6e40
void DrawFontText2A(GAMEFONT *font, int x, int y, char *text, int color, int flags)
{
    GFont *f;
    DWORD fl;

    color = ((color >> 1) & 0x7f7f7f) + (color & 0xff000000);
    f = font->font;
    fl = 1;
    if (flags & 0x100)
        fl = 0x101;
    if (flags & 2)
        f->Draw((float)x, (float)y, color, (unsigned char *)text,
                font->sx, font->sy, fl | 4, g_TextZ, 0);
    else
        f->Draw((float)x, (float)y, color, (unsigned char *)text,
                font->sx, font->sy, fl, 0.5f, 0);
}

// 0x4f6f30
void DrawFontText3A(GAMEFONT *font, int x, int y, char *text, int color, int flags)
{
    GFont *f;
    DWORD fl;

    color = ((color >> 1) & 0x7f7f7f) + (color & 0xff000000);
    f = font->font;
    fl = 2;
    if (flags & 0x100)
        fl = 0x102;
    if (flags & 2)
        f->Draw((float)x, (float)y, color, (unsigned char *)text,
                font->sx, font->sy, fl | 4, g_TextZ, 0);
    else
        f->Draw((float)x, (float)y, color, (unsigned char *)text,
                font->sx, font->sy, fl, 0.5f, 0);
}

// 0x4f6fa0: the lines of a text that is broken at spaces to fit the
// width (the next lines start with an indent of two spaces). near:
// registers (font in ecx), and retail tests the first character from
// memory.
int CountLines(GAMEFONT *font, char *text, int width, int indent)
{
    GFont *f;
    char *space;
    int lines;
    int size[2];
    int w;

    f = font->font;
    space = 0;
    lines = 0;
    if (!f)
        return 0;
    f->GetTextSize((unsigned char *)text, size, 0);
    if (size[0] < width + indent)
        return 1;
    w = indent;
    while (*text) {
        if (*text == ' ')
            space = text;
        f->GetCharSize(*text, size);
        w += size[0] + 1;
        if (w > width) {
            if (!space)
                return 1;
            *space = 0;
            lines = 1;
            text = space + 1;
            break;
        }
        text++;
    }
    f->GetCharSize(' ', size);
    return CountLines(font, text, width, strlen("  ") * size[0]) + lines;
}

// 0x4f7080
int TextWidth(char *text, GAMEFONT *font)
{
    int size[2];

    font->font->GetTextSize((unsigned char *)text, size, 0);
    return (int)(size[0] * font->sx);
}

// 0x4f70b0
int FontHeight(int c, GAMEFONT *font)
{
    int size[2];

    font->font->GetCharSize(c, size);
    return (int)(size[1] * font->sy);
}

// 0x4f70e0
void TextSize(char *text, GAMEFONT *font, int *width, int *height)
{
    int size[2];

    font->font->GetTextSize((unsigned char *)text, size, 0);
    *width = (int)(size[0] * font->sx);
    *height = (int)(size[1] * font->sy);
}
