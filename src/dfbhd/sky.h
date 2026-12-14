// sky.h -- the sky, the fog and the far terrain (sky.cpp, package P9).
// render1.h includes it. The files that only use the settings of the sky
// (g_Sky) include this header alone: render1.h includes glib.h, whose
// declarations of the GFont functions are not the same as those of nlib.h.

#ifndef SKY_H
#define SKY_H

#include "dfint.h"
#include <windows.h>

#include "vecmath.h"

// sky.cpp: a colour that fades to another one (0x30 bytes).
struct COLORFADE {
    DWORD color;                                // +0x00, the target
    int cur;                                    // +0x04
    int time;                                   // +0x08
    DWORD base;                                 // +0x0c, the colour of the mission
    int v[4];                                   // +0x10, the components << 20
    int d[4];                                   // +0x20
};

// The settings of the sky, the fog and the far terrain (0xacc bytes,
// g_Sky 0xb63320).
struct SKYINFO {
    char lodtex[16];                            // +0x000, the textures of CLod
    char lodtex2[16];                           // +0x010
    char sun[16];                               // +0x020, fsun.3di (models.cpp: the model of the rain)
    char glare[16];                             // +0x030, fglare.3di (models.cpp: of the snow)
    char star[16];                              // +0x040, fstar.3di (models.cpp: of the splashes)
    int unknown050;                             // +0x050
    int water;                                  // +0x054, the height of the water
    int unknown058;                             // +0x058
    DWORD lightning;                            // +0x05c, the colour of the lightning
    COLORFADE fades[10];                        // +0x060, the colours that the script commands set:
                                                //  0 ceiling, 1 cloud, 2 floor, 3 fogcolor, 4 skyfogcolor,
                                                //  5 sun, 6 sky, 7 ground, 8 gain, 9 (models.cpp: the ambient light)
                                                //  (fades[3].cur: the colour of the fog, +0x0f4;
                                                //  fades[4].cur: of the far terrain, +0x124)
    int unknown240;                             // +0x240
    int unknown244;                             // +0x244
    DWORD unknown248;                           // +0x248
    DWORD unknown24c;                           // +0x24c
    DWORD unknown250;                           // +0x250
    DWORD unknown254;                           // +0x254
    DWORD unknown258;                           // +0x258
    int fogmode;                                // +0x25c
    int cloudtime;                              // +0x260, the move of the clouds (CLod::Draw)
    int fogdist;                                // +0x264, the end of the fog (16.16); added to the radius of a hull
    int fogdistwant;                            // +0x268, "movefog", "fogdist"
    int fogdiststep;                            // +0x26c
    int sunfade;                                // +0x270, "sunfade"
    int sunfadewant;                            // +0x274
    int sunfadestep;                            // +0x278
    int unknown27c;                             // +0x27c
    int unknown280;                             // +0x280
    int fov;                                    // +0x284, "fov" (16.16)
    int loddist;                                // +0x288
    int skyheight;                              // +0x28c, "skyheight"
    int unknown290;                             // +0x290
    int skyspeed;                               // +0x294, "skyspeed"
    int fogdistmax;                             // +0x298
    int quake;                                  // +0x29c, "quake"
    int unknown2a0;                             // +0x2a0
    int unknown2a4;                             // +0x2a4
    int flash;                                  // +0x2a8, "flash"
    int farflash;                               // +0x2ac, "farflash"
    int unknown2b0;                             // +0x2b0
    int unknown2b4;                             // +0x2b4
    int randindex;                              // +0x2b8, lights.cpp, main.cpp: the flicker of the lights
    int randtable[256];                         // +0x2bc
    int randtable2[256];                        // +0x6bc
    int unknownabc;                             // +0xabc, the values of the mission
    int unknownac0;                             // +0xac0
    int unknownac4;                             // +0xac4
    int unknownac8;                             // +0xac8
};
extern SKYINFO g_Sky;                                        // 0xb63320

extern "C" {
void SetSky(SKYINFO *sky);                                   // 0x4f6110
void GetSky(SKYINFO *sky);                                   // 0x4f6130
void InitColorFade(COLORFADE *f);                            // 0x4f4f80
void WaterCross(VECTOR *a, VECTOR *b, VECTOR *out);          // 0x4f6080
void InitSky(void);                                          // 0x4f43e0
int LoadSky(char *trn, char *env, DFINT arg);                  // 0x4f4580
void ResetSkyColors(void);                                   // 0x4f4ff0
void ApplySkyFog(void);                                      // 0x4f5450
void StartColorFade(COLORFADE *f, int time);                 // 0x4f54c0
void UpdateColorFade(COLORFADE *f);                          // 0x4f5570
}

// rstream1.cpp: the sun (0x24 bytes): its height (in degrees), its
// direction, its distance and its place. Its place is also the wind of
// the ripples and of the rounds (g_Wind).
struct SUN {
    int elev;                                   // +0x00
    int angle;                                  // +0x04
    int dist;                                   // +0x08
    int r;                                      // +0x0c
    VECTOR wind;                                // +0x10, x, y, z
    int hx;                                     // +0x1c
    int hy;                                     // +0x20
};

// rstream1.cpp: a ripple of the water (0x14 bytes).
struct RIPPLE {
    int x, y, z;
    int unknown0c;
    int active;                                 // +0x10
};

// rstream1.cpp: the ripples, the sun and the place of the ripples are one
// structure in retail (0x5038 bytes): ClearRipples clears all of it, and
// UpdateRipples ends its loop at the sun.
struct RIPPLES {
    RIPPLE rip[1024];                           // +0x0000
    SUN sun;                                    // +0x5000
    int x, y, z;                                // +0x5024, the last place of UpdateRipples
    int mode;                                   // +0x5030
    int unknown5034;
};

extern "C++" RIPPLES g_Ripples;                 // 0xe14db0 (rstream1.cpp)

#define g_Sun (g_Ripples.sun)                   // 0xe19db0
#define g_Wind (g_Ripples.sun.wind)             // 0xe19dc0
#define g_RippleX (g_Ripples.x)                 // 0xe19dd4
#define g_RippleY (g_Ripples.y)                 // 0xe19dd8
#define g_RippleZ (g_Ripples.z)                 // 0xe19ddc
#define g_RippleMode (g_Ripples.mode)           // 0xe19de0

#endif
