// grm.cpp -- the GRM models: the models that are loaded (GRMMODEL, with
// their meshes), the models of the objects (GRMINST), the render targets
// of the model shadows, the .GRM, .MDT and .TGA files. Reconstructed for
// dfsrc from dfbhd.exe (0x4f6150..0x4f75e0). The name of the file is ours.

#include "dfint.h"
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <shlwapi.h>
#include "glib.h"
#include "render1.h"
#include "terrain.h"
#include "object.h"
#include "player.h"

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

// The models of the objects sorted by their distance from the camera.
struct GRMSORT {
    GRMINST *inst;                              // +0x00
    int dist;                                   // +0x04
};
GRMSORT g_ModelSort[256];                                    // 0xb78a30
#include "camera.h"                                     // g_CamMode .. g_CamHeight
extern "C" VIEWCAM g_Camera;                                 // 0x715930

// 0x4f6860: the models of the objects sorted by their distance (0x40000000:
// not drawn); the three nearest get the render targets of the shadows.
// near: the last loop has ecx and edx swapped (the pointer to the entries
// and the slot). A block-scope local for the slot and k++ after the if do
// not give it. Tried in wave 2: a function-level local for the slot (n =
// k++, and n = k; k++), the test != with the arms swapped, k = i = 0.
void Unknown4f6860(void)
{
    GRMINST *inst;
    GRMSORT t;
    int i, j, k, a, b, sorted, pass;

    for (i = 0; i < g_Unknownb6a210; i++) {
        inst = &GRMINST::all[i];
        g_ModelSort[i].inst = inst;
        a = abs(inst->pos.a - g_Camera.pos.x);
        b = abs(inst->pos.b - g_Camera.pos.y);
        if (a > b)
            g_ModelSort[i].dist = a + (b >> 1);
        else
            g_ModelSort[i].dist = b + (a >> 1);
        if (inst->obj) {
            if (inst->obj->flags & 2)
                g_ModelSort[i].dist = 0x40000000;
            if (inst->obj == g_PlayerState.player && !g_CamMode)
                g_ModelSort[i].dist = 0x40000000;
        } else
            g_ModelSort[i].dist = 0x40000000;
    }
    for (pass = 0; pass < g_Unknownb6a210 - 1; pass++) {
        sorted = 1;
        for (j = 0; j < g_Unknownb6a210 - 1; j++) {
            if (g_ModelSort[j].dist > g_ModelSort[j + 1].dist) {
                t = g_ModelSort[j];
                g_ModelSort[j] = g_ModelSort[j + 1];
                g_ModelSort[j + 1] = t;
                sorted = 0;
            }
        }
        if (sorted)
            break;
    }
    k = 0;
    for (i = 0; i < g_Unknownb6a210; i++) {
        inst = g_ModelSort[i].inst;
        if (k < 3 && g_ModelSort[i].dist < 0x40000000) {
            j = k++;
            if (inst->target == j) {
                inst->unknown08 = 0;
                inst->unknown00 = 1;
            } else {
                inst->target = j;
                inst->unknown08 = 1;
                inst->unknown00 = 1;
            }
        } else {
            inst->target = -1;
            inst->unknown00 = 0;
            inst->unknown08 = 0;
        }
        inst->unknown18 = g_ModelSort[i].dist;
    }
}

// 0x4f6260: the next frame of the eyes: the blink (the frames of the
// lids: 5 when the object is dead, else one at random) and the look.
void GRMINST::Unknown4f6260()
{
    unknown28 += 0.125f;
    if (!(g_Unknownb6a214 & 0x3f)) {
        wantx = (rand() - 0x4000) * (1.0f / 16384);
        wanty = (rand() - 0x4000) * (1.0f / 16384);
    }
    if (unknown28 >= 1.0f) {
        unknown28 = 0;
        unknown20 = unknown24;
        if (obj->flags & 4)
            unknown24 = 5;
        else if (unknown2c != -1) {
            unknown24 = unknown2c;
            if (--unknown30 < 0)
                unknown2c = -1;
        } else
            unknown24 = unknown34;
        if (unknown24 == -1)
            unknown24 = (GetTickCount() >> 10) % 9;
    }
    if (obj->flags & 4) {
        eyex += (0.0f - eyex) * 0.05f;
        eyey += (-2.2f - eyey) * 0.05f;
    } else if (look) {
        look--;
        eyex += (lookx - eyex) * 0.25f;
        eyey += (looky - eyey) * 0.25f;
    } else {
        eyex += (wantx - eyex) * 0.25f;
        eyey += (wanty - eyey) * 0.25f;
    }
    if (unknown20 == unknown24)
        unknown28 = 1.0f;
}

// 0x4f66d0: the model of the file (its name with .GRM), loaded once;
// -1 when it does not load.
int LoadModel(char *file)
{
    char name[0x104];
    int i, found;

    strcpy(name, file);
    PathStripPathA(name);
    PathRemoveExtensionA(name);
    PathAddExtensionA(name, ".GRM");
    found = -1;
    for (i = 0; i < g_NumModels; i++) {
        if (!_stricmp(name, GRMMODEL::all[i].name))
            found = i;
    }
    if (found < 0) {
        found = g_NumModels;
        strcpy(GRMMODEL::all[found].name, name);
        if (GRMMODEL::all[found].mesh.Load(name))
            return -1;
        g_NumModels++;
    }
    return found;
}

// 0x4f67e0: a new model of an object (its index + 0x8000), 0 when there
// is no free one or the model does not load.
int NewModelInst(DFINT a, char *file)
{
    GRMINST *inst;
    int m, r = 0;

    if (g_Unknownb6a210 < 0x100) {
        inst = &GRMINST::all[g_Unknownb6a210];
        m = LoadModel(file);
        if (m < 0)
            return 0;
        inst->unknown0c = a;
        inst->unknown00 = 0;
        inst->mesh = &GRMMODEL::all[m].mesh;
        r = g_Unknownb6a210++ | 0x8000;
    }
    return r;
}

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

// The blend modes by name (.rdata 0x611b30): the expressions of a face.
static const char s_BlendModes[9][64] = {
    "NORMAL", "HAPPY", "SAD", "SMIRK", "ANGRY", "SURPRISE", "DISGUST",
    "FEAR", "AGGRESSIVE",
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

// 0x4f63a0: the eyes of the model into its two render targets (A: the
// first pass, B: the second), each fourth frame when it is far. near:
// retail keeps 0 in ebx for the tests and the rectangle, and 0x808080
// in edi from the start (ours pushes the constants). inet_Receive
// (inet.cpp) has the same difference.
void GRMINST::Unknown4f63a0()
{
    float t;
    RECT r;
    DWORD color = 0x808080;
    int size;

    if (!obj || !unknown00)
        return;
    if (obj != g_PlayerState.player && ((this - GRMINST::all) ^ g_Unknownb63dfc) & 3 && !unknown08 && unknown18 > 0x14000)
        return;
    size = g_TargetSize[target];
    r.right = size;
    r.bottom = size;
    r.left = 0;
    r.top = 0;
    mesh->FindParts((char *)s_BlendModes[unknown20], (char *)s_BlendModes[unknown24]);
    t = unknown28;
    GetTickCount();
    mesh->SetUnknown378(eyex * 0.02f, eyey * 0.01f);
    GTarget_Select(g_TargetB[target], color, 0.99996f);
    if (!Ghw_BeginScene()) {
        Ghw_Draw2D(0, 1, 0);
        Ghw_Draw2D(1, 1, 0);
        SetRendRect(&r);
        mesh->DrawEyes(t, 1);
        Ghw_EndScene();
    }
    GTarget_End(g_TargetB[target]);
    GTarget_Select(g_TargetA[target], color, 0.99996f);
    if (!Ghw_BeginScene()) {
        SetRendRect(&r);
        mesh->DrawEyes(t, 0);
        Ghw_EndScene();
    }
    GTarget_End(g_TargetA[target]);
    Ghw_SelectMaterial(Ghw_GetMaterial(1), 0);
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

// 0x4f6ba0: scale is 16.16
void LoadFont(char *name, GAMEFONT *font, unsigned scale)
{
    GFont *f = new GFont;
    GFONTFILE *data = (GFONTFILE *)file_LoadFileEx(name);

    f->Load(data);
    fmem_Free(data);
    font->font = f;
    font->sy = font->sx = scale * (1.0f / 65536);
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

float g_TextZ = 0.5f;                                        // 0x64b438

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

// 0x4f6d50: the same with the alpha of the colour. The colour is set after
// f and fl (as in DrawFontText): then VC6 shares the call of the two
// branches, as retail.
void DrawFontTextA(GAMEFONT *font, int x, int y, char *text, int color, int flags)
{
    GFont *f;
    DWORD fl;

    f = font->font;
    fl = 0;
    color = ((color >> 1) & 0x7f7f7f) + (color & 0xff000000);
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

    f = font->font;
    fl = 1;
    color = ((color >> 1) & 0x7f7f7f) + (color & 0xff000000);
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

    f = font->font;
    fl = 2;
    color = ((color >> 1) & 0x7f7f7f) + (color & 0xff000000);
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
// width (the next lines start with an indent of two spaces). The test of
// the loop reads the character through another type (a short, masked to
// its low byte): VC6 then does not join it with the reads of the body. It
// tests the character in memory (cmpb) and loads it again at the top of
// the body, as retail. With *text, a char or an unsigned char cast, VC6
// loads it once. (A plain char read reads the same byte; the short read
// also reads the byte after the character.) The stores of space and lines
// before f = font->font give retail's registers.
int CountLines(GAMEFONT *font, char *text, int width, int indent)
{
    GFont *f;
    char *space;
    int lines;
    int size[2];
    int w;

    space = 0;
    lines = 0;
    f = font->font;
    if (!f)
        return 0;
    f->GetTextSize((unsigned char *)text, size, 0);
    if (size[0] < width + indent)
        return 1;
    w = indent;
    while (*(short *)text & 0xff) {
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

// 0x4f7120: the text in the box (x0, y0)-(x1, y1), broken at spaces (or
// at '\r') to fit the width; align 4 centres the lines, 5 puts them at the
// right. The lines before start are not drawn; an empty line is half a
// line high. The result is the number of lines when the box is full, else
// 0. A retail bug: font->sx and font->font are read before the test of
// font.
int Unknown4f7120(char *text, GAMEFONT *font, int x0, int y0, int x1, int y1, int align, int color, int start)
{
    int y = y0;
    int x = x0;
    GFont *f;
    int lines;
    int width = x1 - x0;
    int space;
    int lh;
    int maxw;
    int w;
    int i;
    char *p, *line, *end;
    char c, save;
    int size[2];
    int tsize[2];
    GTEXTSTATE st;

    line = text;
#ifdef DFSRC_MODERN
    // the tests before the reads (RETAIL_BUGS.md)
    if (!font || !font->font)
        return 0;
#endif
    maxw = (int)(width / font->sx);
    f = font->font;
    if (!font)
        return 0;
    if (!text)
        return 0;
    if (maxw <= 0)
        return 0;
    f->GetCharSize('I', size);
    lh = (int)(size[1] * font->sy);
    size[1] = lh >> 1;
    st.color = st.baseColor = ((color >> 1) & 0x7f7f7f) + (color & 0xff000000);
    st.raw = 0;
    st.underline = 0;
    st.italic = 0;
    st.bold = 0;
    st.tab = f->m_Tab;
    i = 0;
    lines = 0;
    space = 0;
    w = 0;
    for (;;) {
        p = text + i;
        if (*p == ' ')
            space = i;
        if (*p) {
            c = text[i + 1];
            text[i + 1] = 0;
            f->GetTextSize((unsigned char *)line, tsize, 0);
            w = tsize[0];
            text[i + 1] = c;
        }
        if (w > maxw) {
            if (space) {
                end = text + space;
                i = space;
            } else {
                end = p;
            }
        } else {
            if (*p != '\r' && *p)
                goto next;
            end = p;
        }
        if (lines >= start) {
            if (line == end) {
                y += size[1];
            } else {
                save = *end;
                *end = 0;
                switch (align) {
                case 4:
                    x = x0 + (width >> 1);
                    f->Draw((float)x, (float)y, color, (unsigned char *)line, font->sx, font->sy, 1, 0.5f, &st);
                    break;
                case 5:
                    x = x0 + width;
                    f->Draw((float)x, (float)y, color, (unsigned char *)line, font->sx, font->sy, 2, 0.5f, &st);
                    break;
                default:
                    f->Draw((float)x, (float)y, color, (unsigned char *)line, font->sx, font->sy, 0, 0.5f, &st);
                    break;
                }
                y += lh;
                *end = save;
            }
        }
        lines++;
        if (!text[i])
            return 0;
        if (y0 != y1 && y + lh > y1)
            return lines;
        line = end + 1;
        w = 0;
        if (*line == '\n')
            line++;
        space = 0;
next:
        i++;
    }
}

// 0x4f7360: the text in the box (x0, y0)-(x1, y1) with the font f, as
// Unknown4f7120. The first line starts at the tab of the font when indent1
// is set, the lines after a drawn line when indent2 is set. A line that is
// not wider than its indent is drawn at the left and is half a line high.
// near: retail keeps i in esi and reads f from its parameter; ours keeps
// f in edi and i in a stack slot.
int DrawWrappedText(char *text, GFont *f, int x0, int y0, int x1, int y1, int align, int color,
                    int start, int indent1, int indent2)
{
    int y = y0;
    int x = x0;
    int space;
    int i;
    int lines;
    int width = x1 - x0;
    int half;
    int lh;
    char *p;
    int indent;
    int w;
    char *line, *end;
    char c, save;
    int size[2];
    int tsize[2];
    GTEXTSTATE st;

    line = text;
    indent = indent1 ? f->m_Tab : 0;
    if (!f)
        return 0;
    if (!text)
        return 0;
    if (width <= 0)
        return 0;
    f->GetCharSize('I', size);
    lh = size[1];
    half = lh >> 1;
    st.color = st.baseColor = color;
    st.tab = f->m_Tab;
    st.raw = 0;
    st.underline = 0;
    st.italic = 0;
    st.bold = 0;
    i = 0;
    lines = 0;
    w = 0;
    space = 0;
    for (;;) {
        p = text + i;
        if (*p == ' ')
            space = i;
        if (*p) {
            c = text[i + 1];
            text[i + 1] = 0;
            f->GetTextSize((unsigned char *)line, tsize, 0);
            w = tsize[0] + indent;
            text[i + 1] = c;
        }
        if (w > width) {
            if (space) {
                end = text + space;
                i = space;
            } else {
                end = p;
            }
        } else {
            if (*p != '\r' && *p)
                goto next;
            end = p;
        }
        if (lines >= start) {
            if (line == end) {
                y += half;
                indent = indent1 ? f->m_Tab : 0;
            } else {
                save = *end;
                *end = 0;
                if (w <= indent) {
                    f->DrawSoft((float)indent + x, (float)y, color, (unsigned char *)line, 0, &st);
                    y += half;
                    *end = save;
                    indent = indent1 ? f->m_Tab : 0;
                } else {
                    switch (align) {
                    case 4:
                        x = x0 + (width >> 1);
                        f->DrawSoft((float)indent + x, (float)y, color, (unsigned char *)line, 1, &st);
                        break;
                    case 5:
                        x = x0 + width;
                        f->DrawSoft((float)indent + x, (float)y, color, (unsigned char *)line, 2, &st);
                        break;
                    default:
                        f->DrawSoft((float)indent + x, (float)y, color, (unsigned char *)line, 0, &st);
                        break;
                    }
                    y += lh;
                    *end = save;
                    indent = indent2 ? f->m_Tab : 0;
                }
            }
        }
        lines++;
        if (!text[i])
            return 0;
        if (y0 != y1 && y + lh > y1)
            return lines;
        line = end + 1;
        w = 0;
        if (*line == '\n')
            line++;
        space = 0;
next:
        i++;
    }
}
