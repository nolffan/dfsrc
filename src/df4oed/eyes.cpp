// eyes.cpp -- the meshes of the GRM models (GRMMESH, render1.h): their
// .MDT and .TGA files, the eyes (eyelimits, eyetexture) and the base
// texture. Reconstructed for dfsrc from dfbhd.exe (0x4f75e0..0x4f8500).
// The name of the file is ours.
// df4oed.exe: the game's file (src/dfbhd/eyes.cpp), of which the object
// editor links the functions below (/OPT:REF), at its own addresses.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "render1.h"
#include "tokfile.h"
#include <shlwapi.h>

// The initialiser 0x4f75e0 is only `ret` (a class with an empty
// constructor; not known yet).
struct EYESUNKNOWN {
    int unknown00;
    EYESUNKNOWN() {}
};
EYESUNKNOWN g_EyesUnknown;                                   // (0x4f75e0)

// 0x41d3b0
// dfbhd.exe 0x4f75f0
GRMMESH::GRMMESH()
{
    name[0] = 0;
    tex = 0;
    mat = 0;
    eyetex = 0;
    eyemat = 0;
    tex31c = 0;
    tex320 = 0;
    mat324 = 0;
    buf[0].data = 0;
    buf[0].unknown04 = 0;
    buf[0].unknown08 = 0;
    buf[1].data = 0;
    buf[1].unknown04 = 0;
    buf[1].unknown08 = 0;
    buf[2].data = 0;
    buf[2].unknown04 = 0;
    buf[2].unknown08 = 0;
}

// (0x411c20: the retail link folds this empty function with the empty
// functions of oeddlg.cpp.)
GRMMESH::~GRMMESH()
{
}

// 0x4279e0
// dfbhd.exe 0x4f84a0
void GRMMESH::FreeBufs()
{
    if (buf[0].data) {
        delete buf[0].data;
        buf[0].data = 0;
    }
    if (buf[1].data) {
        delete buf[1].data;
        buf[1].data = 0;
    }
    if (buf[2].data) {
        delete buf[2].data;
        buf[2].data = 0;
    }
}

int g_Gesture;                                               // 0xb79e20
