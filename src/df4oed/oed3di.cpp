// oed3di.cpp -- the object editor: the export of the models to the 3DI
// file of the game: the log of the export (3di_log.txt) and the list of
// the models of the export.
// Reconstructed for dfsrc from df4oed.exe (0x42ad90..). The names of the
// file and of the functions are ours.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <d3d8.h>
#include "glib.h"
#include "oed.h"

extern "C" {
int file_ExistsEx(char *name);                          // 0x486fd0 (file.c)
void *fmem_Free(void *p);                               // 0x486d00
}
int Ghw_DestroyTexture(GTexture *t);                    // 0x47bbf0 (glib.cpp)
int Ghw_DestroyMaterial(GMaterial *m);                  // 0x47bec0 (glib.cpp)

#pragma auto_inline(off)

// A material of a part of a model of the export.
struct EXPMAT {
    char unknown00[0x84];
    GTexture *texture;          // +0x84
    GMaterial *material;        // +0x88
    GMaterial *material2;       // +0x8c
    char unknown90[0xe8 - 0x90];
};                              // 0xe8 bytes

// A part of a model of the export.
struct EXPPART {
    void *unknown00;
    void *data;                 // +0x04
    char unknown08[0x68 - 8];
    int nmats;                  // +0x68
    EXPMAT *mats;               // +0x6c
};

// The buffer of a model of the export.
struct EXPBUF {
    void *unknown00;
    void *unknown04;
    void *data;                 // +0x08
};

// A model of the export (0x188 bytes).
class CExpModel {
public:
    CExpModel(char *name);
    void Free();
    void ReleaseMaterials();

    CExpModel *m_Next;          // +0x000
    char unknown004[0x20 - 4];
    int m_NumParts;             // +0x020
    char unknown024[0x88 - 0x24];
    EXPBUF *m_Buf;              // +0x088
    void *unknown08c;
    void *m_Data90;             // +0x090
    EXPPART *m_Parts[9];        // +0x094
    char *m_Array;              // +0x0b8, new[]
    void *m_DataBc;             // +0x0bc
    void *unknown0c0;
    void *m_DataC4;             // +0x0c4
    void *unknown0c8;
    void *m_DataCc;             // +0x0cc
    void *m_DataD0;             // +0x0d0
    void *unknown0d4;
    void *m_DataD8;             // +0x0d8
    char unknown0dc[0xf0 - 0xdc];
    char *m_ArrayF0;            // +0x0f0, new[]
    char unknown0f4[0x10c - 0xf4];
    char m_Name[0x28];          // +0x10c
    int m_Unknown134;           // +0x134
    int m_Unknown138;           // +0x138
    char unknown13c[0x188 - 0x13c];
};

int g_LogStarted;                                       // 0x10fdf8c
int g_NumExpModels;                                     // 0x10fd778
CExpModel *g_ExpModels;                                 // 0x10fd780
int g_10fde50;                                          // 0x10fde50
int g_4b8bdc = 1;                                       // 0x4b8bdc

// 0x42ad90
int ExpFileExists(char *name)
{
    return file_ExistsEx(name);
}

// 0x42ada0: adds the line msg to 3di_log.txt; the first call starts the
// file with the date. "<BREAK>" writes a line of dashes; a line that
// starts with "<TIME>" is not written.
void ExpLog(char *msg)
{
    SYSTEMTIME t;
    FILE *f;

    if (!g_LogStarted) {
        f = fopen("3di_log.txt", "wt+");
        if (!f)
            return;
        GetLocalTime(&t);
        fprintf(f, "----------------------------------------------------------------\n");
        fprintf(f, "3di_log.txt - LOG FILE - %i/%i/%i, %i:%02i:%02i\n",
                t.wMonth, t.wDay, t.wYear, t.wHour, t.wMinute, t.wSecond);
        fprintf(f, "----------------------------------------------------------------\n");
        g_LogStarted = 1;
    } else {
        f = fopen("3di_log.txt", "a");
    }
    if (!f)
        return;
    if (!_stricmp(msg, "<BREAK>"))
        fprintf(f, "----------------------------------------------------------------\n");
    else if (strncmp(msg, "<TIME>", 6))
        fprintf(f, msg);
    fclose(f);
}

// 0x42ae90: the model of the export with the name name, or 0.
CExpModel *FindExpModel(char *name)
{
    CExpModel *m;

    for (m = g_ExpModels; m; m = m->m_Next)
        if (!_stricmp(name, m->m_Name))
            return m;
    return 0;
}

// 0x42aed0: clears the model, gives it its name and puts it at the start
// of the list.
CExpModel::CExpModel(char *name)
{
    memset(this, 0, sizeof(*this));
    strcpy(m_Name, name);
    m_Unknown134 = g_10fde50;
    m_Unknown138 = g_4b8bdc;
    m_Next = g_ExpModels;
    g_NumExpModels++;
    g_ExpModels = this;
}

// 0x42af30: frees the data of the model and takes it out of the list.
void CExpModel::Free()
{
    CExpModel *m;
    EXPBUF *b;
    EXPPART *l;
    int i;

    b = m_Buf;
    if (b) {
        if (b->data)
            fmem_Free(b->data);
        delete b;
    }
    for (i = 0; i < m_NumParts; i++) {
        l = m_Parts[i];
        if (l) {
            if (l->data)
                fmem_Free(l->data);
            delete l;
        }
    }
    if (m_Array)
        delete[] m_Array;
    if (m_ArrayF0)
        delete[] m_ArrayF0;
    m_Array = 0;
    m_ArrayF0 = 0;
    if (m_Data90)
        fmem_Free(m_Data90);
    if (m_DataCc)
        fmem_Free(m_DataCc);
    if (m_DataC4)
        fmem_Free(m_DataC4);
    if (m_DataD0)
        fmem_Free(m_DataD0);
    if (m_DataBc)
        fmem_Free(m_DataBc);
    if (m_DataD8)
        fmem_Free(m_DataD8);
    m_Data90 = 0;
    m_DataCc = 0;
    m_DataC4 = 0;
    m_DataD0 = 0;
    m_DataBc = 0;
    m_DataD8 = 0;
    if (g_ExpModels == this) {
        g_ExpModels = m_Next;
    } else {
        for (m = g_ExpModels; m; m = m->m_Next)
            if (m->m_Next == this)
                m->m_Next = m_Next;
    }
    g_NumExpModels--;
}

// 0x42b0a0: releases the textures and the materials of the parts.
void CExpModel::ReleaseMaterials()
{
    EXPPART *p;
    EXPMAT *mat;
    int i, j;

    for (i = 0; i < m_NumParts; i++) {
        p = m_Parts[i];
        if (p && p->nmats) {
            for (j = 0; j < p->nmats; j++) {
                mat = &p->mats[j];
                if (mat->material2)
                    Ghw_DestroyMaterial(mat->material2);
                if (mat->material)
                    Ghw_DestroyMaterial(mat->material);
                if (mat->texture)
                    Ghw_DestroyTexture(mat->texture);
                mat->material2 = 0;
                mat->material = 0;
                mat->texture = 0;
            }
        }
    }
}
