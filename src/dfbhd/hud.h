// hud.h -- the HUD (package P9, 0x5009c0..0x50c000): hud.cpp and
// hudmisc.cpp. The functions of the game have C linkage (docs/DFBHD.md).

#ifndef HUD_H
#define HUD_H

#include "vecmath.h"
#include "hudblock.h"

class GMaterial;
class GTexture;
class GImage;

// The vertices of the HUD (GVERTEX, without its destructor: a global
// GVERTEX array would get a destructor at exit, and a local array an
// unwind state).
struct HUDVERT {
    float x, y, z, rhw;
    unsigned long diffuse;
    unsigned long specular;
    float u0, v0;
    float u1, v1;
};

// A line of text that fades out (0x80 bytes; overlay.cpp).
struct FADELINE {
    char text[0x78];                            // +0x00
    unsigned long color;                        // +0x78
    int time;                                   // +0x7c, frames to show
};
extern FADELINE g_FadeLines1[4];                             // 0x875f88, the lines 1..3 (overlay.cpp)
extern FADELINE g_FadeLines2[4];                             // 0x87738c, the lines 1..3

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

// What the HUD shows as an icon that fades in (its texture at +0xe0).
struct HUDICON {
    char unknown00[0x0c];
    int mode;                                   // +0x0c, 1: count g_HudRounds
    char unknown10[0x58 - 0x10];
    int unknown58;                              // +0x58
    int unknown5c;                              // +0x5c
    char unknown60[0xe0 - 0x60];
    HUDTEX tex;                                 // +0xe0
    char unknownec[0x180 - 0xec];
    HUDTEX tex1;                                // +0x180, the picture of the ammunition
    int x1;                                     // +0x18c
    int y1;                                     // +0x190
    HUDTEX tex2;                                // +0x194, one round or clip
    int x2;                                     // +0x1a0
    int y2;                                     // +0x1a4
    int dx;                                     // +0x1a8, from one round to the next
    int dy;                                     // +0x1ac
    char unknown1b0[0x1e3 - 0x1b0];
    char name[0x20];                            // +0x1e3, the key of its name in WepDes
};
#ifndef DFSRC_MODERN  /* hudblock.h */
extern HUDICON *g_HudIcon;                                   // 0xbf01b4 (hudmisc.cpp)
#endif
#ifndef DFSRC_MODERN  /* hudblock.h */
extern int g_HudRounds;                                      // 0xbf008c (hudmisc.cpp), -1: none
#endif
#ifndef DFSRC_MODERN  /* hudblock.h */
extern int g_HudClips;                                       // 0xbf0090 (hudmisc.cpp), -1: none
#endif

// A player of the network game (client.h's PLAYER: the fields that the HUD
// reads).
struct HUDPLAYER {
    char unknown00[0x10];
    char used;                                  // +0x10
    char unknown11[0x13 - 0x11];
    unsigned char score;                        // +0x13
    char *name;                                 // +0x14
    char unknown18[0x20 - 0x18];
    struct OBJECT *obj;                         // +0x20
    char unknown24[0x28 - 0x24];
    char flash;                                 // +0x28
};

// A player of the game and its object (clientmsg.cpp's PLAYERREF; the
// list g_ClientStats2, 0x7c7280, of g_ClientStats2Count, 0x7c7284).
struct HUDPLAYERREF {
    struct OBJECT *obj;
    HUDPLAYER *player;
};

struct D3DXVECTOR3;
struct VIEWPORT;
struct HUDCIRCLE;
extern "C" {
void MapPoint(D3DXVECTOR3 *out, VECTOR *p);                  // 0x540e70 (polytrnmp.cpp, P11)
int FlagColor(struct OBJECT *obj, int *kind, DWORD *color);  // 0x506c20
void DrawMapCircle(VIEWPORT *view, HUDCIRCLE *c);               // 0x506d50
void DrawObjectCircle(struct OBJECT *obj, int a, int b, int c, int d, int alpha); // 0x506e30
void DrawObjMark(struct OBJECT *obj, int a, int b, int c, int d, int e, int f, int color, int kind); // 0x506f00
void DrawMapObject(struct OBJECT *obj, int a, int b, int c, int d, int e, int f); // 0x507480
void DrawMapPlayers(int a, int b, int c, int d, int e, int unused, int f); // 0x5079c0
void DrawViewBox(int x1, int y1, int x2, int y2);            // 0x5091e0
void DrawGridRef(int x, int y, int color);                   // 0x5092d0
void DrawHudQuad(int x, int y, int w, int h, int tw, int th, GMaterial *mat, DWORD color); // 0x502a60
void DrawHealthBar(void);                                    // 0x50a010
void DrawChargeBar(void);                                    // 0x50a190
void DrawAmmoIcons(void);                                    // 0x50a350
void DrawHelpKey(void);                                      // 0x50a510
void DrawTeamText(void);                                     // 0x50ab20
void DrawWeaponIcon(void);                                      // 0x50a8e0
void DrawFadeLines(void);                                    // 0x50ace0
void UpdateHudHits(int frame);                               // 0x50a9d0
int file_ExistsEx(char *name);                               // 0x564200 (nlib.h)
void DrawHudItems(int a);                                    // 0x503230
void DrawAmmoText(void);                                     // 0x503c80
int ParseHudPicture(struct TOKENS *tokens, int line);        // 0x500a00
void DrawWaypointDist(void);                                 // 0x503f10
void DrawMsText(void);                                       // 0x5040d0
void WaypointName(struct OBJECT *obj, char **name);          // 0x503de0
GTexture *LoadHudTexture(char *name, int *width, int *height); // 0x502be0
void LoadHudTex(char *name, HUDTEX *tex);                    // 0x502d10
int HudProject(VECTOR *v);                                   // 0x502d60
void DrawHudRectBox(struct HUDRECT r, struct HUDPOINT c, float size); // 0x507650
void DrawUserPointLabels(void);                              // 0x50b050
void SetHudOn(int on);                                       // 0x500f70
int HudOn(void);                                             // 0x500f80
void ResetHud(void);                                         // 0x500f90 (dcb.cpp: ResetHud)
void FreeHudImages(void);                                    // 0x501550
void InitMfdVerts(void);                                     // 0x5015a0
void ResetHudState(void);                                    // 0x5016d0
GImage *LoadHudImage(char *name, int format, unsigned long flags); // 0x501700
int DrawHudLine(VECTOR *a, VECTOR *b, int color, int n);     // 0x501840
int DrawHudArrow(VECTOR *a, VECTOR *b, int color, int n);    // 0x501a60
void DrawHudQuadAt(int x, int y, int w, int h, GMaterial *mat, unsigned long color); // 0x502840
void DrawStanceIcon(void);                                   // 0x50a600
void DrawSpinMap(int x1, int y1, int x2, int y2, int back); // 0x5093e0
void DrawMapScreen(void);                                    // 0x507d00
void DrawCompassRose(int x1, int y1, int x2, int y2);        // 0x503400
void DrawHitSectors(void);                                   // 0x5035f0
int DrawHudCircle(VECTOR *c, int r, int color, int n);       // 0x501c80
void ToggleHudMode(void);                                    // 0x501810
void SetHudMode(int mode);                                   // 0x501830
void FlushHudPrims(void);                                    // 0x506750
void GridLetters(int x, char *buf);                          // 0x507c50
void SetHudValue(int i, int v);                              // 0x50a990
void DrawTakeOver(void);                                     // 0x50b5c0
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
