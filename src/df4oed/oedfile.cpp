// oedfile.cpp -- the object editor: the file dialogs and the commands
// that open, save and export the model files.
// Reconstructed for dfsrc from df4oed.exe (0x410290..). The name of the
// file is ours.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include <windows.h>
#include "oed.h"

#pragma auto_inline(off)

// A picture in memory (render1.h).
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

// A picture of 8 bits (render1.h).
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

extern "C" void InitPicture(PICTURE *pic);                     // 0x416700 (dxt.cpp)
extern "C" void InitImage(IMAGEFILE *img);                     // 0x416710 (dxt.cpp)
extern "C" void FreePicture(PICTURE *pic);                     // 0x414b80 (dxt.cpp)
extern "C" int SaveImage(IMAGEFILE *img, char *name);          // 0x415040 (dxt.cpp)
extern "C" int SavePcx8(PICTURE *pic, char *name, DWORD *pal); // 0x414c40 (dxt.cpp)
extern "C" int LoadPcx8(PICTURE *pic, char *name);             // 0x415600 (dxt.cpp)
extern BITMAPINFOHEADER g_DibInfo;              // 0x10fe3bc (oedstart.cpp)
extern RGBQUAD g_DibColors[256];                // 0x10fe3e4 (oedstart.cpp)
extern void *g_DibBits;                         // 0x10fe3b8 (oedstart.cpp)

char g_Filter3da[] = "3DI ASCII file (*.3da)\0*.3da\0";                // 0x4b7724
char g_FilterH3da[] = "3DI ASCII file (*.3da)\0*.3da\0";               // 0x4b7744
char g_FilterAse[] = "Max 2 ASCII files (*.ase)\0*.ase\0"
                     "3DS ASCII files (*.asc)\0*.asc\0";               // 0x4b7764
char g_Filter3di[] = "binary 3DI object file (*.3di)\0*.3di\0";       // 0x4b77a4
char g_FilterSave3da[] = "3DI ASCII file (*.3da)\0*.3da\0";            // 0x4b77cc
char g_FilterSaveAll[] = "3DI ASCII file (*.3da)\0*.3da\0";            // 0x4b77ec
char g_FilterPcx[] = "8 bit PCX file (*.pcx)\0*.pcx\0";                // 0x4b780c
char g_FilterTxt[] = "ASCII text file (*.txt)\0*.txt\0";               // 0x4b782c
char g_FilterOpen3di[] = "3DI Binary file (*.3di)\0*.3di\0";            // 0x4b784c
char g_FilterSaveMask[] = "8 bit pcx file (*.pcx)\0*.pcx\0";           // 0x4b786c
char g_FilterOpenMask[] = "8 bit pcx file (*.pcx)\0*.pcx\0";           // 0x4b788c

char g_OfnDir[256];                             // 0x4de2b0
OPENFILENAME g_Ofn;                             // 0x4de3b0

// 0x410290: the common part of the file dialogs.
void OfnInit(HWND hwnd)
{
    _getcwd(g_OfnDir, 256);
    g_Ofn.lStructSize = sizeof(OPENFILENAME);
    g_Ofn.hwndOwner = hwnd;
    g_Ofn.hInstance = NULL;
    g_Ofn.lpstrFilter = NULL;
    g_Ofn.lpstrCustomFilter = NULL;
    g_Ofn.nMaxCustFilter = 0;
    g_Ofn.nFilterIndex = 0;
    g_Ofn.lpstrFile = NULL;
    g_Ofn.nMaxFile = MAX_PATH;
    g_Ofn.lpstrFileTitle = NULL;
    g_Ofn.nMaxFileTitle = 512;
    g_Ofn.lpstrInitialDir = g_OfnDir;
    g_Ofn.lpstrTitle = NULL;
    g_Ofn.Flags = 0;
    g_Ofn.nFileOffset = 0;
    g_Ofn.nFileExtension = 0;
    g_Ofn.lpstrDefExt = "txt";
    g_Ofn.lCustData = 0;
    g_Ofn.lpfnHook = NULL;
    g_Ofn.lpTemplateName = NULL;
}

// 0x410330
BOOL OfnOpen(HWND hwnd, char *file, char *title)
{
    g_Ofn.hwndOwner = hwnd;
    g_Ofn.lpstrFile = file;
    g_Ofn.lpstrFileTitle = title;
    g_Ofn.Flags = OFN_HIDEREADONLY | OFN_CREATEPROMPT;
    return GetOpenFileName(&g_Ofn);
}

// 0x410370
BOOL OfnSave(HWND hwnd, char *file, char *title)
{
    g_Ofn.hwndOwner = hwnd;
    g_Ofn.lpstrFile = file;
    g_Ofn.lpstrFileTitle = title;
    g_Ofn.Flags = OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT;
    return GetSaveFileName(&g_Ofn);
}

// 0x4103b0
BOOL OfnSaveNoPrompt(HWND hwnd, char *file, char *title)
{
    g_Ofn.hwndOwner = hwnd;
    g_Ofn.lpstrFile = file;
    g_Ofn.lpstrFileTitle = title;
    g_Ofn.Flags = OFN_HIDEREADONLY;
    return GetSaveFileName(&g_Ofn);
}

#define IDC_SCALE_ONE 1046

// 0x4103f0: loads a .3da file into the model m.
void Load3da(HWND hwnd, char *path, char *title, MODEL *m)
{
    char name[100];
    char file[100];
    char text[200];
    unsigned i;
    int r;

    SetCursor(LoadCursor(NULL, IDC_WAIT));
    strcpy(file, path);
    strcpy(name, title);
    r = Read3da(m, file, &g_Scale);
    if (r != 0) {
        if (r < 0) {
            sprintf(text, "Error parsing file, line %i", -r);
            MessageBox(hwnd, text, NULL, MB_OK);
        } else if (r == 1) {
            MessageBox(hwnd, "Unable to open file", NULL, MB_OK);
        } else if (r == 2) {
            MessageBox(hwnd, "Unexpeded EOF", NULL, MB_OK);
        } else {
            MessageBox(hwnd, "Error loading 3da file", NULL, MB_OK);
        }
        return;
    }
    if (g_Scale == 1.0)
        CheckDlgButton(hwnd, IDC_SCALE_ONE, BST_CHECKED);
    else
        CheckDlgButton(hwnd, IDC_SCALE_ONE, BST_UNCHECKED);
    AddRecentFile(file, 1);
    for (i = 0; i < strlen(name); i++)
        if (name[i] == '.')
            name[i] = 0;
    strcpy(m->name, name);
    InvalidateRect(hwnd, NULL, TRUE);
    SetCursor(LoadCursor(NULL, IDC_ARROW));
}

// 0x4105c0
void Open3daDlg(HWND hwnd, MODEL *m)
{
    char file[100] = "";
    char title[100] = "";

    OfnInit(hwnd);
    g_Ofn.lpstrFilter = g_Filter3da;
    if (OfnOpen(hwnd, file, title))
        Load3da(hwnd, file, title, m);
}

// One level of detail of LoadH3daDlg: the letter c replaces the one
// before ".3da".
#define LOAD_LOD(c, n, s1, s2, s3, s4) \
    *te = c; \
    *fe = c; \
    r = Read3da(&g_Models[n], file, &g_Scale); \
    if (r != 0) { \
        if (r < 0) { \
            sprintf(text, s1, -r); \
            MessageBox(hwnd, text, NULL, MB_OK); \
        } else if (r == 1) { \
            MessageBox(hwnd, s2, NULL, MB_OK); \
        } else if (r == 2) { \
            MessageBox(hwnd, s3, NULL, MB_OK); \
        } else { \
            MessageBox(hwnd, s4, NULL, MB_OK); \
        } \
    } else { \
        if (n == 0) \
            AddRecentFile(file, 2); \
        for (i = 0; i < strlen(name); i++) \
            if (name[i] == '.') \
                name[i] = 0; \
        strcpy(g_Models[n].name, name); \
    }

// 0x410640: loads the four levels of detail (the 'h', 'm', 'l' and 't'
// .3da files).
void LoadH3da(HWND hwnd, char *path, char *title)
{
    char name[100];
    char file[100];
    char text[200];
    char *fe, *te;
    unsigned i;
    int r;

    SetCursor(LoadCursor(NULL, IDC_WAIT));
    strcpy(file, path);
    strcpy(name, title);
    fe = file + strlen(file) - 5;
    te = name + strlen(name) - 5;
    LOAD_LOD('h', 0, "Error parsing 'h' file, line %i", "Unable to open 'h' file",
        "Unexpeded EOF in 'h' file", "Error loading 'h' 3da file, h");
    SetExtension(file, "3da");
    LOAD_LOD('m', 1, "Error parsing 'm' file, line %i", "Unable to open 'm' file",
        "Unexpeded EOF in 'm' file", "Error loading 'm' 3da file");
    SetExtension(file, "3da");
    LOAD_LOD('l', 2, "Error parsing 'l' file, line %i", "Unable to open 'l' file",
        "Unexpeded EOF in 'l' file", "Error loading 'l' 3da file");
    SetExtension(file, "3da");
    LOAD_LOD('t', 3, "Error parsing 't' file, line %i", "Unable to open 't' file",
        "Unexpeded EOF in 't' file", "Error loading 't' 3da file");
    if (g_Scale == 1.0)
        CheckDlgButton(hwnd, IDC_SCALE_ONE, BST_CHECKED);
    else
        CheckDlgButton(hwnd, IDC_SCALE_ONE, BST_UNCHECKED);
    if (!g_Models[0].polycollision && !g_Models[1].polycollision &&
        !g_Models[2].polycollision && !g_Models[3].polycollision)
        g_Models[0].polycollision = 1;
    InvalidateRect(hwnd, NULL, TRUE);
    SetCursor(LoadCursor(NULL, IDC_ARROW));
}

// 0x410b20
void OpenH3daDlg(HWND hwnd)
{
    char file[100] = "";
    char title[100] = "";

    OfnInit(hwnd);
    g_Ofn.lpstrFilter = g_FilterH3da;
    if (OfnOpen(hwnd, file, title))
        LoadH3da(hwnd, file, title);
}

// 0x410ba0: loads a 3D Studio MAX .ase file (or a 3D Studio .asc file)
// into the model m.
void LoadAse(HWND hwnd, char *path, char *title, MODEL *m)
{
    char upper[264];
    char file[264];
    char name[264];
    ASESCENE scene;
    unsigned i;
    int r;

    SetCursor(LoadCursor(NULL, IDC_WAIT));
    strcpy(file, path);
    strcpy(name, title);
    strcpy(upper, path);
    _strupr(upper);
    AseInit(&scene);
    if (strstr(upper, ".ASE"))
        r = ReadAse(&scene, file);
    else
        r = ReadAsc(&scene, file);
    if (r != 0) {
        if (r == 1)
            MessageBox(hwnd, "Unable to open file", NULL, MB_OK);
        else
            MessageBox(hwnd, "Error parsing file", NULL, MB_OK);
        return;
    }
    AddRecentFile(file, 3);
    for (i = 0; i < strlen(name); i++)
        if (name[i] == '.')
            name[i] = 0;
    strcpy(scene.name, name);
    ModelClear(m);
    AseToModel(m, &scene, g_Scale);
    ModelFixup(m);
    for (i = 0; (int)i < m->nmats; i++)
        m->mats[i].colortype = 2;
    strcpy(m->name, scene.name);
    AseFree(&scene);
    InvalidateRect(hwnd, NULL, TRUE);
    SetCursor(LoadCursor(NULL, IDC_ARROW));
}

// 0x410db0
void OpenAseDlg(HWND hwnd, MODEL *m)
{
    char file[100] = "";
    char title[100] = "";

    OfnInit(hwnd);
    g_Ofn.lpstrFilter = g_FilterAse;
    if (OfnOpen(hwnd, file, title))
        LoadAse(hwnd, file, title, m);
}

// 0x410e30: exports the four models (the levels of detail) as one .3di
// file.
BOOL Export3diDlg(HWND hwnd)
{
    char file[260];
    char dir[260];
    char title[260];
    BOOL ok;

    OfnInit(hwnd);
    g_Ofn.lpstrFilter = g_Filter3di;
    file[0] = 0;
    title[0] = 0;
    sprintf(dir, "%s\\", g_ExportDir);
    g_Ofn.lpstrInitialDir = dir;
    if (OfnSave(hwnd, file, title)) {
        SetCursor(LoadCursor(NULL, IDC_WAIT));
        ok = Export3di(file, &g_Models[0], &g_Models[1], &g_Models[2], &g_Models[3], 16);
        SetCursor(LoadCursor(NULL, IDC_ARROW));
        if (!ok)
            MessageBox(hwnd, "Unable to export file", NULL, MB_OK);
        return TRUE;
    }
    return FALSE;
}

// 0x410f20
BOOL Save3daDlg(HWND hwnd, MODEL *m)
{
    char file[100];
    char title[100];

    OfnInit(hwnd);
    file[0] = 0;
    title[0] = 0;
    g_Ofn.lpstrFilter = g_FilterSave3da;
    sprintf(file, "%s.3da", m->name);
    if (OfnSave(hwnd, file, title)) {
        Write3da(m, file, g_Scale);
        AddRecentFile(file, 1);
        return TRUE;
    }
    return FALSE;
}

// 0x410fc0: saves the four models; the letter before ".3da" (h, m, l, t)
// selects the level of detail.
BOOL SaveAllDlg(HWND hwnd)
{
    char file[100];
    char title[100];
    char text[200];
    char *fe, *te;

    OfnInit(hwnd);
    g_Ofn.lpstrFilter = g_FilterSaveAll;
    file[0] = 0;
    title[0] = 0;
    sprintf(file, "%s.3da", g_Models[0].name);
    if (OfnSaveNoPrompt(hwnd, file, title)) {
        fe = file + strlen(file) - 5;
        te = title + strlen(title) - 5;
        if (g_Models[0].nobjects) {
            *te = 'h';
            *fe = 'h';
            sprintf(text, "Save %s?", file);
            MessageBox(hwnd, text, "Save All", MB_YESNO);
            Write3da(&g_Models[0], file, g_Scale);
        }
        if (g_Models[1].nobjects) {
            *te = 'm';
            *fe = 'm';
            sprintf(text, "Save: %s?", file);
            MessageBox(hwnd, text, "Save All", MB_YESNO);
            Write3da(&g_Models[1], file, g_Scale);
        }
        if (g_Models[2].nobjects) {
            *te = 'l';
            *fe = 'l';
            sprintf(text, "Save: %s?", file);
            MessageBox(hwnd, text, "Save All", MB_YESNO);
            Write3da(&g_Models[2], file, g_Scale);
        }
        if (g_Models[3].nobjects) {
            *te = 't';
            *fe = 't';
            sprintf(text, "Save: %s?", file);
            MessageBox(hwnd, text, "Save All", MB_YESNO);
            Write3da(&g_Models[3], file, g_Scale);
        }
        return TRUE;
    }
    return FALSE;
}

// 0x4111c0: saves the picture of the rendering as a .pcx file.
BOOL ExportPcxDlg(HWND hwnd)
{
    IMAGEFILE img;
    char file[100];
    char title[100];
    unsigned char pal[256 * 3];
    int i;

    OfnInit(hwnd);
    file[0] = 0;
    title[0] = 0;
    g_Ofn.lpstrFilter = g_FilterPcx;
    if (OfnSave(hwnd, file, title)) {
        InitImage(&img);
        img.width = (short)abs(g_DibInfo.biWidth);
        img.height = (short)abs(g_DibInfo.biHeight);
        img.data = (unsigned char *)g_DibBits;
        for (i = 0; i < 256; i++) {
            pal[i * 3] = g_DibColors[i].rgbRed;
            pal[i * 3 + 1] = g_DibColors[i].rgbGreen;
            pal[i * 3 + 2] = g_DibColors[i].rgbBlue;
        }
        SaveImage(&img, file);
        return TRUE;
    }
    return FALSE;
}

// 0x411290: writes the information of the model m to a text file.
BOOL SaveModelInfo(HWND hwnd, MODEL *m)
{
    char file[100];
    char title[100];
    SYSTEMTIME st;
    FILE *f;
    int verts, polys;
    int nv, np;
    int i;

    OfnInit(hwnd);
    g_Ofn.lpstrFilter = g_FilterTxt;
    file[0] = 0;
    title[0] = 0;
    if (OfnSave(hwnd, file, title)) {
        verts = 0;
        polys = 0;
        f = fopen(file, "w");
        if (!f) {
            MessageBox(hwnd, "Unable to open file", NULL, MB_OK);
            return TRUE;
        }
        GetLocalTime(&st);
        fprintf(f, "Graphic Object: %s, %i/%i/%i, %i:%2i\n\n", m->name, st.wMonth, st.wDay, st.wYear,
            st.wHour, st.wMinute);
        fprintf(f, "Objects: %i\n", m->nobjects);
        for (i = 0; i < m->nobjects; i++) {
            nv = m->objects[i].nverts;
            np = m->objects[i].npolys;
            fprintf(f, "  %s %5i %5i\n", m->objects[i].name, nv, np);
            verts += nv;
            polys += np;
        }
        fprintf(f, "  Total Vert: %i\n", verts);
        fprintf(f, "  Total Poly: %i\n\n", polys);
        fprintf(f, "Attachment Points: %i\n", m->nattach);
        for (i = 0; i < m->nattach; i++)
            fprintf(f, "  %s\n", m->attach[i].name);
        fprintf(f, "\n");
        fprintf(f, "Materials: %i\n", m->nmats);
        for (i = 0; i < m->nmats; i++)
            fprintf(f, "  %s\n", m->mats[i].name);
        fprintf(f, "\n");
        fclose(f);
        return TRUE;
    }
    return FALSE;
}

// 0x4114c0: asks for a .3di file; name is empty if the user cancels.
void Ask3diDlg(HWND hwnd, char *name)
{
    char file[100];
    char title[100];

    OfnInit(hwnd);
    g_Ofn.lpstrFilter = g_FilterOpen3di;
    file[0] = 0;
    title[0] = 0;
    if (OfnOpen(hwnd, file, title))
        strcpy(name, file);
    else
        *name = 0;
}

// 0x411530: makes a mask from an 8-bit .pcx file: each pixel that is not 0
// becomes 255, and the picture is saved with a palette of greys.
void ImportPcxDlg(HWND hwnd)
{
    PICTURE pic;
    char file[100];
    char title[100];
    char text[200];
    DWORD pal[256];
    int r;
    int i;

    OfnInit(hwnd);
    InitPicture(&pic);
    g_Ofn.lpstrFilter = g_FilterOpenMask;
    file[0] = 0;
    title[0] = 0;
    if (!OfnOpen(hwnd, file, title))
        return;
    r = LoadPcx8(&pic, file);
    if (r) {
        if (r == 1) {
            sprintf(text, "Error: unable to open %s!", file);
            MessageBox(hwnd, text, NULL, MB_OK);
        } else if (r == 2) {
            MessageBox(hwnd, "Error: out of memory!", NULL, MB_OK);
        } else if (r == 3) {
            sprintf(text, "Error: %s is not 8bit!", file);
            MessageBox(hwnd, text, NULL, MB_OK);
        } else {
            MessageBox(hwnd, "Error: unknown error!", NULL, MB_OK);
        }
        return;
    }
    for (i = 0; i < pic.size; i++)
        if (pic.data[i])
            pic.data[i] = 0xff;
    g_Ofn.lpstrFilter = g_FilterSaveMask;
    title[0] = 0;
    if (OfnSave(hwnd, file, title)) {
        for (i = 0; i < 256; i++)
            pal[i] = i * 0x10101;
        r = SavePcx8(&pic, file, pal);
        if (r) {
            if (r == 1) {
                sprintf(text, "Error: unable to open %s!", file);
                MessageBox(hwnd, text, NULL, MB_OK);
            } else {
                MessageBox(hwnd, "Error: unknown error!", NULL, MB_OK);
            }
            return;
        }
    }
    FreePicture(&pic);
    InvalidateRect(hwnd, NULL, TRUE);
}
