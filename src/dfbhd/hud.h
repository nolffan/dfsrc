// hud.h -- the HUD (package P9, 0x5009c0..0x50c000): hud.cpp and
// hudmisc.cpp. The functions of the game have C linkage (docs/DFBHD.md).

#ifndef HUD_H
#define HUD_H

#include "vecmath.h"

class GMaterial;
class GTexture;
class GImage;

// A texture of the HUD with its size (0x0c bytes).
struct HUDTEX {
    GMaterial *mat;                             // +0x00
    int width;                                  // +0x04
    int height;                                 // +0x08
};

// A block of a save file: where it is, its count of records and their
// size.
struct SAVEBLOCK {
    long offset;                                // +0x00
    int count;                                  // +0x04
    int size;                                   // +0x08
};

// The directory of a save file (the block of the HUD at +0x2c8).
struct SAVEDIR {
    char unknown000[0x2c8];
    SAVEBLOCK hud;                              // +0x2c8
};

// A target that the HUD shows (16 bytes, 64 at 0xbeab48).
struct HUDTARGET {
    struct OBJECT *obj;                         // +0x00
    VECTOR pos;                                 // +0x04
};
extern HUDTARGET g_HudTargets[64];                           // 0xbeab48 (hud.cpp)

extern "C" {
int file_ExistsEx(char *name);                               // 0x564200 (nlib.h)
GTexture *LoadHudTexture(char *name, int *width, int *height); // 0x502be0
void LoadHudTex(char *name, HUDTEX *tex);                    // 0x502d10
void SetHudOn(int on);                                       // 0x500f70
int HudOn(void);                                             // 0x500f80
void ResetHud(void);                                         // 0x500f90 (dcb.cpp: Unknown500f90)
void FreeHudImages(void);                                    // 0x501550
void InitMfdVerts(void);                                     // 0x5015a0
void ResetHudState(void);                                    // 0x5016d0
GImage *LoadHudImage(char *name, int format, unsigned long flags); // 0x501700
int DrawHudLine(VECTOR *a, VECTOR *b, int color, int n);     // 0x501840
int DrawHudCircle(VECTOR *c, int r, int color, int n);       // 0x501c80
void ToggleHudMode(void);                                    // 0x501810
void SetHudMode(int mode);                                   // 0x501830
void FlushHudPrims(void);                                    // 0x506750
void GridLetters(int x, char *buf);                          // 0x507c50
void SetHudValue(int i, int v);                              // 0x50a990
void SetHudItems(int bit);                                   // 0x50ae50
void LoadMfdTexture(void);                                   // 0x50ae90
void AddHudTarget(struct OBJECT *obj);                       // 0x50af40
void AddHudHit(int kind, VECTOR *pos, int arg);              // 0x50afb0
char HealthState(struct OBJECT *obj);                        // 0x50be60
int HealthLevel(struct OBJECT *obj, char state);             // 0x50bed0
int LoadHudState(void *file, SAVEDIR *dir);                   // 0x50bf40
int SaveHudState(void *file, SAVEDIR *dir);                   // 0x50bfa0
}

#endif
