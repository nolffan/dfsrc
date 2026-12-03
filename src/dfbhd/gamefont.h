// gamefont.h -- a font of the game (0x0c bytes; grm.cpp). g_GameFonts
// (0x95b9b0, main.cpp) holds four of them: the small and big Arial fonts and
// the Impact fonts of 22 and 38 points. g_SmallFont is g_GameFonts[1]
// (0x95b9bc).
// Reconstructed for dfsrc from dfbhd.exe.

#ifndef GAMEFONT_H
#define GAMEFONT_H

class GFont;
struct GAMEFONT {
    GFont *font;                                // +0x00
    float sx;                                   // +0x04
    float sy;                                   // +0x08
};

#endif
