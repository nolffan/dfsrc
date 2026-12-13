// noasm-file: src/dfbhd/polytrnmp.cpp
// noasm-names: GroundZSmooth
//
// tests/noasm/test_polytrnmp.cpp -- the height of the ground between the
// four corners of the height map (GroundZSmooth; SmoothHeight is the same
// C version): against the assembly, on a random map, at random points and
// at the edges (the map wraps at 1024).
#include "noasm_test.h"

unsigned short *g_HeightMap;    // (the game's is in another file)

extern "C" {
int GroundZSmooth(int x, int y);
int noasm_GroundZSmooth(int x, int y);
}

int main(void)
{
    static unsigned short map[1024 * 1024];
    for (int i = 0; i < 1024 * 1024; i++)
        map[i] = (unsigned short)(i % 7 ? rnd() & 0x7fff : rnd());
    g_HeightMap = map;
    for (g_Input = 0; g_Input < 3000000; g_Input++) {
        int x = (int)rnd(), y = (int)rnd();
        if (g_Input % 5 == 0) x |= 0x03ff0000;      // the last column
        if (g_Input % 7 == 0) y |= 0x03ff0000;      // the last row
        SAME(noasm_GroundZSmooth(x, y), GroundZSmooth(x, y), "GroundZSmooth");
    }
    return done();
}
