// epilog.cpp -- the actors of the cut scenes (the classes of the script
// items: their start, their save as text, ...) and the epilogue
// (bhd_Epil.tga, the texts STREPILOG_*). Reconstructed for dfsrc from
// dfbhd.exe (0x4efd52..0x4f3140). The name of the file is ours; the
// classes are shown here only by the fields that their methods use (the
// first four bytes are the pointer to the virtual table).

#include <stdio.h>
#include "glib.h"

extern "C" void ScaleUnknowna033a0(float scale);            // 0x4bec70 (dbf.cpp)

extern FILE *g_CinemaFile;                                   // 0xb5a470, the script that is saved
extern int g_CinemaOn;                                       // 0xb5b908 (cinema.cpp)
extern int g_CinemaCamera;                                   // 0xb5b3fc (cinema.cpp)
int g_Unknownb5b36c;                                         // 0xb5b36c
int g_Unknownb5a998;                                         // 0xb5a998
int g_Unknownb5b044;                                         // 0xb5b044

// An item of a scene with a fade (its kind at +0x124).
struct CINEFADE {
    char unknown000[0x124];
    int kind;                                   // +0x124
    char unknown128[0x12c - 0x128];
    int start;                                  // +0x12c
    float speed;                                // +0x130
    GImage *image;                              // +0x134
    int time;                                   // +0x138
    float alpha;                                // +0x13c
    void Start();                                                // 0x4f1210
    void Update();                                               // 0x4f1250
    void Free();                                                 // 0x4f1340
};

// 0x4f1210
void CINEFADE::Start()
{
    time = start;
    switch (kind) {
    case 1:
        alpha = 0.0f;
        break;
    case 2:
        alpha = 1.0f;
        break;
    case 3:
        alpha = 1.0f;
        break;
    }
}

// 0x4f1250
void CINEFADE::Update()
{
    if (time > 0) {
        time--;
        return;
    }
    switch (kind) {
    case 1:
        alpha += speed;
        if (alpha > 1.0f)
            alpha = 1.0f;
        break;
    case 2:
        alpha -= speed;
        if (alpha < 0.0f)
            alpha = 0.0f;
        break;
    case 3:
        alpha = 1.0f;
        break;
    }
}

// 0x4f1340
void CINEFADE::Free()
{
    if (image)
        delete image;
}

// An item with a length and a fade in or out (+0x24).
struct CINEITEM {
    void *vtbl;                                 // +0x00
    int time;                                   // +0x04
    int length;                                 // +0x08
    char unknown0c[0x20 - 0x0c];
    float step;                                 // +0x20
    int kind;                                   // +0x24
    float alpha;                                // +0x28
    void StartFade();                                            // 0x4f14a0
    void UpdateFade();                                           // 0x4f14d0
    void StartLetterbox();                                       // 0x4f1530
    void StartCamera();                                          // 0x4f1e70
};

// 0x4f14a0
void CINEITEM::StartFade()
{
    step = 1.0f / length;
    switch (kind) {
    case 1:
        alpha = 0.0f;
        break;
    case 2:
        alpha = 1.0f;
        break;
    }
}

float g_CinemaFade;                                          // 0xb5b370

// 0x4f14d0
void CINEITEM::UpdateFade()
{
    switch (kind) {
    case 1:
        alpha += step;
        if (alpha > 1.0f)
            alpha = 1.0f;
        break;
    case 2:
        alpha -= step;
        if (alpha < 0.0f)
            alpha = 0.0f;
        break;
    }
    g_CinemaFade = alpha;
    g_Unknownb5a998 = 1;
    g_Unknownb5b044 = 0;
}

// 0x4f1530
void CINEITEM::StartLetterbox()
{
    switch (kind) {
    case 1:
        g_Unknownb5a998 = 0;
        g_Unknownb5b044 = 1;
        break;
    case 2:
        g_Unknownb5a998 = 0;
        g_Unknownb5b044 = 0;
        break;
    }
}

// 0x4f1e70: the camera of the item (PRIMARYCAMERA_INDEX).
void CINEITEM::StartCamera()
{
    g_CinemaCamera = kind;
    g_Unknownb5b36c = 0;
    if (g_CinemaOn)
        ScaleUnknowna033a0(1.0f / 1.66f);
}

// An actor (actor.cpp's CActor): the colour of its text at +0x1a4.
struct CINEACTORC {
    char unknown000[0x1a4];
    int color;                                  // +0x1a4
};
extern "C" CINEACTORC *FindActor(int id);                    // 0x41a7b0 (actor.cpp)

extern "C" void SetCinemaColors(void);

int g_CinemaColor;                                           // 0xb5b050
int g_CinemaColor2;                                          // 0xb5b8e8
int g_CinemaCamera2;                                         // 0xb5b38c

// 0x4f0ba0: the colours of the actors of the two cameras.
void SetCinemaColors(void)
{
    CINEACTORC *a;

    g_CinemaColor = g_CinemaColor2 = 0x500000;
    a = FindActor(g_CinemaCamera);
    if (a)
        g_CinemaColor = a->color;
    a = FindActor(g_CinemaCamera2);
    if (a)
        g_CinemaColor2 = a->color;
}

// An item that ends the camera (+0x0c, +0x28).
struct CINEEND {
    char unknown00[0x0c];
    int value;                                  // +0x0c
    char unknown10[0x28 - 0x10];
    int cur;                                    // +0x28
    void Start();                                                // 0x4f1d80
};

// 0x4f1d80
void CINEEND::Start()
{
    cur = value;
    if (g_CinemaOn)
        ScaleUnknowna033a0(1.66f);
}

// The teletype texts (+0x70, +0x74) and (+0x80, +0x84).
struct CINETEXT {
    char unknown00[0x70];
    int pos;                                    // +0x70
    int state;                                  // +0x74
    char unknown78[0x80 - 0x78];
    int unknown80;                              // +0x80
    int unknown84;                              // +0x84
    void Start();                                                // 0x4f2220
    void Reset();                                                // 0x4f25a0
};

// 0x4f2220
void CINETEXT::Start()
{
    pos = 0;
    state = 4;
}

// 0x4f25a0
void CINETEXT::Reset()
{
    unknown80 = 0;
    unknown84 = 0;
}

// The edit fade (+0x440, +0x444).
struct CINEEDIT {
    char unknown000[0x440];
    int pos;                                    // +0x440
    int state;                                  // +0x444
    void Start();                                                // 0x4f28b0
};

// 0x4f28b0
void CINEEDIT::Start()
{
    pos = 0;
    state = 4;
}

// A chapter marker of a scene.
class CChapterMarker {
public:
    virtual void v00();
    virtual void v04();
    virtual void v08();
    virtual void v0c();
    virtual void v10();
    virtual void v14();
    virtual void v18();
    virtual void v1c();
    virtual void v20();
    virtual void v24();
    virtual void SaveCommon();                  // +0x28
    int time;                                   // +0x04
    int length;                                 // +0x08
    void Save();                                                 // 0x4f2ab0
};

// 0x4f2ab0
void CChapterMarker::Save()
{
    if (!g_CinemaFile)
        return;
    fprintf(g_CinemaFile, "BEGIN CHAPTERMARKER\n");
    SaveCommon();
    fprintf(g_CinemaFile, "\tTICKS_START    %d\n", time);
    fprintf(g_CinemaFile, "\tTICKS_DURATION %d\n", length);
    fprintf(g_CinemaFile, "END\n\n");
}
