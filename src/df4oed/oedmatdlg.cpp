// oedmatdlg.cpp -- the material dialog of the object editor (EditMaterial):
// the controls to the material and back, and the text of the functions
// of time of a material.
// Reconstructed for dfsrc from df4oed.exe (0x402590..). The name of the
// file is ours.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <direct.h>
#include "oed.h"

#pragma auto_inline(off)

#define IDC_MAT_TEXTURE         2002
#define IDC_MAT_ALPHATEXTURE    2005
#define IDC_MAT_RED             2007
#define IDC_MAT_GREEN           2008
#define IDC_MAT_BLUE            2009
#define IDC_MAT_TEXTURE2        2010
#define IDC_MAT_2SIDED          2011
#define IDC_MAT_ALPHATEXTURE2   2014
#define IDC_MAT_ALPHATEST       2016
#define IDC_MAT_ALPHAREF        2023
#define IDC_MAT_DONTDRAW        2024
#define IDC_MAT_ANIMSEQ         2043
#define IDC_MAT_ANIMFRAMES      2046
#define IDC_MAT_ANIMTIME        2047
#define IDC_MAT_MOVEIGNORE      2055
#define IDC_MAT_BACKMOVEIGNORE  2056
#define IDC_MAT_TRANSPARENCY    2058
#define IDC_MAT_GAMEDIFFUSE     2061
#define IDC_MAT_NOSCARRING      2062
#define IDC_MAT_UVCLAMP         1004
#define IDC_MAT_UVCLAMP2        1005
#define IDC_MAT_ALPHAINVERT     1020
#define IDC_MAT_NOTREFLECTABLE  1168
#define IDC_MAT_NORECEIVE       1169
#define IDC_MAT_MAGICTREE       1170
#define IDC_MAT_LESSFOG         1171
#define IDC_MAT_COLORTYPE       1002
#define IDC_MAT_ALPHATYPE       1003
#define IDC_MAT_BLENDING        1007
#define IDC_MAT_USEALPHA        1008
#define IDC_MAT_USEALPHA2       1009
#define IDC_MAT_PHYSICAL        1021
#define IDC_MAT_MAPU            1099
#define IDC_MAT_MAPV            1100
#define IDC_MAT_MAPU2           1101
#define IDC_MAT_MAPV2           1102
#define IDC_MAT_RGBGEN          1106
#define IDC_MAT_ALPHAGEN        1107
#define IDC_MAT_EFFECTS         1108
#define IDC_MAT_DESCRIPTION     2022
#define IDC_MAT_ALPHATEXTURE2B  2014

NAMEVAL g_ColorTypes[] = {                      // 0x4b20c0
    { "Color - None", 0 },
    { "Color - Solid", 1 },
    { "Color - Texture", 2 },
    { "", -1 },
};

NAMEVAL g_AlphaTypes[] = {                      // 0x4b20e0
    { "Alpha - None", 0 },
    { "Alpha - Solid", 1 },
    { "Alpha - Texture", 2 },
    { "", -1 },
};

NAMEVAL g_BlendModes[] = {                      // 0x4b2100
    { "Opaque", 1 },
    { "Alpha Blend", 2 },
    { "Premultiplied AB", 3 },
    { "Additive", 4 },
    { "Multiplicative", 5 },
    { "", -1 },
};

NAMEVAL g_PhysicalTypes[] = {                   // 0x4b2130
    { "None", 0 },
    { "Metal", 1 },
    { "Hard Metal", 512 },
    { "Stone", 4 },
    { "Glass", 2048 },
    { "Foliage", 8 },
    { "Wood", 2 },
    { "Cloth", 1024 },
    { "Water", 65536 },
    { "Flesh", 131072 },
    { "Dirt", 262144 },
    { "", -1 },
};

#define WAVES(op, base) \
    { op " Wave - Square", (base) + 1 }, \
    { op " Wave - Sine", (base) + 2 }, \
    { op " Wave - Triangle", (base) + 3 }, \
    { op " Wave - Saw", (base) + 4 }, \
    { op " Wave - Inverse Saw", (base) + 5 }, \
    { op " Wave - Random", (base) + 6 }, \
    { op " Wave - Smooth Random", (base) + 7 }, \
    { op " Wave - Half Sine", (base) + 8 }, \
    { op " Wave - Pulse", (base) + 9 }, \
    { op " Wave - Vibrate", (base) + 10 }, \
    { op " Wave - Heartbeat", (base) + 15 }

NAMEVAL g_RgbGenStyles[] = {                    // 0x4b2190
    { "None", 0 },
    { "Set", 24 },
    WAVES("Set", 48),
    { "------------------------", 64 },
    WAVES("Add", 64),
    { "------------------------", 112 },
    { "Set - Control Register", 113 },
    { "Add - Control Register", 114 },
    { "", -1 },
};

NAMEVAL g_AlphaGenStyles[] = {                  // 0x4b2278
    { "None", 0 },
    { "Set", 24 },
    WAVES("Set", 48),
    { "------------------------", 112 },
    { "Set - Control Register", 113 },
    { "", -1 },
};

NAMEVAL g_MapFuncStyles[] = {                   // 0x4b22f8
    { "None", 0 },
    { "Slide", 16 },
    { "Slide (inverse)", 17 },
    { "Rotate CW", 32 },
    { "Rotate CCW", 33 },
    { "------------------------", 48 },
    WAVES("Set", 48),
    { "------------------------", 64 },
    WAVES("Add", 64),
    { "------------------------", 80 },
    WAVES("Skew", 80),
    { "------------------------", 96 },
    WAVES("Mult", 96),
    { "------------------------", 112 },
    { "Set - Control Register", 113 },
    { "Add - Control Register", 114 },
    { "Skew - Control Register", 115 },
    { "Mult - Control Register", 116 },
    { "", -1 },
};

NAMEVAL g_ReflectTypes[] = {                    // 0x4b24d0
    { "None", 0 },
    { "Specular Sharp - $$", 258 },
    { "Set Environment Sharp  - $$", 1 },
    { "Add Environment Sharp  - $$$", 2 },
    { "", -1 },
};

NAMEVAL g_ActionPlaneTypes[] = {                // 0x4b24f8
    { "None", 0 },
    { "Mirror Reflection", 1 },
    { "", -1 },
};

NAMEVAL g_ProjectorTypes[] = {                  // 0x4b2510
    { "None", 0 },
    { "Directional Light", 1 },
    { "", -1 },
};

NAMEVAL g_ShaderTypes[] = {                     // 0x4b2528
    { "None", 0 },
    { "Diffuse Bump Map", 1 },
    { "Diffuse+Specular Bump", 4 },
    { "Phong Bump Map", 2 },
    { "Chrome Bump", 5 },
    { "Dirty Metal", 20 },
    { "Diff/Spec/Glossmap Bump", 6 },
    { "MDT Diffuse Bump Map", 8 },
    { "MDT Phong Bump Map", 11 },
    { "MDT Phong Bump Map + RT", 12 },
    { "Ghost", 14 },
    { "", -1 },
};

NAMEVAL g_SkinShaderTypes[] = {                 // 0x4b2588
    { "None", 0 },
    { "Skin MDT Phong Bump Map", 11 },
    { "Skin MDT Phong Bump Map + RT", 12 },
    { "Skin Local Phong Bump Map", 16 },
    { "Skin Local Diffuse Bump Map", 15 },
    { "", -1 },
};

char g_FuncGenText[256];                 // 0x4d0c80
char g_RgbGenText[512];                  // 0x4d0d80
char g_MaterialFxText[512];              // 0x4d0f80
MATWAVES g_MatWaves;                            // 0x4bf07c

// 0x402590: the controls to the material (to the first pass, and to the
// second pass if there is one).
void MaterialDlgRead(HWND hDlg, MATERIAL *sel)
{
    MATERIAL *m;
    char buf[32];
    int second;
    UINT ref;

    m = sel;
    if (sel->multitexture & MT_SECONDPASS)
        m = sel - 1;
    if (m->multitexture && (m[1].multitexture & MT_SECONDPASS))
        second = TRUE;
    else
        second = FALSE;
    GetDlgItemText(hDlg, IDC_MAT_RED, buf, 30);
    m->color[0] = (BYTE)atol(buf);
    GetDlgItemText(hDlg, IDC_MAT_GREEN, buf, 30);
    m->color[1] = (BYTE)atol(buf);
    GetDlgItemText(hDlg, IDC_MAT_BLUE, buf, 30);
    m->color[2] = (BYTE)atol(buf);
    GetDlgItemText(hDlg, IDC_MAT_TRANSPARENCY, buf, 30);
    m->transparency = atol(buf);
    GetDlgItemText(hDlg, IDC_MAT_ANIMFRAMES, buf, 30);
    m->animframes = atol(buf);
    GetDlgItemText(hDlg, IDC_MAT_ANIMTIME, buf, 30);
    m->animtime = atol(buf);
    GetDlgItemText(hDlg, IDC_MAT_ANIMSEQ, buf, 30);
    m->animseq = atol(buf);
    if (IsDlgButtonChecked(hDlg, IDC_MAT_2SIDED) == BST_CHECKED)
        m->render |= MR_2SIDED;
    else
        m->render &= ~MR_2SIDED;
    if (IsDlgButtonChecked(hDlg, IDC_MAT_GAMEDIFFUSE) == BST_CHECKED)
        m->render &= ~MR_NOGAMEDIFFUSE;
    else
        m->render |= MR_NOGAMEDIFFUSE;
    if (IsDlgButtonChecked(hDlg, IDC_MAT_ALPHATEST) == BST_CHECKED) {
        m->render |= MR_ALPHATEST;
        if (IsDlgButtonChecked(hDlg, IDC_MAT_ALPHAINVERT) == BST_CHECKED)
            m->render |= MR_ALPHAINVERT;
        else
            m->render &= ~MR_ALPHAINVERT;
        ref = GetDlgItemInt(hDlg, IDC_MAT_ALPHAREF, NULL, FALSE);
        if ((int)ref > 255)
            ref = 255;
        m->alphatest = (BYTE)ref;
    } else {
        m->render &= ~(MR_ALPHATEST | MR_ALPHAINVERT);
    }
    if (IsDlgButtonChecked(hDlg, IDC_MAT_DONTDRAW) == BST_CHECKED)
        m->render |= MR_DONTDRAW;
    else
        m->render &= ~MR_DONTDRAW;
    if (IsDlgButtonChecked(hDlg, IDC_MAT_NOTREFLECTABLE) == BST_CHECKED)
        m->render |= MR_NOTREFLECTABLE;
    else
        m->render &= ~MR_NOTREFLECTABLE;
    if (IsDlgButtonChecked(hDlg, IDC_MAT_MAGICTREE) == BST_CHECKED)
        m->render |= MR_MAGICTREELIGHT;
    else
        m->render &= ~MR_MAGICTREELIGHT;
    if (IsDlgButtonChecked(hDlg, IDC_MAT_LESSFOG) == BST_CHECKED)
        m->render |= MR_LESSFOG;
    else
        m->render &= ~MR_LESSFOG;
    if (IsDlgButtonChecked(hDlg, IDC_MAT_MOVEIGNORE) == BST_CHECKED)
        m->physical |= MP_MOVEIGNORE;
    else
        m->physical &= ~MP_MOVEIGNORE;
    if (IsDlgButtonChecked(hDlg, IDC_MAT_BACKMOVEIGNORE) == BST_CHECKED)
        m->physical |= MP_BACKMOVEIGNORE;
    else
        m->physical &= ~MP_BACKMOVEIGNORE;
    if (IsDlgButtonChecked(hDlg, IDC_MAT_NOSCARRING) == BST_CHECKED)
        m->physical |= MP_NOSCARRING;
    else
        m->physical &= ~MP_NOSCARRING;
    m->noreceive = IsDlgButtonChecked(hDlg, IDC_MAT_NORECEIVE) == BST_CHECKED;
    GetDlgItemText(hDlg, IDC_MAT_TEXTURE, m->texture, 15);
    GetDlgItemText(hDlg, IDC_MAT_ALPHATEXTURE, m->alphatexture, 15);
    if (IsDlgButtonChecked(hDlg, IDC_MAT_UVCLAMP) == BST_CHECKED)
        m->render |= MR_UVCLAMP;
    else
        m->render &= ~MR_UVCLAMP;
    if (second) {
        GetDlgItemText(hDlg, IDC_MAT_TEXTURE2, m[1].texture, 15);
        GetDlgItemText(hDlg, IDC_MAT_ALPHATEXTURE2, m[1].alphatexture, 15);
        if (IsDlgButtonChecked(hDlg, IDC_MAT_UVCLAMP2) == BST_CHECKED)
            m[1].render |= MR_UVCLAMP;
        else
            m[1].render &= ~MR_UVCLAMP;
    }
}

// 0x402900: the text of a function of time: its style, its start and end
// (as integers if ints), and its rate and phase or its control register,
// on one line or (lines) on three.
char *FuncGenText(FUNCGEN *f, int ints, int lines)
{
    char style[128];
    char range[128];
    char rate[128];

    if (f->style == 0) {
        sprintf(g_FuncGenText, "None");
        return g_FuncGenText;
    }
    if (ints)
        strcpy(style, FindName(g_AlphaGenStyles, f->style));
    else
        strcpy(style, FindName(g_MapFuncStyles, f->style));
    if (f->style == 24) {
        if (ints)
            sprintf(range, "%i", (int)f->start);
        else
            sprintf(range, "%1.2f", f->start);
        rate[0] = 0;
    } else {
        if (ints)
            sprintf(range, "Start %i   End %i", (int)f->start, (int)f->end);
        else
            sprintf(range, "Start %1.2f   End %1.2f", f->start, f->end);
        if (f->style > 112)
            sprintf(rate, "Register '%s'", f->ctrlreg);
        else
            sprintf(rate, "Rate %1.2f   Phase %1.2f", f->rate, f->phase);
    }
    if (lines)
        sprintf(g_FuncGenText, "%s\r\n%s\r\n%s", style, range, rate);
    else
        sprintf(g_FuncGenText, "%s\r\n%s    %s", style, range, rate);
    return g_FuncGenText;
}

// 0x402ab0: the text of a function of time of a color.
char *RgbGenText(RGBGEN *g)
{
    char style[256];

    if (g->style == 0) {
        sprintf(g_RgbGenText, "None");
        return g_RgbGenText;
    }
    strcpy(style, FindName(g_RgbGenStyles, g->style));
    if (g->style == 24) {
        sprintf(g_RgbGenText, "%s\r\n%i,%i,%i", style, g->start[0], g->start[1], g->start[2]);
        return g_RgbGenText;
    }
    if (g->style > 112) {
        sprintf(g_RgbGenText, "%s\r\nStart %i,%i,%i   End %i,%i,%i\r\nRegister '%s'", style,
            g->start[0], g->start[1], g->start[2], g->end[0], g->end[1], g->end[2], g->ctrlreg);
        return g_RgbGenText;
    }
    sprintf(g_RgbGenText, "%s\r\nStart %i,%i,%i   End %i,%i,%i\r\nRate %1.2f   Phase %1.2f", style,
        g->start[0], g->start[1], g->start[2], g->end[0], g->end[1], g->end[2], g->rate, g->phase);
    return g_RgbGenText;
}

// 0x402bd0: the text of the effects of a material: reflection, surface
// plane, projector and shader.
char *MaterialFxText(MATERIAL *m)
{
    char line[256];
    char name[256];

    g_MaterialFxText[0] = 0;
    if (m->reflecttype) {
        strcpy(name, FindName(g_ReflectTypes, m->reflecttype));
        if (m->reflectalpha)
            sprintf(line, "%s\r\n(Reflect Uses Texture Alpha)", name);
        else
            sprintf(line, "%s\r\n", name);
        strcat(g_MaterialFxText, line);
    }
    if (m->actionplane && m->actionplane == 1) {
        strcpy(name, FindName(g_ActionPlaneTypes, 1));
        sprintf(line, "Surface Plane: %s\r\n", name);
        strcat(g_MaterialFxText, line);
    }
    if (m->projector && m->projector == 1) {
        strcpy(name, FindName(g_ProjectorTypes, 1));
        sprintf(line, "Projector: %s\r\n", name);
        strcat(g_MaterialFxText, line);
    }
    if (m->shader) {
        const char *s = FindName(g_ShaderTypes, m->shader);
        if (!s)
            s = FindName(g_SkinShaderTypes, m->shader);
        sprintf(line, "Shader: %s\r\n", s);
        strcat(g_MaterialFxText, line);
    }
    if (!g_MaterialFxText[0])
        strcpy(g_MaterialFxText, "None");
    return g_MaterialFxText;
}

#define ENABLE(id, on)      EnableWindow(GetDlgItem(hDlg, id), (on) ? TRUE : FALSE)
#define SETTEXT(id, text)   SetWindowText(GetDlgItem(hDlg, id), text)

// 0x402e20: the material to the controls. sel is the material that the
// user selected: the first pass or the second pass of a material.
void MaterialDlgWrite(HWND hDlg, MATERIAL *sel)
{
    MATERIAL *m;
    int second;
    int first;
    UINT on;
    char text[512];
    char tree[256];

    if (sel->multitexture & MT_SECONDPASS)
        m = sel - 1;
    else
        m = sel;
    if (m->multitexture && (m[1].multitexture & MT_SECONDPASS))
        second = TRUE;
    else
        second = FALSE;
    first = m == sel;
    SETTEXT(IDC_MAT_DESCRIPTION, sel->description);
    ComboSelectData(hDlg, IDC_MAT_COLORTYPE, m->colortype);
    ComboSelectData(hDlg, IDC_MAT_ALPHATYPE, m->alphatype);
    ComboSelectData(hDlg, IDC_MAT_BLENDING, m->blending);
    ComboSelectFlags(hDlg, IDC_MAT_PHYSICAL, sel->physical & 0x70e0f);
    sprintf(text, "%i", m->color[0]);
    SETTEXT(IDC_MAT_RED, text);
    sprintf(text, "%i", m->color[1]);
    SETTEXT(IDC_MAT_GREEN, text);
    sprintf(text, "%i", m->color[2]);
    SETTEXT(IDC_MAT_BLUE, text);
    sprintf(text, "%i", m->transparency);
    SETTEXT(IDC_MAT_TRANSPARENCY, text);
    if (m->alphatype == 1)
        ENABLE(IDC_MAT_TRANSPARENCY, TRUE);
    else
        ENABLE(IDC_MAT_TRANSPARENCY, FALSE);
    strcpy(text, RgbGenText(&m->rgbgen));
    SETTEXT(IDC_MAT_RGBGEN, text);
    strcpy(text, FuncGenText(&m->alphagen, 1, 1));
    SETTEXT(IDC_MAT_ALPHAGEN, text);
    strcpy(text, MaterialFxText(m));
    SETTEXT(IDC_MAT_EFFECTS, text);
    sprintf(text, "%i", m->animframes);
    SETTEXT(IDC_MAT_ANIMFRAMES, text);
    sprintf(text, "%i", m->animtime);
    SETTEXT(IDC_MAT_ANIMTIME, text);
    sprintf(text, "%i", m->animseq);
    SETTEXT(IDC_MAT_ANIMSEQ, text);
    CheckDlgButton(hDlg, IDC_MAT_2SIDED, m->render & MR_2SIDED);
    CheckDlgButton(hDlg, IDC_MAT_GAMEDIFFUSE, ~(m->render >> 16) & 1);
    on = m->render >> 10 & 1;
    CheckDlgButton(hDlg, IDC_MAT_ALPHATEST, on);
    if (on == 1) {
        ENABLE(IDC_MAT_ALPHAREF, TRUE);
        ENABLE(IDC_MAT_ALPHAINVERT, TRUE);
        sprintf(text, "%i", m->alphatest);
        SETTEXT(IDC_MAT_ALPHAREF, text);
    } else {
        ENABLE(IDC_MAT_ALPHAREF, FALSE);
        ENABLE(IDC_MAT_ALPHAINVERT, FALSE);
        SETTEXT(IDC_MAT_ALPHAREF, "");
    }
    CheckDlgButton(hDlg, IDC_MAT_ALPHAINVERT, m->render >> 12 & 1);
    CheckDlgButton(hDlg, IDC_MAT_DONTDRAW, m->render >> 5 & 1);
    CheckDlgButton(hDlg, IDC_MAT_NOTREFLECTABLE, m->render >> 20 & 1);
    CheckDlgButton(hDlg, IDC_MAT_MAGICTREE, m->render >> 23 & 1);
    if (first) {
        sprintf(tree, "Magic Tree Light (%ld)", sel->treelights);
        SetDlgItemText(hDlg, IDC_MAT_MAGICTREE, tree);
    } else {
        SetDlgItemText(hDlg, IDC_MAT_MAGICTREE, "Magic Tree Light");
    }
    CheckDlgButton(hDlg, IDC_MAT_LESSFOG, m->render >> 22 & 1);
    CheckDlgButton(hDlg, IDC_MAT_NORECEIVE, m->noreceive != 0);
    CheckDlgButton(hDlg, IDC_MAT_MOVEIGNORE, m->physical >> 8 & 1);
    CheckDlgButton(hDlg, IDC_MAT_BACKMOVEIGNORE, m->physical >> 13 & 1);
    CheckDlgButton(hDlg, IDC_MAT_NOSCARRING, m->physical >> 12 & 1);
    ENABLE(IDC_MAT_RED, first);
    ENABLE(IDC_MAT_GREEN, first);
    ENABLE(IDC_MAT_BLUE, first);
    ENABLE(1125, first);
    ENABLE(1126, first);
    ENABLE(1127, first);
    ENABLE(1128, first);
    ENABLE(1129, first);
    ENABLE(1130, first);
    ENABLE(1131, first);
    ENABLE(1132, first);
    ENABLE(1133, first);
    ENABLE(1134, first);
    ENABLE(1135, first);
    ENABLE(1136, first);
    ENABLE(1137, first);
    ENABLE(1138, first);
    ENABLE(1139, first);
    ENABLE(1140, first);
    ENABLE(1167, first);
    ENABLE(IDC_MAT_RGBGEN, first);
    ENABLE(IDC_MAT_ALPHAGEN, first);
    ENABLE(IDC_MAT_EFFECTS, first);
    ENABLE(IDC_MAT_TEXTURE, TRUE);
    ENABLE(IDC_MAT_TEXTURE2, second);
    ENABLE(1117, second);
    ENABLE(1118, second);
    ENABLE(1119, second);
    ENABLE(1120, second);
    ENABLE(1121, second);
    ENABLE(1122, second);
    ENABLE(1123, second);
    ENABLE(1124, second);
    SETTEXT(IDC_MAT_TEXTURE, m->texture);
    SETTEXT(IDC_MAT_ALPHATEXTURE, m->alphatexture);
    on = m->alphapcx != 0;
    CheckDlgButton(hDlg, IDC_MAT_USEALPHA, on);
    if (on == 1)
        ENABLE(IDC_MAT_ALPHATEXTURE, TRUE);
    else
        ENABLE(IDC_MAT_ALPHATEXTURE, FALSE);
    CheckDlgButton(hDlg, IDC_MAT_UVCLAMP, m->render >> 11 & 1);
    strcpy(text, FuncGenText(&m->mapu, 0, 0));
    SETTEXT(IDC_MAT_MAPU, text);
    strcpy(text, FuncGenText(&m->mapv, 0, 0));
    SETTEXT(IDC_MAT_MAPV, text);
    if (second) {
        SETTEXT(IDC_MAT_TEXTURE2, m[1].texture);
        SETTEXT(IDC_MAT_ALPHATEXTURE2, m[1].alphatexture);
        on = m[1].alphapcx != 0;
        CheckDlgButton(hDlg, IDC_MAT_USEALPHA2, on);
        if (on == 1)
            ENABLE(IDC_MAT_ALPHATEXTURE2, TRUE);
        else
            ENABLE(IDC_MAT_ALPHATEXTURE2, FALSE);
        CheckDlgButton(hDlg, IDC_MAT_UVCLAMP2, m[1].render >> 11 & 1);
        strcpy(text, FuncGenText(&m[1].mapu, 0, 0));
        SETTEXT(IDC_MAT_MAPU2, text);
        strcpy(text, FuncGenText(&m[1].mapv, 0, 0));
        SETTEXT(IDC_MAT_MAPV2, text);
    } else {
        CheckDlgButton(hDlg, IDC_MAT_USEALPHA2, 0);
        ENABLE(IDC_MAT_ALPHATEXTURE2, FALSE);
        SETTEXT(IDC_MAT_ALPHATEXTURE2, "");
        SETTEXT(IDC_MAT_TEXTURE2, "");
        SETTEXT(IDC_MAT_MAPU2, "");
        SETTEXT(IDC_MAT_MAPV2, "");
    }
}

// 0x403690: enables the controls of the second pass if there is one.
void MaterialDlgEnable(HWND hDlg, MATERIAL *sel)
{
    MATERIAL *m;

    m = sel;
    if (sel->multitexture & MT_SECONDPASS)
        m = sel - 1;
    if (m->multitexture && (m[1].multitexture & MT_SECONDPASS)) {
        ENABLE(IDC_MAT_USEALPHA2, TRUE);
        ENABLE(IDC_MAT_UVCLAMP2, TRUE);
        ENABLE(IDC_MAT_MAPU2, TRUE);
        ENABLE(IDC_MAT_MAPV2, TRUE);
    } else {
        ENABLE(IDC_MAT_USEALPHA2, FALSE);
        ENABLE(IDC_MAT_UVCLAMP2, FALSE);
        ENABLE(IDC_MAT_MAPU2, FALSE);
        ENABLE(IDC_MAT_MAPV2, FALSE);
    }
}

// A picture in memory (dxt.cpp; render1.h of the game). IMAGEFILE is the
// same without the palette.
struct PICTURE {
    char name[0x10];                            // +0x00
    int size;                                   // +0x10, pixels
    unsigned int flags;                         // +0x14
    int wmask;                                  // +0x18
    int hmask;                                  // +0x1c
    short width;                                // +0x20
    short height;                               // +0x22
    short wbits;                                // +0x24
    short hbits;                                // +0x26
    unsigned char *data;                        // +0x28
    unsigned char *pal;                         // +0x2c
};
struct IMAGEFILE {
    char name[0x10];                            // +0x00
    int size;                                   // +0x10, pixels
    unsigned int flags;                         // +0x14
    int wmask;                                  // +0x18
    int hmask;                                  // +0x1c
    short width;                                // +0x20
    short height;                               // +0x22
    short wbits;                                // +0x24
    short hbits;                                // +0x26
    unsigned char *data;                        // +0x28
};

extern char g_EdTexturePath[];                  // 0x10fed2c (oedmain.cpp)
extern "C" void SetExtension(char *name, char *ext);       // 0x43fd50 (tokfile.cpp)
extern "C" void *fmem_AllocNamed(int size, int unused1, int unused2, char *name); // 0x486bb0
extern "C" void FreePicture(PICTURE *pic);      // 0x414b80 (dxt.cpp)
extern "C" void FreeImage(IMAGEFILE *img);      // 0x414ba0 (dxt.cpp)
extern "C" void AllocPicture(PICTURE *pic, int width, int height); // 0x414bc0 (dxt.cpp)
extern "C" int LoadPcx8(PICTURE *pic, char *name); // 0x415600 (dxt.cpp)
int LoadPictureStdio(IMAGEFILE *img, char *name); // 0x415820 (dxt.cpp)
extern "C" int LoadTGA(IMAGEFILE *img, char *name); // 0x415f30 (dxt.cpp)
extern "C" void InitPicture(PICTURE *pic);      // 0x416700 (dxt.cpp)

#define IDC_MAT_PREVIEW         2001
#define IDC_MAT_PREVIEWTEXT     2006

#define KBYTES(w, h) (((w) * (h) >> 10) + 1)

// 0x403750: the preview of the material (or of its alpha) in img, and its
// text. The pixels of an alpha map blend the colour over grey (MMX). The
// MMX blocks use the variables that are free at that point (trans,
// colortype and rgb), as retail does: that gives the retail stack slots.
// near: the slots of n and src are swapped (retail -0x10 and -0xc).
// Tried: the two orders of their declarations, the two roles of each, the
// orders of the four stores before the first block.
// Retail bug: the path of the alpha texture has no backslash between the
// folder and the name (see docs/RETAIL_BUGS.md).
void MaterialPreview(HWND hDlg, IMAGEFILE *img, MATERIAL *sel)
{
    MATERIAL *m;
    PICTURE pic;
    char color[260];
    char alpha[260];
    char upper[256];
    char text[2048];
    int colortype, alphatype;
    int i;
    DWORD rgb, trans;
    int n;
    unsigned char *src;

    m = (sel->multitexture & MT_SECONDPASS) ? sel - 1 : sel;
    InitPicture(&pic);
    FreeImage(img);
    sprintf(color, "%s\\%s", g_EdTexturePath, sel->texture);
    if (!strchr(color, '.'))
        SetExtension(color, "pcx");
    rgb = (((sel->color[0] << 8) + sel->color[1]) << 8) + sel->color[2];
    trans = sel->transparency;
    sprintf(alpha, "%s%s", g_EdTexturePath, sel->alphatexture);
    if (!strchr(alpha, '.'))
        SetExtension(alpha, "pcx");
    colortype = m->colortype;
    alphatype = m->alphatype;
    if (!sel->alphapcx && alphatype == 2) {
        sprintf(upper, color);
        _strupr(upper);
        if (!strstr(upper, ".TGA"))
            alphatype = 0;
    } else if (sel->alphapcx && !alphatype) {
        alphatype = 2;
    }
    if (g_RenderStyle == 3) {
        if (alphatype == 0) {
            sprintf(text, "No Alpha");
        } else if (alphatype == 1) {
            AllocPicture((PICTURE *)img, 128, 128);
            for (i = 0; i < img->size; i++)
                ((DWORD *)img->data)[i] = trans * 0x10101;
            sprintf(text, "Transparent ( %i )", trans);
        } else if (alphatype == 2) {
            _strupr(alpha);
            if (strstr(alpha, ".TGA"))
                LoadTGA(img, alpha);
            else
                LoadPictureStdio(img, alpha);
            if (!img->data)
                sprintf(text, "Error: unable to load %s!", alpha);
            else
                sprintf(text, "%s, %ix%i (%iK)", alpha, img->width, img->height,
                        KBYTES(img->width, img->height));
        }
    } else if (colortype == 0) {
        sprintf(text, "No Color (Glass)");
    } else if (colortype == 1 && alphatype == 0) {
        AllocPicture((PICTURE *)img, 128, 128);
        for (i = 0; i < img->size; i++)
            ((DWORD *)img->data)[i] = rgb;
        sprintf(text, "Solid ( %i, %i, %i )", (rgb >> 16) & 0xff, (rgb >> 8) & 0xff, rgb & 0xff);
    } else if (colortype == 2 && alphatype == 0) {
        _strupr(color);
        if (strstr(color, ".TGA"))
            LoadTGA(img, color);
        else
            LoadPictureStdio(img, color);
        if (!img->data)
            sprintf(text, "Error: unable to load %s!", color);
        else
            sprintf(text, "%s, %ix%i (%iK)", color, img->width, img->height,
                    KBYTES(img->width, img->height));
    } else if (colortype == 1 && alphatype == 1) {
        AllocPicture((PICTURE *)img, 128, 128);
        for (i = 0; i < img->size; i++)
            ((DWORD *)img->data)[i] = rgb;
        sprintf(text, "Solid ( %i, %i, %i ), Transparent (%i)", (rgb >> 16) & 0xff, (rgb >> 8) & 0xff,
                rgb & 0xff, trans);
    } else if (colortype == 2 && alphatype == 1) {
        _strupr(color);
        if (strstr(color, ".TGA"))
            LoadTGA(img, color);
        else
            LoadPictureStdio(img, color);
        if (!img->data)
            sprintf(text, "Error: unable to load %s!", color);
        else
            sprintf(text, "%s, %ix%i (%iK), Transparent (%i)", color, img->width, img->height,
                    KBYTES(img->width, img->height), trans);
    } else if (colortype == 1 && alphatype == 2) {
        _strupr(alpha);
        if (strstr(alpha, ".TGA"))
            LoadTGA(img, alpha);
        else
            LoadPictureStdio(img, alpha);
        if (!img->data) {
            sprintf(text, "Error: unable to load %s!", alpha);
        } else {
            src = img->data;
            trans = 0xc0c0c0;
            colortype = rgb;
            n = img->size;
            __asm {
                mov ecx, n
                mov esi, src
                movd mm6, trans
                movd mm7, colortype
                pxor mm5, mm5
                punpcklbw mm6, mm5
                punpcklbw mm7, mm5
            blend1:
                mov eax, [esi]
                and eax, 0xff
                movd mm2, eax
                movq mm0, mm6
                punpcklbw mm2, mm2
                movq mm1, mm7
                punpcklwd mm2, mm2
                psubw mm1, mm0
                punpcklbw mm2, mm5
                psllw mm1, 4
                psllw mm2, 4
                pmulhw mm2, mm1
                paddw mm0, mm2
                packuswb mm0, mm0
                movd [esi], mm0
                add esi, 4
                dec ecx
                jnz blend1
                emms
            }
            sprintf(text, "Solid ( %i, %i, %i ), %s, %ix%i (%iK)", (rgb >> 16) & 0xff, (rgb >> 8) & 0xff,
                    rgb & 0xff, alpha, img->width, img->height, KBYTES(img->width, img->height));
        }
    } else if (colortype == 2 && alphatype == 2) {
        _strupr(color);
        if (strstr(color, ".TGA")) {
            LoadTGA(img, color);
            pic.size = img->width * img->height;
            pic.width = img->width;
            pic.height = img->height;
            pic.data = (unsigned char *)fmem_AllocNamed(pic.size, 16, 0, "alpha");
            for (i = 0; i < pic.size; i++)
                pic.data[i] = img->data[i * 4 + 3];
        } else {
            LoadPcx8(&pic, alpha);
            LoadPictureStdio(img, color);
        }
        if (!img->data) {
            sprintf(text, "Error: unable to load %s!", color);
        } else if (!pic.data) {
            sprintf(text, "Error: unable to load %s!", alpha);
        } else if (pic.width == img->width && pic.height == img->height) {
            n = (int)img->data;
            rgb = 0xc0c0c0;
            src = pic.data;
            colortype = pic.size;
            __asm {
                mov ecx, colortype
                mov esi, src
                mov edi, n
                movd mm6, rgb
                pxor mm5, mm5
                punpcklbw mm6, mm5
            blend2:
                movzx eax, byte ptr [esi]
                movd mm2, eax
                movd mm1, [edi]
                movq mm0, mm6
                punpcklbw mm2, mm2
                punpcklbw mm1, mm5
                punpcklwd mm2, mm2
                psubw mm1, mm0
                punpcklbw mm2, mm5
                psllw mm1, 4
                psllw mm2, 4
                pmulhw mm2, mm1
                paddw mm0, mm2
                packuswb mm0, mm0
                movd [edi], mm0
                add esi, 1
                add edi, 4
                dec ecx
                jnz blend2
                emms
            }
            sprintf(text, "%s, %s, %ix%i (%iK)", color, alpha, img->width, img->height,
                    (img->width * img->height * 2 >> 10) + 1);
        } else {
            sprintf(text, "Error: maps are not the same size!");
        }
        FreePicture(&pic);
    }
    InvalidateRect(GetDlgItem(hDlg, IDC_MAT_PREVIEW), NULL, TRUE);
    SetWindowText(GetDlgItem(hDlg, IDC_MAT_PREVIEWTEXT), text);
}

// 0x403ee0: enables the controls of the material (not of its physics).
void MaterialDlgEnableMain(HWND hDlg, MATERIAL *m, BOOL on)
{
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_COLORTYPE), on);
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_ALPHATYPE), on);
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_BLENDING), on);
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_2SIDED), on);
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_GAMEDIFFUSE), on);
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_NOTREFLECTABLE), on);
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_MAGICTREE), on);
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_NORECEIVE), on);
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_LESSFOG), on);
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_ALPHATEST), on);
    if (m->render & MR_ALPHATEST) {
        EnableWindow(GetDlgItem(hDlg, IDC_MAT_ALPHAREF), on);
        EnableWindow(GetDlgItem(hDlg, IDC_MAT_ALPHAINVERT), on);
    } else {
        EnableWindow(GetDlgItem(hDlg, IDC_MAT_ALPHAREF), FALSE);
        EnableWindow(GetDlgItem(hDlg, IDC_MAT_ALPHAINVERT), FALSE);
    }
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_ANIMFRAMES), on);
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_ANIMTIME), on);
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_ANIMSEQ), on);
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_DONTDRAW), on);
}

// 0x403fe0: enables the controls of the physics of the material.
void MaterialDlgEnablePhys(HWND hDlg, MATERIAL *m, BOOL on)
{
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_PHYSICAL), on);
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_MOVEIGNORE), on);
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_BACKMOVEIGNORE), on);
    EnableWindow(GetDlgItem(hDlg, IDC_MAT_NOSCARRING), on);
}

#define TOWAVE(w, g) \
    (w).style = (BYTE)(g).style; \
    (w).phase = (BYTE)(int)((g).phase * 256.0f); \
    (w).rate = (short)(int)((g).rate * 256.0f); \
    (w).start = (short)(int)((g).start * 256.0f); \
    (w).end = (short)(int)((g).end * 256.0f)

// 0x404030: the functions of time of the material to g_MatWaves (to show
// them as the game does).
void MaterialWaves(MATERIAL *m)
{
    TOWAVE(g_MatWaves.u, m->mapu);
    TOWAVE(g_MatWaves.v, m->mapv);
    TOWAVE(g_MatWaves.u2, m[1].mapu);
    TOWAVE(g_MatWaves.v2, m[1].mapv);
    g_MatWaves.rgb.style = (BYTE)m->rgbgen.style;
    g_MatWaves.rgb.phase = (BYTE)(int)(m->rgbgen.phase * 256.0f);
    g_MatWaves.rgb.rate = (short)(int)(m->rgbgen.rate * 256.0f);
    g_MatWaves.rgb.start = (((m->rgbgen.start[0] & 0xff) << 8) + (m->rgbgen.start[1] & 0xff) << 8)
        + (m->rgbgen.start[2] & 0xff);
    g_MatWaves.rgb.end = (((m->rgbgen.end[0] & 0xff) << 8) + (m->rgbgen.end[1] & 0xff) << 8)
        + (m->rgbgen.end[2] & 0xff);
    g_MatWaves.alpha.style = (BYTE)m->alphagen.style;
    g_MatWaves.alpha.phase = (BYTE)(int)(m->alphagen.phase * 256.0f);
    g_MatWaves.alpha.rate = (short)(int)(m->alphagen.rate * 256.0f);
    g_MatWaves.alpha.start = (short)(int)m->alphagen.start;
    g_MatWaves.alpha.end = (short)(int)m->alphagen.end;
}

#define IDC_LAYER_FIRST         2100
#define IDC_LAYER_SHOWALL       2191
#define IDC_LAYER_HIDEALL       2192
#define MAX_LAYERS              80

MODEL *g_LayerModel;                            // 0x4d1180
int g_LayerCount;                               // 0x4d1184

// 0x4042d0: the LAYERVISIBILITY dialog: a box for each object, material or
// part of the model (g_LayerMode).
BOOL CALLBACK LayerDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char text[60];
    int i;

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDCANCEL:
            EndDialog(hDlg, 1);
            return TRUE;
        case IDOK:
            for (i = 0; i < g_LayerCount; i++)
                g_LayerVisible[g_LayerMode][i] = IsDlgButtonChecked(hDlg, IDC_LAYER_FIRST + i) ? 1 : 0;
            EndDialog(hDlg, 1);
            return TRUE;
        case IDC_LAYER_SHOWALL:
            for (i = 0; i < g_LayerCount; i++) {
                CheckDlgButton(hDlg, IDC_LAYER_FIRST + i, 1);
                g_LayerVisible[g_LayerMode][i] = 1;
            }
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            return FALSE;
        case IDC_LAYER_HIDEALL:
            for (i = 0; i < g_LayerCount; i++) {
                CheckDlgButton(hDlg, IDC_LAYER_FIRST + i, 0);
                g_LayerVisible[g_LayerMode][i] = 0;
            }
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            return FALSE;
        }
        if (LOWORD(wParam) >= IDC_LAYER_FIRST && LOWORD(wParam) < g_LayerCount + IDC_LAYER_FIRST) {
            g_LayerVisible[g_LayerMode][LOWORD(wParam) - IDC_LAYER_FIRST] =
                IsDlgButtonChecked(hDlg, LOWORD(wParam)) ? 1 : 0;
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        g_LayerModel = &g_Models[g_CurModel];
        if (g_LayerMode == LAYER_OBJECTS) {
            for (i = 0; i < g_Models[g_CurModel].nobjects; i++) {
                EnableWindow(GetDlgItem(hDlg, IDC_LAYER_FIRST + i), TRUE);
                CheckDlgButton(hDlg, IDC_LAYER_FIRST + i, g_LayerVisible[0][i] != 0);
                sprintf(text, "%s", g_LayerModel->objects[i].name);
                SetWindowText(GetDlgItem(hDlg, IDC_LAYER_FIRST + i), text);
            }
            g_LayerCount = g_LayerModel->nobjects;
        } else if (g_LayerMode == LAYER_MATERIALS) {
            for (i = 0; i < g_Models[g_CurModel].nmats; i++) {
                EnableWindow(GetDlgItem(hDlg, IDC_LAYER_FIRST + i), TRUE);
                CheckDlgButton(hDlg, IDC_LAYER_FIRST + i, g_LayerVisible[1][i] != 0);
                sprintf(text, "%s", g_LayerModel->mats[i].name);
                SetWindowText(GetDlgItem(hDlg, IDC_LAYER_FIRST + i), text);
            }
            g_LayerCount = g_LayerModel->nmats;
        } else if (g_LayerMode == LAYER_PARTS) {
            for (i = 0; i < g_Models[g_CurModel].nparts; i++) {
                EnableWindow(GetDlgItem(hDlg, IDC_LAYER_FIRST + i), TRUE);
                CheckDlgButton(hDlg, IDC_LAYER_FIRST + i, g_LayerVisible[2][i] != 0);
                sprintf(text, (g_LayerModel->parts[i].flags & 1) ? "!%s" : "%s", g_LayerModel->parts[i].name);
                SetWindowText(GetDlgItem(hDlg, IDC_LAYER_FIRST + i), text);
            }
            g_LayerCount = g_LayerModel->nparts;
        }
        for (i = g_LayerCount; i < MAX_LAYERS; i++) {
            CheckDlgButton(hDlg, IDC_LAYER_FIRST + i, 0);
            sprintf(text, "%i", i);
            SetWindowText(GetDlgItem(hDlg, IDC_LAYER_FIRST + i), text);
            EnableWindow(GetDlgItem(hDlg, IDC_LAYER_FIRST + i), FALSE);
        }
        return TRUE;
    }
    return FALSE;
}

// The render functions of the models (the combo boxes of GenInfo).
char *g_RenderFuncNames[20] = {                 // 0x4b3ab8
    "bldg", "cbot", "chel", "cmch", "cpln", "ctrn", "cveh", "door", "ewpn", "gnrc",
    "org0", "ptl1", "ptl2", "ptl3", "ptlf", "pung", "tree", "tgrp", "trrw", "veh0",
};

// The names of the control registers that the dialogs offer (256 bytes
// each; an empty name ends the list).
char g_CtrlRegPresets[60][256] = {              // 0x4b3b08
    "AUDIO_BEAT", "HUD_HEALTH", "HUD_MANA", "HUD_COMPASS", "WPN_TRIGGER",
    "WPN_HAMMER", "FLICKER", "SWING", "TALK", "HIT", "DOOR_00", "DOOR_01",
    "DOOR_02", "DOOR_03", "DOOR_04", "DOOR_05", "DOOR_06", "DOOR_07",
    "DOOR_08", "DOOR_09", "DOOR_10", "DOOR_11", "DOOR_12", "DOOR_13",
    "DOOR_14", "DOOR_15", "UPL_INTENSITY", "LIGHTSWITCH0", "LIGHTSWITCH1",
    "LIGHTSWITCH2", "LIGHTSWITCH3", "PARTICLE_ALPHA", "PARTICLE_RGB",
    "HELO_GEARDOORS", "HELO_GEAR", "HELO_GEARB", "HELO_BAYDOORS",
    "HELO_PCANOPY", "HELO_CPCANOPY", "HELO_ROTOR", "HELO_TAILROTOR",
    "HELO_PILOTYAW", "HELO_PILOTPITCH", "HELO_CPILOTYAW", "HELO_CPILOTPITCH",
    "HELO_GUNYAW", "HELO_GUNPITCH", "VEHICLE_WHEELS", "VEHICLE_STEERING",
    "VEHICLE_GUNYAW", "VEHICLE_GUNPITCH", "VEHICLE_SPECIAL1",
    "VEHICLE_SPECIAL2", "OBJECT_DESTROY", "OBJECT_DESTROY01",
    "OBJECT_DESTROY02", "OBJECT_DESTROY03", "OBJECT_DESTROY04",
    "OBJECT_DESTROY05", "",
};

// The controls of GenInfo, for each of the four models.
#define IDC_GEN_NAME(k)         (1042 + 3 * (k))        // 0x412
#define IDC_GEN_POLYS(k)        (1043 + 3 * (k))
#define IDC_GEN_VERTS(k)        (1044 + 3 * (k))
#define IDC_GEN_THRESHOLD(k)    (3800 + 2 * (k))        // 0xed8
#define IDC_GEN_RENDERFUNC(k)   (3801 + 2 * (k))
#define IDC_GEN_ATTR4(k)        (3810 + (k))            // 0xee2, the bit 4 of the attributes
#define IDC_GEN_PMENABLE0       1054                    // 0x41e
#define IDC_GEN_PMTHRESH0       1055
#define IDC_GEN_PMENABLE1       1056
#define IDC_GEN_PMTHRESH1       1057
#define IDC_GEN_FAKESKINZ0      1179                    // 0x49b
#define IDC_GEN_FAKESKINZ1      1180
#define IDC_GEN_POLYCOLLISION   1181                    // a combo box: the model
#define IDC_GEN_FAKESKINZ2      1182
#define IDC_GEN_FAKESKINZ3      1183

// The polygons and the vertices of the objects of a model.
#define SUM_POLYS(m, n) \
    for (n = 0, i = 0; i < (m)->nobjects; i++) \
        n += (m)->objects[i].npolys
#define SUM_VERTS(m, n) \
    for (n = 0, i = 0; i < (m)->nobjects; i++) \
        n += (m)->objects[i].nverts
#define ENABLEITEM(id, on) EnableWindow(GetDlgItem(hDlg, id), on)

// The counts, the threshold and (with show) the progressive mesh of a model.
#define GEN_SHOW(k) \
    SetDlgItemText(hDlg, IDC_GEN_NAME(k), g_Models[k].name); \
    SUM_POLYS(&g_Models[k], n); \
    sprintf(text, "%i", n); \
    SetDlgItemText(hDlg, IDC_GEN_POLYS(k), text); \
    SUM_VERTS(&g_Models[k], n); \
    sprintf(text, "%i", n); \
    SetDlgItemText(hDlg, IDC_GEN_VERTS(k), text); \
    sprintf(text, "%.1f", g_Models[k].threshold); \
    SetDlgItemText(hDlg, IDC_GEN_THRESHOLD(k), text)

// 0x404760: the GenInfo dialog: the four models (the levels of detail).
// near: in the OK branch, retail keeps IsDlgButtonChecked in ebx and ~4 in
// ebp; ours the reverse. Tried: the attribute bit as ?:, != 0, 0xfffffffb.
BOOL CALLBACK GenInfoDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char text[38];
    int i, n;

    switch (msg) {
    case WM_INITDIALOG:
        if (g_Models[0].name[0]) {
            GEN_SHOW(0);
            CheckDlgButton(hDlg, IDC_GEN_PMENABLE0, g_Models[0].pmenable != 0);
            sprintf(text, "%i", g_Models[0].pmpolythresh);
            SetDlgItemText(hDlg, IDC_GEN_PMTHRESH0, text);
            if (!g_Models[0].pmenable)
                ENABLEITEM(IDC_GEN_PMTHRESH0, FALSE);
            CheckDlgButton(hDlg, IDC_GEN_FAKESKINZ0, g_Models[0].fakeskinz != 0);
        }
        if (g_Models[1].name[0]) {
            GEN_SHOW(1);
            CheckDlgButton(hDlg, IDC_GEN_PMENABLE1, g_Models[1].pmenable != 0);
            sprintf(text, "%i", g_Models[1].pmpolythresh);
            SetDlgItemText(hDlg, IDC_GEN_PMTHRESH1, text);
            if (!g_Models[1].pmenable)
                ENABLEITEM(IDC_GEN_PMTHRESH1, FALSE);
            CheckDlgButton(hDlg, IDC_GEN_FAKESKINZ1, g_Models[1].fakeskinz != 0);
        } else {
            ENABLEITEM(IDC_GEN_THRESHOLD(1), FALSE);
            ENABLEITEM(IDC_GEN_RENDERFUNC(1), FALSE);
            ENABLEITEM(IDC_GEN_ATTR4(1), FALSE);
            ENABLEITEM(IDC_GEN_PMENABLE1, FALSE);
            ENABLEITEM(IDC_GEN_PMTHRESH1, FALSE);
            ENABLEITEM(IDC_GEN_FAKESKINZ1, FALSE);
        }
        if (g_Models[2].name[0]) {
            GEN_SHOW(2);
            CheckDlgButton(hDlg, IDC_GEN_FAKESKINZ2, g_Models[2].fakeskinz != 0);
        } else {
            ENABLEITEM(IDC_GEN_THRESHOLD(2), FALSE);
            ENABLEITEM(IDC_GEN_RENDERFUNC(2), FALSE);
            ENABLEITEM(IDC_GEN_ATTR4(2), FALSE);
            ENABLEITEM(IDC_GEN_FAKESKINZ2, FALSE);
        }
        if (g_Models[3].name[0]) {
            GEN_SHOW(3);
            CheckDlgButton(hDlg, IDC_GEN_FAKESKINZ3, g_Models[3].fakeskinz != 0);
        } else {
            ENABLEITEM(IDC_GEN_THRESHOLD(3), FALSE);
            ENABLEITEM(IDC_GEN_RENDERFUNC(3), FALSE);
            ENABLEITEM(IDC_GEN_ATTR4(3), FALSE);
            ENABLEITEM(IDC_GEN_FAKESKINZ3, FALSE);
        }
        for (i = 0; i < 20; i++) {
            SendMessage(GetDlgItem(hDlg, IDC_GEN_RENDERFUNC(0)), CB_ADDSTRING, 0, (LPARAM)g_RenderFuncNames[i]);
            SendMessage(GetDlgItem(hDlg, IDC_GEN_RENDERFUNC(1)), CB_ADDSTRING, 0, (LPARAM)g_RenderFuncNames[i]);
            SendMessage(GetDlgItem(hDlg, IDC_GEN_RENDERFUNC(2)), CB_ADDSTRING, 0, (LPARAM)g_RenderFuncNames[i]);
            SendMessage(GetDlgItem(hDlg, IDC_GEN_RENDERFUNC(3)), CB_ADDSTRING, 0, (LPARAM)g_RenderFuncNames[i]);
        }
        SendMessage(GetDlgItem(hDlg, IDC_GEN_RENDERFUNC(0)), CB_SELECTSTRING, -1, (LPARAM)g_Models[0].renderfunc);
        SendMessage(GetDlgItem(hDlg, IDC_GEN_RENDERFUNC(1)), CB_SELECTSTRING, -1, (LPARAM)g_Models[1].renderfunc);
        SendMessage(GetDlgItem(hDlg, IDC_GEN_RENDERFUNC(2)), CB_SELECTSTRING, -1, (LPARAM)g_Models[2].renderfunc);
        SendMessage(GetDlgItem(hDlg, IDC_GEN_RENDERFUNC(3)), CB_SELECTSTRING, -1, (LPARAM)g_Models[3].renderfunc);
        CheckDlgButton(hDlg, IDC_GEN_ATTR4(0), (g_Models[0].attributes >> 2) & 1);
        CheckDlgButton(hDlg, IDC_GEN_ATTR4(1), (g_Models[1].attributes >> 2) & 1);
        CheckDlgButton(hDlg, IDC_GEN_ATTR4(2), (g_Models[2].attributes >> 2) & 1);
        CheckDlgButton(hDlg, IDC_GEN_ATTR4(3), (g_Models[3].attributes >> 2) & 1);
        SendDlgItemMessage(hDlg, IDC_GEN_POLYCOLLISION, CB_RESETCONTENT, 0, 0);
        SendDlgItemMessage(hDlg, IDC_GEN_POLYCOLLISION, CB_ADDSTRING, 0, (LPARAM)"High Res (h)");
        SendDlgItemMessage(hDlg, IDC_GEN_POLYCOLLISION, CB_ADDSTRING, 0, (LPARAM)"Med Res (m)");
        SendDlgItemMessage(hDlg, IDC_GEN_POLYCOLLISION, CB_ADDSTRING, 0, (LPARAM)"Low Res (l)");
        SendDlgItemMessage(hDlg, IDC_GEN_POLYCOLLISION, CB_ADDSTRING, 0, (LPARAM)"Tiny Res (t)");
        if (g_Models[0].polycollision)
            SendDlgItemMessage(hDlg, IDC_GEN_POLYCOLLISION, CB_SETCURSEL, 0, 0);
        else if (g_Models[1].polycollision)
            SendDlgItemMessage(hDlg, IDC_GEN_POLYCOLLISION, CB_SETCURSEL, 1, 0);
        else if (g_Models[2].polycollision)
            SendDlgItemMessage(hDlg, IDC_GEN_POLYCOLLISION, CB_SETCURSEL, 2, 0);
        else if (g_Models[3].polycollision)
            SendDlgItemMessage(hDlg, IDC_GEN_POLYCOLLISION, CB_SETCURSEL, 3, 0);
        else
            SendDlgItemMessage(hDlg, IDC_GEN_POLYCOLLISION, CB_SETCURSEL, 0, 0);
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            GetDlgItemText(hDlg, IDC_GEN_THRESHOLD(0), text, sizeof(text));
            g_Models[0].threshold = (float)atof(text);
            GetDlgItemText(hDlg, IDC_GEN_THRESHOLD(1), text, sizeof(text));
            g_Models[1].threshold = (float)atof(text);
            GetDlgItemText(hDlg, IDC_GEN_THRESHOLD(2), text, sizeof(text));
            g_Models[2].threshold = (float)atof(text);
            GetDlgItemText(hDlg, IDC_GEN_THRESHOLD(3), text, sizeof(text));
            g_Models[3].threshold = (float)atof(text);
            if (IsDlgButtonChecked(hDlg, IDC_GEN_ATTR4(0)))
                g_Models[0].attributes |= 4;
            else
                g_Models[0].attributes &= ~4;
            if (IsDlgButtonChecked(hDlg, IDC_GEN_ATTR4(1)))
                g_Models[1].attributes |= 4;
            else
                g_Models[1].attributes &= ~4;
            if (IsDlgButtonChecked(hDlg, IDC_GEN_ATTR4(2)))
                g_Models[2].attributes |= 4;
            else
                g_Models[2].attributes &= ~4;
            if (IsDlgButtonChecked(hDlg, IDC_GEN_ATTR4(3)))
                g_Models[3].attributes |= 4;
            else
                g_Models[3].attributes &= ~4;
            SendMessage(GetDlgItem(hDlg, IDC_GEN_RENDERFUNC(0)), CB_GETLBTEXT,
                        SendMessage(GetDlgItem(hDlg, IDC_GEN_RENDERFUNC(0)), CB_GETCURSEL, 0, 0),
                        (LPARAM)g_Models[0].renderfunc);
            SendMessage(GetDlgItem(hDlg, IDC_GEN_RENDERFUNC(1)), CB_GETLBTEXT,
                        SendMessage(GetDlgItem(hDlg, IDC_GEN_RENDERFUNC(1)), CB_GETCURSEL, 0, 0),
                        (LPARAM)g_Models[1].renderfunc);
            SendMessage(GetDlgItem(hDlg, IDC_GEN_RENDERFUNC(2)), CB_GETLBTEXT,
                        SendMessage(GetDlgItem(hDlg, IDC_GEN_RENDERFUNC(2)), CB_GETCURSEL, 0, 0),
                        (LPARAM)g_Models[2].renderfunc);
            SendMessage(GetDlgItem(hDlg, IDC_GEN_RENDERFUNC(3)), CB_GETLBTEXT,
                        SendMessage(GetDlgItem(hDlg, IDC_GEN_RENDERFUNC(3)), CB_GETCURSEL, 0, 0),
                        (LPARAM)g_Models[3].renderfunc);
            g_Models[0].pmenable = IsDlgButtonChecked(hDlg, IDC_GEN_PMENABLE0) != 0;
            g_Models[1].pmenable = IsDlgButtonChecked(hDlg, IDC_GEN_PMENABLE1) != 0;
            GetDlgItemText(hDlg, IDC_GEN_PMTHRESH0, text, sizeof(text));
            g_Models[0].pmpolythresh = atoi(text);
            GetDlgItemText(hDlg, IDC_GEN_PMTHRESH1, text, sizeof(text));
            g_Models[1].pmpolythresh = atoi(text);
            g_Models[0].fakeskinz = IsDlgButtonChecked(hDlg, IDC_GEN_FAKESKINZ0) != 0;
            g_Models[1].fakeskinz = IsDlgButtonChecked(hDlg, IDC_GEN_FAKESKINZ1) != 0;
            g_Models[2].fakeskinz = IsDlgButtonChecked(hDlg, IDC_GEN_FAKESKINZ2) != 0;
            g_Models[3].fakeskinz = IsDlgButtonChecked(hDlg, IDC_GEN_FAKESKINZ3) != 0;
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, 0);
            return TRUE;
        case IDC_GEN_PMENABLE0:
            if (IsDlgButtonChecked(hDlg, IDC_GEN_PMENABLE0) == BST_CHECKED)
                ENABLEITEM(IDC_GEN_PMTHRESH0, TRUE);
            else
                ENABLEITEM(IDC_GEN_PMTHRESH0, FALSE);
            break;
        case IDC_GEN_PMENABLE1:
            if (IsDlgButtonChecked(hDlg, IDC_GEN_PMENABLE1) == BST_CHECKED)
                ENABLEITEM(IDC_GEN_PMTHRESH1, TRUE);
            else
                ENABLEITEM(IDC_GEN_PMTHRESH1, FALSE);
            break;
        case IDC_GEN_POLYCOLLISION:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                n = SendDlgItemMessage(hDlg, IDC_GEN_POLYCOLLISION, CB_GETCURSEL, 0, 0);
                g_Models[0].polycollision = 0;
                g_Models[1].polycollision = 0;
                g_Models[2].polycollision = 0;
                g_Models[3].polycollision = 0;
                g_Models[n].polycollision = 1;
            }
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The colours of the rendered view (oedmain.cpp).
extern int g_BgColor[3];                        // 0x4bef10
extern int g_SkyColor[3];                       // 0x4bef1c
extern int g_GroundColor[3];                    // 0x4bef28
extern int g_Dir1Enable;                        // 0x4bef34
extern int g_Dir1Color[3];                      // 0x4bef38
extern int g_Dir2Enable;                        // 0x4bef44
extern int g_Dir2Color[3];                      // 0x4bef48
extern int g_FogEnable;                         // 0x4bef54
extern char g_CubeMap[256];                     // 0x4bef58

char g_FilterDds[] = "Image File (*.dds)\0*.dds\0";     // 0x4b7708
int g_RenderValuesRedo;                         // 0x4bf05c, the caller renders again if set (never)

#define IDC_RV_BG               3900                    // 0xf3c..0xf3e, r g b
#define IDC_RV_SKY              3903                    // 0xf3f..0xf41
#define IDC_RV_DIR1             3906                    // 0xf42..0xf44
#define IDC_RV_DIR2             3909                    // 0xf45..0xf47
#define IDC_RV_GROUND           3912                    // 0xf48..0xf4a
#define IDC_RV_DIR1ENABLE       1041
#define IDC_RV_DIR2ENABLE       1042
#define IDC_RV_SKYCOLOR         1092                    // the buttons that show the colours
#define IDC_RV_DIR1COLOR        1093
#define IDC_RV_DIR2COLOR        1094
#define IDC_RV_GROUNDCOLOR      1095
#define IDC_RV_BGCOLOR          1181
#define IDC_RV_FOG              1172
#define IDC_RV_CUBEMAP          1197
#define IDC_RV_BROWSE           1198

#define RV_GETINT(id, v) \
    GetDlgItemText(hDlg, id, text, sizeof(text)); \
    v = atoi(text)
#define RV_SETINT(id, v) \
    sprintf(text, "%i", v); \
    SetDlgItemText(hDlg, id, text)
#define RV_SETCOLOR(id, c) \
    RV_SETINT(id, (c)[0]); \
    RV_SETINT(id + 1, (c)[1]); \
    RV_SETINT(id + 2, (c)[2])

// A colour from the colour dialog into c; FALSE if it is cancelled.
#define RV_CHOOSE(c) \
    memset(&cc, 0, sizeof(cc)); \
    cc.rgbResult = RGB((c)[0], (c)[1], (c)[2]); \
    cc.lStructSize = sizeof(cc); \
    cc.hwndOwner = NULL; \
    cc.Flags = CC_RGBINIT | CC_FULLOPEN | CC_ENABLETEMPLATE | CC_ANYCOLOR; \
    cc.lpCustColors = cust; \
    cc.hInstance = (HWND)g_hInstance; \
    cc.lpTemplateName = "MYCHOOSECOLOR"; \
    if (!ChooseColor(&cc)) \
        return TRUE; \
    (c)[0] = GetRValue(cc.rgbResult); \
    (c)[1] = GetGValue(cc.rgbResult); \
    (c)[2] = GetBValue(cc.rgbResult)

// 0x4051f0: the RenderValues dialog: the colours, the lights, the fog and
// the cube map of the rendered view.
// Retail bug: the button of the ground colour redraws the sky colour.
BOOL CALLBACK RenderValuesDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    static CHOOSECOLOR cc;                      // 0x4d1188
    char text[18];
    LOGBRUSH lb;
    HGDIOBJ oldpen, oldbrush;
    DRAWITEMSTRUCT *dis;
    OPENFILENAME ofn;
    COLORREF cust[16];
    char file[100];
    char title[100];
    char dir[256];

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDCANCEL:
            g_RenderValuesRedo = 0;
            EndDialog(hDlg, 0);
            return TRUE;
        case IDOK:
            g_RenderValuesRedo = 0;
            RV_GETINT(IDC_RV_BG, g_BgColor[0]);
            RV_GETINT(IDC_RV_BG + 1, g_BgColor[1]);
            RV_GETINT(IDC_RV_BG + 2, g_BgColor[2]);
            RV_GETINT(IDC_RV_SKY, g_SkyColor[0]);
            RV_GETINT(IDC_RV_SKY + 1, g_SkyColor[1]);
            RV_GETINT(IDC_RV_SKY + 2, g_SkyColor[2]);
            RV_GETINT(IDC_RV_GROUND, g_GroundColor[0]);
            RV_GETINT(IDC_RV_GROUND + 1, g_GroundColor[1]);
            RV_GETINT(IDC_RV_GROUND + 2, g_GroundColor[2]);
            g_Dir1Enable = IsDlgButtonChecked(hDlg, IDC_RV_DIR1ENABLE) == BST_CHECKED;
            RV_GETINT(IDC_RV_DIR1, g_Dir1Color[0]);
            RV_GETINT(IDC_RV_DIR1 + 1, g_Dir1Color[1]);
            RV_GETINT(IDC_RV_DIR1 + 2, g_Dir1Color[2]);
            g_Dir2Enable = IsDlgButtonChecked(hDlg, IDC_RV_DIR2ENABLE) == BST_CHECKED;
            RV_GETINT(IDC_RV_DIR2, g_Dir2Color[0]);
            RV_GETINT(IDC_RV_DIR2 + 1, g_Dir2Color[1]);
            RV_GETINT(IDC_RV_DIR2 + 2, g_Dir2Color[2]);
            g_FogEnable = IsDlgButtonChecked(hDlg, IDC_RV_FOG) == BST_CHECKED;
            GetDlgItemText(hDlg, IDC_RV_CUBEMAP, g_CubeMap, 260);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDC_RV_SKYCOLOR:
            RV_CHOOSE(g_SkyColor);
            RV_SETCOLOR(IDC_RV_SKY, g_SkyColor);
            InvalidateRect(GetDlgItem(hDlg, IDC_RV_SKYCOLOR), NULL, TRUE);
            return TRUE;
        case IDC_RV_DIR1COLOR:
            RV_CHOOSE(g_Dir1Color);
            RV_SETCOLOR(IDC_RV_DIR1, g_Dir1Color);
            InvalidateRect(GetDlgItem(hDlg, IDC_RV_DIR1COLOR), NULL, TRUE);
            return TRUE;
        case IDC_RV_DIR2COLOR:
            RV_CHOOSE(g_Dir2Color);
            RV_SETCOLOR(IDC_RV_DIR2, g_Dir2Color);
            InvalidateRect(GetDlgItem(hDlg, IDC_RV_DIR2COLOR), NULL, TRUE);
            return TRUE;
        case IDC_RV_BROWSE:
            file[0] = 0;
            memset(file + 1, 0, sizeof(file) - 1);
            title[0] = 0;
            memset(title + 1, 0, sizeof(title) - 1);
            _getcwd(dir, 256);
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hDlg;
            ofn.hInstance = NULL;
            ofn.lpstrFilter = g_FilterDds;
            ofn.lpstrCustomFilter = NULL;
            ofn.nMaxCustFilter = 0;
            ofn.nFilterIndex = 0;
            ofn.nMaxFile = 260;
            ofn.nMaxFileTitle = 512;
            ofn.lpstrInitialDir = dir;
            ofn.lpstrTitle = NULL;
            ofn.nFileOffset = 0;
            ofn.nFileExtension = 0;
            ofn.lpstrDefExt = "dds";
            ofn.lCustData = 0;
            ofn.lpfnHook = NULL;
            ofn.lpTemplateName = NULL;
            ofn.lpstrFile = file;
            ofn.lpstrFileTitle = title;
            ofn.Flags = OFN_HIDEREADONLY | OFN_CREATEPROMPT;
            if (!GetOpenFileName(&ofn))
                return TRUE;
            SetDlgItemText(hDlg, IDC_RV_CUBEMAP, file);
            return TRUE;
        case IDC_RV_BGCOLOR:
            RV_CHOOSE(g_BgColor);
            RV_SETCOLOR(IDC_RV_BG, g_BgColor);
            InvalidateRect(GetDlgItem(hDlg, IDC_RV_BGCOLOR), NULL, TRUE);
            return TRUE;
        case IDC_RV_GROUNDCOLOR:
            RV_CHOOSE(g_GroundColor);
            RV_SETCOLOR(IDC_RV_GROUND, g_GroundColor);
            InvalidateRect(GetDlgItem(hDlg, IDC_RV_SKYCOLOR), NULL, TRUE);
            return TRUE;
        }
        break;

    case WM_INITDIALOG:
        RV_SETCOLOR(IDC_RV_BG, g_BgColor);
        RV_SETCOLOR(IDC_RV_SKY, g_SkyColor);
        RV_SETCOLOR(IDC_RV_GROUND, g_GroundColor);
        if (g_Dir1Enable)
            CheckDlgButton(hDlg, IDC_RV_DIR1ENABLE, BST_CHECKED);
        else
            CheckDlgButton(hDlg, IDC_RV_DIR1ENABLE, BST_UNCHECKED);
        RV_SETCOLOR(IDC_RV_DIR1, g_Dir1Color);
        if (g_Dir2Enable)
            CheckDlgButton(hDlg, IDC_RV_DIR2ENABLE, BST_CHECKED);
        else
            CheckDlgButton(hDlg, IDC_RV_DIR2ENABLE, BST_UNCHECKED);
        RV_SETCOLOR(IDC_RV_DIR2, g_Dir2Color);
        if (g_FogEnable)
            CheckDlgButton(hDlg, IDC_RV_FOG, BST_CHECKED);
        else
            CheckDlgButton(hDlg, IDC_RV_FOG, BST_UNCHECKED);
        SetDlgItemText(hDlg, IDC_RV_CUBEMAP, g_CubeMap);
        return TRUE;

    case WM_DRAWITEM:
        lb.lbStyle = BS_SOLID;
        lb.lbColor = RGB(255, 0, 0);
        lb.lbHatch = 0;
        if (wParam == IDC_RV_BGCOLOR)
            lb.lbColor = RGB(g_BgColor[0], g_BgColor[1], g_BgColor[2]);
        else if (wParam == IDC_RV_SKYCOLOR)
            lb.lbColor = RGB(g_SkyColor[0], g_SkyColor[1], g_SkyColor[2]);
        else if (wParam == IDC_RV_GROUNDCOLOR)
            lb.lbColor = RGB(g_GroundColor[0], g_GroundColor[1], g_GroundColor[2]);
        else if (wParam == IDC_RV_DIR1COLOR)
            lb.lbColor = RGB(g_Dir1Color[0], g_Dir1Color[1], g_Dir1Color[2]);
        else if (wParam == IDC_RV_DIR2COLOR)
            lb.lbColor = RGB(g_Dir2Color[0], g_Dir2Color[1], g_Dir2Color[2]);
        dis = (DRAWITEMSTRUCT *)lParam;
        oldpen = SelectObject(dis->hDC, CreatePen(PS_SOLID, 1, RGB(0, 0, 0)));
        oldbrush = SelectObject(dis->hDC, CreateBrushIndirect(&lb));
        Rectangle(dis->hDC, dis->rcItem.left, dis->rcItem.top, dis->rcItem.right, dis->rcItem.bottom);
        DeleteObject(SelectObject(dis->hDC, oldpen));
        DeleteObject(SelectObject(dis->hDC, oldbrush));
        return TRUE;
    }
    return FALSE;
}
