// gcolor.h -- the two colour classes that are given by value (0xaarrggbb).
// Reconstructed for dfsrc from dfbhd.exe. Owner: P13 (glib.h includes it;
// game.h and menu.h take GColor from it).
#ifndef GCOLOR_H
#define GCOLOR_H

// GLib2's colour (Ghw_SetBackColor 0x5a9d00, Ghw_SetClearColor 0x5a9d10,
// Ghw_SetColor 0x5a9d20, Ghw_Set83c 0x5a9d30, GImage::Draw). It has an
// inline constructor and no copy constructor. Thus an explicit
// GColor(c) argument is a register (mov $c,%eax; push %eax: DrawBar
// 0x4b8180), and an integer that converts to a GColor is made in the
// place of the argument (push ecx; mov eax,esp; movl $c,(eax):
// DrawShaderTargets 0x52bdb0, DrawLod 0x4f3740).
struct GColor {
    unsigned long color;
    GColor(unsigned long c) { color = c; }
};

// The game's colour class (its constructor is CColor::CColor 0x41a7a0 of
// actor.cpp, P1): the constructor is not inline, the copy constructor is
// (SetTerrainColors 0x5425e0 converts the fog colour with a call and
// copies the ambient colour in the place of the argument). The lights
// (AddLight 0x50ca40), the terrain fog (SetTerrainFog 0x53d3d0) and the
// streams (SetStreamColors 0x5379f0) take it.
class CColor {
public:
    CColor(unsigned long c);
#ifndef DFSRC_LINUX
    CColor(const CColor &c) { color = c.color; }
#endif
    // (Linux: the implicit copy, the same. A copy constructor of its own
    // makes the class non-trivial there, and a call passes it by a hidden
    // pointer; the game's casts of functions that take a DWORD to ones that
    // take a CColor (SELECTFN, ...) need it passed as the DWORD, as VC6 does.)
    unsigned long color;
};

#endif
