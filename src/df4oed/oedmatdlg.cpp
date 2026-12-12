// oedmatdlg.cpp -- the material dialog of the object editor (EditMaterial):
// the controls to the material and back, and the text of the functions
// of time of a material.
// Reconstructed for dfsrc from df4oed.exe (0x402590..). The name of the
// file is ours.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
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
