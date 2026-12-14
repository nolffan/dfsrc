// player.cpp -- the player: his weapons and their modes, the target that
// he looks at, the sway of his aim, the overlay menu.
// Reconstructed for dfsrc from dfbhd.exe (0x4884f0..0x48b350). The name of
// the file is ours.

#include "dfint.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "action.h"
#include "world.h"
#include "playertail.h"
#include "stats.h"
#include "grminst.h"
#include "glib.h"

extern "C" {
void PlayerKeyEvent(int event, int arg);
void MenuMouse(int event, int arg);                          // 0x428b30 (neticon.cpp)
int menus_Loaded(void);                                      // 0x4dc2b0
int IsReady(WEAPON *w);                                      // 0x4c8ee0 (weapon.cpp)
int HasRounds(WEAPON *w, OBJECT *obj);                       // 0x4ca630 (weapon.cpp)
int CommandEvent(int event, int cmd, int a, int b, int c, int d, int joy); // 0x4640f0 (pilot.cpp)
void DrawWeaponView(float zoom);
float SetFloat64b4f0(float v);                               // 0x4fbca0 (texcache.cpp)
void SetViewportNear(DWORD x, DWORD y, DWORD w, DWORD h);    // 0x4fb4b0 (texcache.cpp)
void SetViewMatrixAt(struct D3DXMATRIX *m, float fov, float sx, float sy); // 0x4fbed0 (texcache.cpp)
void ObjectLight(OBJECT *obj);                               // 0x4679b0 (main.cpp)
void SetObjectLights(OBJECT *obj);                           // 0x523b50 (render.cpp)
void FPlaceMatrix(FMATRIX *m, PLACE *place);                 // 0x55db60 (fixmath.cpp)
void BoneMatricesAt(FMATRIX *m, FMATRIX *f, GMODEL *model, DFINT anim); // 0x484e20 (bms.cpp)
void DrawModels(GMODEL *model, FMATRIX *m);                  // 0x4ffb20 (mdtcache.cpp)
void DrawModels2(GMODEL *model, FMATRIX *m);                 // 0x4ffba0 (mdtcache.cpp)
int RandomB(void);                                           // 0x55e780
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0
int ClientIdle(void);                                        // 0x4265a0
int menus_Loaded(void);                                      // 0x4dc2b0
void menus_FreeMenu(void);                                   // 0x4dc280
void menus_LoadMenu(char *file, void (*init)(void));         // 0x4dc1f0
extern "C++" void Unknown4e9990(void);                                  // 0x4e9990

int AmmoCount(int cls, OBJECT *obj);                         // 0x4cd480
int WeaponAmmo(WEAPON *w, OBJECT *obj, int *ammo, int *clip); // 0x4cd520 (weapon.cpp)
void PlayMenuSound(DFINT sound);                               // 0x4be3a0 (dbf.cpp)
void SelectSlotWeapon(int n, int unused);
void TroopKeys(void);
void DrawSightLines(void);
void ViewPoint(struct VIEWPORT *view, int *x, int *y);       // 0x52ced0 (vshaders.cpp)
int AmmoBar(int scoped, int index);                          // 0x423b00 (clientmsg.cpp)
void ResetWeaponSway(void);
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void PlaceMatrixEx(MATRIX *m, PLACE *place, int scale);      // 0x55f260
void RotateMatrix(MATRIX *m, int yaw, int pitch, int roll);  // 0x55fe00
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
void MatrixToPlace(PLACE *place, MATRIX *m);                  // 0x55e450 (fixmath.cpp)

int PlayerCanFire(OBJECT *obj);
void AddHudHit(OBJECT *obj, VECTOR *pos, int color);        // 0x50afb0
void PlayerHitFlash(OBJECT *obj, VECTOR *pos);
WEAPON *GiveWeapon(WEAPON *slots, OBJECT *owner, char *from); // 0x4c90e0
int BuildInt2(int *buf, int size, int a, int b);             // 0x423340
void NetSend(int type, int a, int to, void *data, int len);  // 0x4238a0
void SelectWeapon(WEAPON *w);                                // 0x487270
int PickupWeapon(OBJECT *obj, OBJECT *item);
void ToggleScope(void);
int Distance(int a, int b, int c);                           // 0x55e6a0
void NearestFlagBase(void);
int DropWeapon(OBJECT *obj);
int SelectWeaponId(int n);
void SendControl(OBJECT *obj, OBJECT *veh, int kind);        // 0x430de0 (control.cpp)
int WeaponDefIndex(WEAPONDEF *def);                          // 0x4cad90 (weapon.cpp)
void SendShot(OBJECT *obj, int a, int b, int v0, int v1, int v2, int v3, int v4,
              int v5, int x, int y, int z, int yaw, int pitch, int flags); // 0x423830 (clientmsg.cpp: short a, b, char flags)
void NearestBase(void);
void LowerWeapon(int raise);
void ResetZoom(void);
int WeaponMode1(void);
int WeaponMode2(void);
int WeaponReloading(void);
void SetTarget(OBJECT *obj);
void NewSway(void);
int PlayerUse(OBJECT *obj, int arg);
// retail's PlayerUse passes a second argument that DropWeapon does not read
typedef int (*DROPWEAPON2)(OBJECT *obj, int arg);
void CopyPlayerWeapons(void);
void StepLevel(void);
void ToggleOverlayMenu(void);
}

extern int g_9f72e0;                                         // 0x9f72e0
extern DFINT g_Snd_DRY_CLAYSATCH;                              // 0xa02030 (dbf.cpp)
extern int g_872360;                                         // 0x872360, the keys (overlay.cpp)
extern int g_9f212c;                                         // 0x9f212c (links.cpp)
extern "C" char g_Camera[];                                  // 0x715930 (render.cpp)
#define g_CamX0 (*(int *)(g_Camera + 0x24))                  // 0x715954
#define g_CamY0 (*(int *)(g_Camera + 0x28))                  // 0x715958
#define g_CamX1 (*(int *)(g_Camera + 0x2c))                  // 0x71595c
#define g_CamY1 (*(int *)(g_Camera + 0x30))                  // 0x715960
#define g_ViewFMatrix (*(struct D3DXMATRIX *)(g_Camera + 0xfc)) // 0x715a2c
extern "C++" int g_AnimRegs[16];                             // (its file)
#define g_be8b74 (*(int *)((char *)&g_AnimRegs + 0x4))       // 0xbe8b74
#define g_be8b78 (*(int *)((char *)&g_AnimRegs + 0x8))       // 0xbe8b78
#define g_be8b80 (*(int *)((char *)&g_AnimRegs + 0x10))      // 0xbe8b80
extern struct VIEWPORT g_Viewport;                           // 0x9f72c0 (gameloop.cpp)
extern char g_9f21e8;                                        // 0x9f21e8 (links.cpp)
extern VECTOR g_CamSpeed;                                    // 0x7f2dc0 (rotor.cpp)
#include "camera.h"                                     // g_CamMode .. g_CamHeight
extern OBJECT *g_Objects;                                    // 0x715900
extern int g_GameType;                                       // 0x9f21a4
extern VIEWSTATE g_View;                                     // 0x96b618 (waypoint.cpp)
extern VIEWSTATE g_View2;                                    // 0x96c230 (waypoint.cpp)

// A message to send (client.h).
struct MSGBUF {
    char data[0x400];
    int len;                                    // +0x400
};

extern MSGBUF g_Msg;                                         // 0x71e0b8

int g_FlashFrame;                                            // 0x96c28c, the frame of the flashes of the weapon
// The player and his weapons. The other files use its fields (they had
// globals of their own: g_Player, g_Ammo, g_SlotAmmo...).
PLAYERSTATE g_PlayerState;                                   // 0x96c290

WEAPON *g_SavedWeapon;                                       // 0x96b674
WEAPON g_SavedWeapons[250];                                  // 0x965858
WEAPONSAVE g_WeaponSaves[250];                               // 0x96b678

// player_initplayer (0x4884f0) and the functions that it calls.
extern "C" {
void SetNames(char *dst, char *names);                       // 0x4da470 (menus.cpp)
WEAPON *PlayerWeapons(OBJECT *obj);                          // 0x4b1380 (srvplayer.cpp)
void Error(char *message);                                   // 0x4c5ee0
void ClearWeapons(WEAPON *slots, OBJECT *owner);             // 0x4c9030 (weapon.cpp)
void LoadWeaponSlots(WEAPON *slots, OBJECT *owner, WPNSLOT *list); // 0x4c9160 (weapon.cpp)
void SlotsAmmo(WEAPON *slots, int *ammo, int a);             // 0x4c94b0 (weapon.cpp)
void ReloadWeapons(int *unused, WEAPON *slots, OBJECT *obj); // 0x4cd120 (weapon.cpp)
DFINT FindSoundSet(char *name, void *sets);                    // 0x562a40
void LoadModelList(MODEL **list);                            // 0x5382e0, an empty function (folded)
}
extern char g_PlayerName[];                                  // 0x9f1f28
extern int g_Player9f1f38;                                   // 0x9f1f38
extern unsigned char g_9f2150;                               // 0x9f2150 (links.cpp; read as an int here)
extern int g_9f2168;                                         // 0x9f2168 (not defined yet)
extern int g_IsHost;                                         // 0x9f2190
extern char g_9f2f0d;                                        // 0x9f2f0d (gameloop.cpp)
extern char g_9f2f11[];                                      // 0x9f2f11 (not defined yet)
extern char g_SoundBank[];                                   // 0x9fb900
extern "C" int g_NetPlayerId;                                // 0x65dcb0 (netapi.cpp)
extern "C" struct MAPHEADER g_MapHeader;                     // 0x715698 (items.cpp)
#define g_Unknown715720 (*(int *)((char *)&g_MapHeader + 0x88)) // 0x715720
#define g_7158d4 (*(float *)((char *)&g_MapHeader + 0x23c))  // 0x7158d4
#define PLAYERSTATE_INT(off) (*(int *)((char *)&g_PlayerState + (off)))

// The weapon in the hands of an object.
#define CURWEAPON(obj) FIELD(obj, 0xdc, WEAPON *)

// 0x4884f0: the start of the player ("player_initplayer"): his state, the
// views of the scopes, the zoom of the command map from the map, his object
// (the object of the network id of the player; if there is none, the
// state of the objects goes into locals for the debugger and the function
// stops), his name, his weapons (those of the server, or the saved ones),
// and the models of the weapons of the slots.
// near: two registers swap in the copy of the saved weapons (ecx and edx:
// retail loads the right side of the two stores first). Tried: the
// FIELD forms, (weapons + i)->owner, a local for the player in the loop.
int StartPlayer(void)
{
    char name[12];
    char *p;
    MODEL *models[64];
    int flags[256];
    int ids[256];
    float zoom;
    int i;
    int n;
    WEAPONDEF *def;
    int id;

    zoom = 1.0f - g_7158d4;
    memset(&g_PlayerState, 0, 0xe48);
    g_View.VIEWSTATE::VIEWSTATE();
    g_View2.VIEWSTATE::VIEWSTATE();
    if (zoom < 0.0625f)
        zoom = 0.0625f;
    else if (zoom > 1.0f)
        zoom = 1.0f;
    g_PlayerState.cmapzoom = PLAYERSTATE_INT(0x170) = (int)(zoom * 65536.0f);
    PLAYERSTATE_INT(0x174) = 0;
    g_PlayerState.cmapperm = 0;
    g_PlayerState.unknown184 = 0;
    PLAYERSTATE_INT(0x1a4) = FindSoundSet("LPLOCKONME", g_SoundBank);
    g_SightZoom = 1;
    if (g_Unknown715720 & 0x400000)
        g_PlayerState.unknown22c = 1;
    id = g_NetPlayerId;
    for (i = 0; i < 256; i++)
        if ((g_Objects[i].flags & 1) && FIELD(&g_Objects[i], 0x48, int) == id)
            break;
    if (i >= 256) {
        strcpy(name, "********");
        p = name;
        strcpy(p, "********");
        for (i = 0; i < 256; i++) {
            flags[i] = g_Objects[i].flags;
            ids[i] = FIELD(&g_Objects[i], 0x48, int);
        }
#ifdef DFSRC_NOASM
        DFSRC_INT3();
#else
        __asm int 3;
#endif
        return 0;
    }
    g_PlayerState.player = &g_Objects[i];
    g_PlayerState.unknown14c = 0x4b;
    FIELD(g_PlayerState.player, 0x244, int) = *(int *)&g_9f2150;
    strcpy((char *)g_PlayerState.player + 0xc8, g_PlayerName);
    FIELD(g_PlayerState.player, 0x16c, int) = g_Player9f1f38;
    SetNames(g_96c774, g_9f2f11);
    FIELD(g_PlayerState.player, 0x3c, int) = 0;
    FIELD(g_PlayerState.player, 0x40, int) = 0;
    FIELD(g_PlayerState.player, 0x44, int) = 0xb333;
    if (!g_IsHost || (g_PlayerState.weapons = PlayerWeapons(g_PlayerState.player)) == 0) {
        g_PlayerState.weapons = g_SavedWeapons;
        Error("player_initPlayer: not using net weapon slots");
    }
    g_PlayerState.save = g_WeaponSaves;
    if (g_9f2f0d == 1) {
        if (g_PlayerState.weapons != g_SavedWeapons) {
            memcpy(g_PlayerState.weapons, g_SavedWeapons, sizeof(g_SavedWeapons));
            CURWEAPON(g_PlayerState.player) = g_SavedWeapon;
            for (i = 0; i < 250; i++)
                g_PlayerState.weapons[i].owner = g_PlayerState.player;
        }
    } else {
        ClearWeapons(g_PlayerState.weapons, g_PlayerState.player);
        LoadWeaponSlots(g_PlayerState.weapons, g_PlayerState.player, (WPNSLOT *)g_96c774);
        SlotsAmmo(g_PlayerState.weapons, g_PlayerState.ammo, FIELD(g_PlayerState.player, 0x244, int));
        ReloadWeapons(g_PlayerState.slotammo, g_PlayerState.weapons, g_PlayerState.player);
        SelectWeaponId(g_PlayerState.unknown14c);
        SelectSlotWeapon(g_PlayerState.unknown14c, 0);
        g_TargetKind = g_9f2168;
        Error("player_initplayer: loading all weapons for dev");
    }
    g_PlayerState.player->flags &= ~2;
    n = 0;
    for (i = 0; i < 60; i++) {
        if (((WPNSLOT *)g_96c774)[i].used && (def = ((WPNSLOT *)g_96c774)[i].def) != 0) {
            if (def->fpmodel)
                models[n++] = def->fpmodel;
            if (def->model)
                models[n++] = def->model;
        }
    }
    models[n] = 0;
    LoadModelList(models);
    return 1;
}

// 0x488920: can obj fire its weapon? (the player: a weapon with a
// first-person model and its ammunition, not in a vehicle that the flag
// 0x7f2dd0 blocks; another object: not in a vehicle)
// Retail jumps from the test of the vehicle of another object to the last
// return 0: a goto to it gives the same code.
int PlayerCanFire(OBJECT *obj)
{
    WEAPON *w;
    WEAPONDEF *def;

    if (obj) {
        if (obj->flags & 4)
            return 0;
        w = CURWEAPON(obj);
        if (obj != g_PlayerState.player) {
            if (obj->attached)
                goto no;
            if (w && (def = w->def) != 0 && (def->flags & 0x10) && !AmmoCount(def->ammoclass, obj))
                return 0;
        } else {
            def = w ? w->def : 0;
            if (!def)
                return 0;
            if ((def->flags & 0x10) && !AmmoCount(def->ammoclass, obj))
                return 0;
            if (!w->def->fpmodel)
                return 0;
            if (obj->attached && (obj->attached->def->flags & 0x20) && g_CamMode)
no:             return 0;
        }
    }
    return 1;
}

// 0x488a10: the first-person model of the weapon of the player (with the
// flag 0x80 of the weapon or the option 0x9f212c), in its place in the
// view (zoom: the scale of the view): its animation, or the matrix of the
// weapon for all its parts, the two flashes (parts 1 and 2: the frames
// of the flags 0x800 and 0x1000 of the player, else hidden), and the
// model at WEAPONDEF+0xc4.
// Retail loads WEAPONDEF+0xd0 again for the bones: the volatile read.
void DrawWeaponView(float zoom)
{
    WEAPON *w;
    GMODEL *gm;
    GMODEL *g2;
    int i;
    FMATRIX fm[48];
    FMATRIX bones[64];

    w = CURWEAPON(g_PlayerState.player);
    if (!w || !w->def || !w->def->fpmodel)
        return;
    ResetWeaponSway();
    if (!(w->def->flags & 0x80) && !(g_9f212c & 1))
        return;
    SetFloat64b4f0(0.05f);
    SetViewportNear(g_CamX0, g_CamY0, g_CamX1 - g_CamX0 + 1, g_CamY1 - g_CamY0 + 1);
    SetViewMatrixAt(&g_ViewFMatrix, w->def->unknownbc, 1.0f, zoom);
    ObjectLight(g_PlayerState.player);
    g_be8b80 = g_PlayerState.player->side;
    SetObjectLights(g_PlayerState.player);
    gm = FIELD(w->def->fpmodel, 0x90, GMODEL *);
    FPlaceMatrix(&fm[0], &g_PlayerState.weaponplace);
    if (!w->def->animobj) {
        if (gm->numparts > 0x30)
            return;
        for (i = 1; i < gm->numparts; i++)
            fm[i] = fm[0];
        if (g_PlayerState.player->flags & 0x800) {
            if (++g_FlashFrame > 2)
                g_FlashFrame = 0;
            g_be8b74 = g_FlashFrame;
        } else
            fm[1].m[15] = 0.0f;
        if (g_PlayerState.player->flags & 0x1000) {
            if (++g_FlashFrame > 2)
                g_FlashFrame = 0;
            g_be8b78 = g_FlashFrame;
        } else
            fm[2].m[15] = 0.0f;
        if (gm->flags & 1)
            DrawModels2(gm, fm);
        else
            DrawModels(gm, fm);
        if (w->def->unknownc4) {
            g2 = FIELD(w->def->unknownc4, 0x90, GMODEL *);
            if (g2->flags & 1)
                DrawModels2(g2, fm);
            else
                DrawModels(g2, fm);
        }
        g_be8b74 = 0;
        g_be8b78 = 0;
    } else {
        BoneMatricesAt(bones, fm, gm, FIELD(w->def, 0xd0, volatile int));
        if (gm->flags & 1)
            DrawModels2(gm, bones);
        else
            DrawModels(gm, bones);
        if (w->def->unknownc4) {
            g2 = FIELD(w->def->unknownc4, 0x90, GMODEL *);
            if (g2->flags & 1)
                DrawModels2(g2, bones);
            else
                DrawModels(g2, bones);
        }
    }
    SetFloat64b4f0(0.2f);
}

// 0x488cc0: the scope of the weapon of the player in or out (the places
// at WEAPONDEF+0x7c and +0x94).
void ToggleScope(void)
{
    WEAPONDEF *def;

    if (g_PlayerState.player && CURWEAPON(g_PlayerState.player)
        && (def = CURWEAPON(g_PlayerState.player)->def) != 0 && (def->flags & 3) && !g_View.moving) {
        if (g_PlayerState.unknown150) {
            if (!g_View.start)
                g_View.Move(0xf, (VECTOR *)((char *)def + 0x94), (PLACE *)((char *)def + 0x7c));
            else
                g_View.Move(1, (VECTOR *)((char *)def + 0x94), (PLACE *)((char *)def + 0x7c));
            g_View.zoom = 0;
            g_PlayerState.unknown150 = 0;
            g_View.start = 1;
            return;
        }
        g_View.zoom = 1;
        def = CURWEAPON(g_PlayerState.player)->def;
        g_View.Move(0xf, (VECTOR *)((char *)def + 0x7c), (PLACE *)((char *)def + 0x94));
        g_View.start = 0;
    }
}

// 0x4889f0: the zoom of the player back to 1.
void ResetZoom(void)
{
    if (!(g_PlayerState.player->flags & 4) && !g_GameStats.winner)
        DrawWeaponView(1.0f);
}

// 0x488d90: the weapon of the player has the mode 1 (WEAPONDEF+0x28 bit
// 0) and it is in use (0x96c3e0).
int WeaponMode1(void)
{
    WEAPONDEF *def;

    def = CURWEAPON(g_PlayerState.player) ? CURWEAPON(g_PlayerState.player)->def : 0;
    if (!def)
        return 0;
    return (def->flags & 1 ? -1 : 0) & g_PlayerState.unknown150;
}

// 0x488dc0: the same for the mode 2 (bit 1).
int WeaponMode2(void)
{
    WEAPONDEF *def;

    def = CURWEAPON(g_PlayerState.player) ? CURWEAPON(g_PlayerState.player)->def : 0;
    if (!def)
        return 0;
    return (def->flags & 2 ? -1 : 0) & g_PlayerState.unknown150;
}

// 0x488df0: the weapon of the player runs the action 4 (reload).
int WeaponReloading(void)
{
    WEAPON *w;

    w = CURWEAPON(g_PlayerState.player);
    if (!(w ? w->def : 0))
        return 0;
    return w->mode == 4;
}

// 0x488e20: the lines of the sight of the weapon of the player
// (WEAPONDEF+0x17c of them, 0x24 bytes each from +0xec: the material, the
// rectangle in the units of the view, a scale by the zoom of the sight
// (+0x1c) or a step down for each clip (+0x20)).
void DrawSightLines(void)
{
    WEAPON *w;
    int n;
    int off;
    char *l;
    int cx;
    int cy;
    int dx;
    int dy;
    int s;
    int v;
    char c;
    int x;
    int y;
    float uv[4];
    float rect[4];

    w = CURWEAPON(g_PlayerState.player);
    n = FIELD(w->def, 0x17c, int);
    Ghw_SetAlphaRef(0x80);
    if (n <= 0)
        return;
    for (off = 0; n; n--, off += 0x24) {
        l = (char *)w->def + 0xec + off;
        if (!FIELD(l, 4, GMaterial *))
            continue;
        Ghw_SelectMaterial(FIELD(l, 4, GMaterial *), 0x700000);
        uv[0] = 0.0f;
        uv[1] = 0.0f;
        uv[2] = 1.0f;
        uv[3] = 1.0f;
        if (FIELD(l, 0x1c, int)) {
            cx = (FIELD(l, 8, int) + FIELD(l, 0x10, int)) >> 1;
            cy = (FIELD(l, 0xc, int) + FIELD(l, 0x14, int)) >> 1;
            dx = FIELD(l, 0x10, int) - FIELD(l, 8, int);
            dy = FIELD(l, 0x14, int) - FIELD(l, 0xc, int);
            x = cx - ((g_SightZoom + 2) * dx >> 3);
            y = cy - ((g_SightZoom + 2) * dy >> 3);
            ViewPoint(&g_Viewport, &x, &y);
            rect[0] = (float)x;
            rect[1] = (float)y;
            x = ((g_SightZoom + 2) * dx >> 3) + cx;
            y = ((g_SightZoom + 2) * dy >> 3) + cy;
            ViewPoint(&g_Viewport, &x, &y);
            rect[2] = (float)x;
            rect[3] = (float)y;
        } else if (FIELD(l, 0x20, int)) {
            dy = 0;
            c = w->clips;
            if (c) {
                if (c == -1) {
                    v = g_96c76c / (CURWEAPON(g_PlayerState.player)->def->clipsize << 16);
                    if (v < 0)
                        v = 0;
                    else if (v > CURWEAPON(g_PlayerState.player)->def->unknown30)
                        v = CURWEAPON(g_PlayerState.player)->def->unknown30;
                    dy = FIELD(l, 0x18, int) * v;
                } else
                    dy = FIELD(l, 0x18, int) * c;
            } else if (!g_9f21e8) {
                v = AmmoBar(0, 12) * 25 / CURWEAPON(g_PlayerState.player)->def->clipsize;
                dy = FIELD(l, 0x18, int) * v;
            }
            x = FIELD(l, 8, int);
            y = FIELD(l, 0xc, int) + dy;
            ViewPoint(&g_Viewport, &x, &y);
            rect[0] = (float)x;
            rect[1] = (float)y;
            x = FIELD(l, 0x10, int);
            y = FIELD(l, 0x14, int) + dy;
            ViewPoint(&g_Viewport, &x, &y);
            rect[2] = (float)x;
            rect[3] = (float)y;
        } else {
            x = FIELD(l, 8, int);
            y = FIELD(l, 0xc, int);
            ViewPoint(&g_Viewport, &x, &y);
            rect[0] = (float)x;
            rect[1] = (float)y;
            x = FIELD(l, 0x10, int);
            y = FIELD(l, 0x14, int);
            ViewPoint(&g_Viewport, &x, &y);
            rect[2] = (float)x;
            rect[3] = (float)y;
        }
        Ghw_SetColor(GColor(0xff808080));
        Ghw_SetZ(0.1f);
        Ghw_DrawRect(uv, rect);
    }
}

// 0x4890c0: the object that the player looks at (not an enemy soldier).
void SetTarget(OBJECT *obj)
{
    if (!obj || !(obj->flags & 1) || obj->side == g_PlayerState.player->side)
        g_PlayerState.unknown240 = (DFINT)obj;
}

// 0x4890f0: in the games of the types 7 and 8, the nearest base of the
// side of the player (the object kinds 0x1002, 0x1004, 0x1007, 0x1006 for
// the sides 1..4) is his target.
void NearestFlagBase(void)
{
    int best;
    int i;
    OBJECT *b;
    int d;
    int dx, dy;

    if ((g_GameType == 7 || g_GameType == 8) && g_PlayerState.unknown23c > 1) {
        best = 0x7fffffff;
        for (i = 0; i < g_PlayerState.unknown23c; i++) {
            b = g_PlayerState.objects[i];
            if (b && b->def
                && (g_PlayerState.player->side != 2 || b->def->kind == 0x1004)
                && (g_PlayerState.player->side != 1 || b->def->kind == 0x1002)
                && (g_PlayerState.player->side != 3 || b->def->kind == 0x1007)
                && (g_PlayerState.player->side != 4 || b->def->kind == 0x1006)) {
                dx = abs(g_PlayerState.player->pos.x - b->pos.x);
                dy = abs(g_PlayerState.player->pos.y - b->pos.y);
                d = Distance(abs(dx), abs(dy), 0);
                if (d < best) {
                    best = d;
                    g_PlayerState.unknown240 = (DFINT)g_PlayerState.objects[i];
                }
            }
        }
    }
}

// 0x489200: in the games of the types 7 and 8, the nearest base of the
// side of the player (the object types 0xffb and 0xffd) is his target.
void NearestBase(void)
{
    int best;
    int i;
    OBJECT *b;
    int d;
    int dx, dy;

    if ((g_GameType == 7 || g_GameType == 8) && g_PlayerState.unknown23c > 1) {
        best = 0x7fffffff;
        for (i = 0; i < g_PlayerState.unknown23c; i++) {
            b = g_PlayerState.objects[i];
            if (b && b->def && !(b->flags & 2)
                && (g_PlayerState.player->side != 2 || b->def->kind == 0xffb)
                && (g_PlayerState.player->side != 1 || b->def->kind == 0xffd)) {
                dx = abs(g_PlayerState.player->pos.x - b->pos.x);
                dy = abs(g_PlayerState.player->pos.y - b->pos.y);
                d = Distance(abs(dx), abs(dy), 0);
                if (d < best) {
                    best = d;
                    g_PlayerState.unknown240 = (DFINT)g_PlayerState.objects[i];
                }
            }
        }
    }
}

// 0x4892f0: the matrix and the place of the weapon of the player in the
// view: the place of the player (with the roll of the sway and twice the
// pitch of the aim), turned by WEAPONDEF+0x70, at the place WEAPONDEF+0x64
// with the recoil, the place of the view of the weapon and the smoothed
// speed of the camera (WEAPONDEF+0x7c when the player is dead or the game
// is over).
// Retail bug: with the flag 0x80000 it copies only 24 bytes of the matrix
// at OBJECT+0x88.
void ResetWeaponSway(void)
{
    OBJECT *pl;
    WEAPON *w;
    PLACE *p;
    int roll;
    int cx;
    int cy;
    int cz;
    VECTOR v;

    pl = g_PlayerState.player;
    w = CURWEAPON(pl);
    if (!w || !w->def)
        return;
    roll = pl->roll;
    pl->roll = (FIELD(pl, 0x84, int) >> 2) + FIELD(pl, 0x198, int);
    pl->pitch += pl->spin * 2;
    if (!(g_PlayerState.player->flags & 0x80000)) {
        if (pl->unknown12c)
            PlaceMatrixEx(&g_PlayerState.weaponmatrix, &pl->place, pl->unknown12c);
        else if (pl->def && pl->def->unknown184)
            PlaceMatrixEx(&g_PlayerState.weaponmatrix, &pl->place, pl->def->unknown184);
        else
            PlaceMatrix(&g_PlayerState.weaponmatrix, &pl->place);
    } else
#ifdef DFSRC_MODERN
        // the whole matrix (retail copies the 24 bytes of a PLACE:
        // RETAIL_BUGS.md)
        memcpy(&g_PlayerState.weaponmatrix, &FIELD(pl, 0x88, char), sizeof(g_PlayerState.weaponmatrix));
#else
        *(PLACE *)&g_PlayerState.weaponmatrix = FIELD(pl, 0x88, PLACE);
#endif
    pl->roll = roll;
    pl->pitch -= g_PlayerState.player->spin << 1;
    p = &FIELD(w->def, 0x64, PLACE);
    RotateMatrix(&g_PlayerState.weaponmatrix, p->angle.x, p->angle.y, p->angle.z);
    v.x = (p->pos.x << 8) + g_PlayerState.recoil.x;
    v.y = (p->pos.y << 8) + g_PlayerState.recoil.y;
    v.z = (p->pos.z << 8) + g_PlayerState.recoil.z;
    if (!(g_PlayerState.player->flags & 0x2000)
        && !(CURWEAPON(g_PlayerState.player) && CURWEAPON(g_PlayerState.player)->def
             && CURWEAPON(g_PlayerState.player)->mode == 4)) {
        v.x += g_PlayerState.weaponview.x;
        v.y += g_PlayerState.weaponview.y;
        v.z += g_PlayerState.weaponview.z;
    }
    cx = g_CamSpeed.x >> 7;
    cy = g_CamSpeed.y >> 7;
    cz = g_CamSpeed.z >> 7;
    if (cx > 0x400)
        cx = 0x400;
    if (cy > 0x400)
        cy = 0x400;
    if (cz > 0x1000)
        cz = 0x1000;
    if (cx < -0x400)
        cx = -0x400;
    if (cy < -0x400)
        cy = -0x400;
    if (cz < -0x1000)
        cz = -0x1000;
    v.x += cx;
    v.y += cy;
    v.z += cz;
    if ((g_PlayerState.player->flags & 4) || g_GameStats.winner)
        v = FIELD(w->def, 0x7c, VECTOR);
    TransformPoint(&g_PlayerState.weaponmatrix, &v, &v);
    g_PlayerState.weaponmatrix.m[3] = FIELD(g_PlayerState.player, 0x3c, int) + v.x;
    g_PlayerState.weaponmatrix.m[7] = FIELD(g_PlayerState.player, 0x40, int) + v.y;
    g_PlayerState.weaponmatrix.m[11] = FIELD(g_PlayerState.player, 0x44, int) + v.z;
    MatrixToPlace(&g_PlayerState.weaponplace, &g_PlayerState.weaponmatrix);
}

// The weapon of the player becomes w (and its index, OBJECT+0x178).
inline void SetPlayerWeapon(OBJECT *pl, WEAPON *w)
{
    CURWEAPON(pl) = w;
    g_PlayerState.player->weapondef = WeaponDefIndex(CURWEAPON(g_PlayerState.player)->def);
}

// 0x489570: the player takes the weapon n (slot * 25 + place); without
// it, the first weapon of the slot; else his first weapon. 0 when he has
// none.
int SelectWeaponId(int n)
{
    OBJECT *pl;
    WEAPON *w;
    int slot;
    int idx;
    int i;

    pl = g_PlayerState.player;
    w = g_PlayerState.weapons;
    if (n != -1) {
        slot = n / 25;
        idx = n - slot * 25;
        if (pl && w[slot * 25 + idx].def) {
            SetPlayerWeapon(pl, &w[slot * 25 + idx]);
            return 1;
        }
        for (i = 0; i < 25; i++)
            if (w[slot * 25 + i].def) {
                if (pl)
                    SetPlayerWeapon(pl, &w[slot * 25 + i]);
                return 1;
            }
    }
    for (i = 0; i < 250; i++)
        if (w[i].def) {
            if (pl)
                SetPlayerWeapon(pl, &w[i]);
            return 1;
        }
    return 0;
}

// 0x489680: the player takes the next weapon of the slot of n (slot * 25
// + place) that he can fire; without a weapon in his hands, first the
// weapon n or his first weapon. The dry sound when the slot has none.
// near (455 of 470 bytes): retail keeps the player in ebx and n in its
// stack slot, and does not keep slot * 25: it computes slot * 25 + n
// again at each use (`lea (%esi,%esi,4),%eax; lea (%ecx,%eax,4),%ecx; add
// %ecx,%eax`) and base only before the loop (-4). Wave 6: a dead trace of
// &n (SLOTTRACE) gives retail's n in its slot and the player in ebx (426
// bytes without it). Left: VC6 keeps slot * 25 of the first statement in
// -4 for all uses. Tried, all with that common subexpression: `n -= (n /
// 25) * 25`, `25 * slot`, `slot * 5 * 5`, an unsigned product, the trace
// before the division. `n %= 25` stops it but gives `idiv` where retail
// has `lea; lea; sub`. An inline function that takes &n, and the weapons
// as a table of [10][25], give the 426 bytes again.
void SlotTrace(const void *p);
#define SLOTTRACE(p) { int slottrace = 0; if (slottrace) SlotTrace(p); }
void SelectSlotWeapon(int n, int unused)
{
    WEAPON *w;
    WEAPONDEF *def;
    WEAPON *nw;
    int slot;
    int i;
    int base;
    int r;

    if (g_PlayerState.player->attach)
        return;
    slot = n / 25;
    n -= slot * 25;
    SLOTTRACE(&n);
    g_FireReadyFrame = 0;
    w = CURWEAPON(g_PlayerState.player);
    if (w && w->def && w->mode == 4 && w->def->slot == slot)
        return;
    if (!w || !w->def) {
        if (!SelectWeaponId(slot * 25 + n) && !SelectWeaponId(-1))
            return;
    }
    w = CURWEAPON(g_PlayerState.player);
    def = w->def;
    if (!g_PlayerState.player || !g_PlayerState.player->info)
        return;
    g_View.weapon = (def->flags & 3) ? w : 0;
    if (g_PlayerState.player->flags & 6)
        return;
    if (slot == def->slot) {
        i = def->index;
        n = i;
    } else {
        nw = &g_PlayerState.weapons[slot * 25 + n];
        if (nw->def && (FIELD(nw->def, 0x288, int) == 1 || FIELD(nw->def, 0x288, int) == 2
                        || AmmoCount(nw->def->ammoclass, g_PlayerState.player))) {
            g_PlayerState.unknown14c = slot * 25 + n;
            SelectWeapon(nw);
            return;
        }
        i = 0;
        n = 0;
    }
    base = slot * 25;
    do {
        i = (i + 1) % 25;
        nw = &g_PlayerState.weapons[base + i];
        if (nw->def) {
            r = WeaponAmmo(nw, g_PlayerState.player, 0, 0);
            if (FIELD(nw->def, 0x288, int) == 1 || FIELD(nw->def, 0x288, int) == 2 || r) {
                g_PlayerState.unknown14c = base + i;
                SelectWeapon(nw);
                return;
            }
        }
    } while (i != n);
    PlayMenuSound(g_Snd_DRY_CLAYSATCH);
}

// 0x489860: a new random direction of the sway of the aim.
void NewSway(void)
{
    int c;
    int s;
    int a;

    a = RandomB() << 16;
    SinCos2(a, &c, &s);
    g_PlayerState.swayx = c * 8;
    g_PlayerState.swayy = s * 8;
}

// 0x4898b0: the flashes of a hit on the player.
void PlayerHitFlash(OBJECT *obj, VECTOR *pos)
{
    char *e;

    FIELD(&g_PlayerState, 0x194, int) += 0x78;
    if (FIELD(&g_PlayerState, 0x194, int) > 0xff)
        FIELD(&g_PlayerState, 0x194, int) = 0xff;
    FIELD(&g_PlayerState, 0x190, int) += 10;
    if (FIELD(&g_PlayerState, 0x190, int) > 0xff)
        FIELD(&g_PlayerState, 0x190, int) = 0xff;
    if (obj == g_PlayerState.player)
        AddHudHit(obj, pos, 0xff);
    else
        AddHudHit(obj, pos, 0);
    e = (char *)GRMINST::all + (FIELD(g_PlayerState.player, 0x15c, unsigned short) & 0x7fff) * 100;
    FIELD(e, 0x2c, int) = 6;
    FIELD(e, 0x30, int) = 10;
}

// 0x489940: obj throws its weapon (the next one of the player, if he
// changes) one unit in front of it; a weapon with the flag 0x40 cannot be
// thrown. The player leaves the vehicle that he controls.
// near: retail loads the item id of def after the stack fix of the call
// of WeaponDefIndex (scheduling). Tried: SendShot with short a and b (3
// bytes more), w->def->itemid, (unsigned)def->itemid, a cast of SendShot.
// A volatile read of itemid gives the order, but loads it into ecx.
int DropWeapon(OBJECT *obj)
{
    WEAPON *w;
    WEAPONDEF *def;
    int x;
    int y;
    int z;
    int f;
    int c;
    int s;

    w = CURWEAPON(obj);
    def = w ? w->def : 0;
    if (!def)
        return 0;
    if (g_PlayerState.player->attached && g_PlayerState.player->attached->unknown134 == (int)g_PlayerState.player)
        SendControl(g_PlayerState.player, g_PlayerState.player->attached, 2);
    if (g_PlayerState.next)
        w = g_PlayerState.next;
    def = w->def;
    if (def->flags & 0x40)
        return 0;
    SinCos2(obj->yaw, &s, &c);
    x = obj->pos.x + FixedMul22(0x10000, c);
    y = obj->pos.y + FixedMul22(0x10000, s);
    z = obj->pos.z;
    f = ((unsigned int)obj->flags & 0x10 | 0x20) >> 4;
    SendShot(obj, def->itemid, WeaponDefIndex(def), 0, 0, 0, 0, 0, 0, x, y, z,
             obj->yaw, obj->pitch, f);
    return 1;
}

// 0x489a30
int PlayerUse(OBJECT *obj, int arg)
{
    if (!obj)
        return 0;
    if (!ClientIdle())
        return 0;
    return ((DROPWEAPON2)DropWeapon)(obj, arg);
}

// 0x489a60: the player picks up the weapon item: the server is told.
int PickupWeapon(OBJECT *obj, OBJECT *item)
{
    WEAPON *w;

    if (obj == g_PlayerState.player && obj && item && !(obj->flags & 4) && !FIELD(item, 0x125, char)) {
        w = GiveWeapon(g_PlayerState.weapons, g_PlayerState.player, (char *)item);
        if (w) {
            g_Msg.len = BuildInt2((int *)g_Msg.data, sizeof(g_Msg.data), (unsigned int)((char *)item - (char *)g_Objects) / sizeof(OBJECT), -1);
            NetSend(0x19, 1, -1, g_Msg.data, g_Msg.len);
            SelectWeapon(w);
            return 1;
        }
    }
    return 0;
}

// A key command of the table of pilot.cpp (100 bytes).
struct KEYCMDDEF {
    char unknown00[0x16];
    short key;                                  // +0x16
    short joy;                                  // +0x18, the bits of the buttons
    char unknown1a[0x64 - 0x1a];
};

extern int g_ShowMap;                                        // 0x9f36bc
// pilot.h has the C linkage and the type KEYCMD; this file uses only the
// fields above.
extern "C" KEYCMDDEF g_KeyCmdDefs[768];                      // 0x627bf0 (pilot.cpp)
extern int g_NumActiveCmds;                                  // 0x879bb8 (pilot.cpp)
extern int g_ActiveCmds[];                                   // 0x878c14 (overlay.cpp)
// The state of the keys: a field of g_Keys (keyboard.c, nlib.h).
struct KEYSTATE;
extern "C" KEYSTATE g_Keys;                                  // 0xf64ec0
#define g_KeyDown ((char *)&g_Keys + 0x0c)                   // 0xf64ecc
extern "C" struct MOUSESTATE g_Mouse;                        // 0xf655e0 (nlib.h)
#define g_JoyButtons (*(unsigned int *)((char *)&g_Mouse + 8)) // 0xf655e8, g_Mouse.buttons
extern int g_Frame;                                          // 0x9f374c
OBJECT *g_LastCamera;                                        // 0x96d0d8 (waypoint.cpp)

// 0x489b00: an event of the input: the command map takes the mouse; the
// event 8 notes the frame when the weapon in the hands (of the mode 3) is
// ready; then the commands whose key or button is down (or that have none)
// get the event, until one takes it.
void PlayerKeyEvent(int event, int arg)
{
    int i;
    int cmd;
    KEYCMDDEF *k;

    if (g_ShowMap) {
        switch (event) {
        case 1:
        case 2:
            MenuMouse(event, arg);
            return;
        case 8:
        case 32:
            return;
        }
    }
    if (menus_Loaded())
        return;
    if (event == 8) {
        if (!g_PlayerState.unknown220) {
            WEAPON *w = FIELD(g_PlayerState.player, 0xdc, WEAPON *);

            if (w && w->def) {
                if (FIELD(w->def, 0x288, int) == 3 && IsReady(w)
                    && HasRounds(FIELD(g_PlayerState.player, 0xdc, WEAPON *), g_PlayerState.player))
                    g_FireReadyFrame = g_Frame;
                else
                    g_FireReadyFrame = 0;
            }
        }
    } else if (event == 1)
        return;
    for (i = 0; i < g_NumActiveCmds; i++) {
        cmd = g_ActiveCmds[i];
        k = &g_KeyCmdDefs[cmd];
        if (k->key && g_KeyDown[k->key] && CommandEvent(event, cmd, 0, 0, 0, 0, 0))
            return;
        if (k->joy && (g_JoyButtons & k->joy) && CommandEvent(event, cmd, 0, 0, 0, 0, 0))
            return;
        if (!g_KeyCmdDefs[cmd].key && !g_KeyCmdDefs[cmd].joy && CommandEvent(event, cmd, 0, 0, 0, 0, 0))
            return;
    }
}

extern "C" {
void UseVehicle(OBJECT *obj);                                // 0x430540 (control.cpp)
void PlayerAmmoPowerup(OBJECT *obj);                         // 0x488150 (waypoint.cpp)
void key_ScrollLockOff(int unused);                          // 0x56a3e0 (nlib.h)
void SetHudItems(int bit);                                   // 0x50ae50 (hud.h)
void Unknown4bc790(void);                                    // 0x4bc790 (gameloop.cpp)
char *MenuText(char *section, char *key);                    // 0x4b4e50 (gameloop.cpp)
char *ExpandText(char *fmt, char *a, char *b, char *c);      // 0x469890 (startup.h)
void Report(char *text, int color, int time);                // 0x462eb0 (pilot.h)
void SetStrikesLeft(int unused, int n);                      // 0x4ab690 (server.h)
int Fire(WEAPON *w);                                         // 0x4c8e30 (weapon.cpp)
int FireAt(WEAPON *w, int what, int arg);                    // 0x4c8e50 (weapon.cpp)
int GetSlotAmmo(int slot, OBJECT *obj);                      // 0x4cd3b0 (weapon.cpp)
void Reload(WEAPON *w);                                      // 0x4c8f30 (weapon.cpp)
int BuildShort(char *buf, int size, int what);               // 0x423170 (clientmsg.cpp)
int IsThirdPerson(void);                                     // 0x52ce00 (render.h)
void CycleWeapon(int dir);                                   // 0x4880b0 (waypoint.cpp)
void ChangeRange(int delta);                                 // 0x487570 (waypoint.cpp)
extern "C++" void AttackPendingRoom(void);                                // 0x40ebc0 (aitask.cpp)
OBJECT *CarriedObject(OBJECT *obj);                          // 0x47c8b0 (bms.cpp)
void QueueCommand(int cmd, int target, int a, int b, int c); // 0x45f8c0 (pilot.h)
void QueueCommand2(int cmd, int target, int a, int b, int c); // 0x45f9c0 (pilot.h)
int TroopCommand(int cmd, int a, int b, int c, int d);
}
extern "C++" int AboveGround(OBJECT *obj);                   // 0x44b900 (flares.cpp)
extern int g_Unknown9f211c;                                  // 0x9f211c, the crosshairs
extern int g_Unknown9f2124;                                  // 0x9f2124, the HUD detail
extern int g_9f20e8;                                         // 0x9f20e8, the scale of the scope
extern int g_DebugFlags;                                     // 0x9f3718
extern DFINT g_Snd_NV_ON;                                      // 0xa02028 (dbf.cpp)
extern DFINT g_Snd_NV_OFF;                                     // 0xa0202c (dbf.cpp)
extern DFINT g_Snd_GF_SCOPE;                                   // 0xa02020 (dbf.cpp)
struct SCRIPTSTATE;
extern "C++" SCRIPTSTATE g_ScriptState;
#define g_9d9cc4 ((int *)((char *)&g_ScriptState + 0x1804)) // g_ScriptState+0x1804; 0x9d9cc4
#define g_9d9cec ((int *)((char *)&g_ScriptState + 0x182c)) // g_ScriptState+0x182c; 0x9d9cec

// The model instance of the player looks at nothing and plays the
// animation 4 (the fire of the weapon).
#define PLAYERLOOK() { \
    { \
        GRMINST *gi_ = &GRMINST::all[FIELD(g_PlayerState.player, 0x15c, unsigned short) & 0x7fff]; \
        FIELD(gi_, 0x2c, int) = 4; \
        FIELD(gi_, 0x30, int) = 15; \
    } \
    { \
        GRMINST *gi_ = &GRMINST::all[FIELD(g_PlayerState.player, 0x15c, unsigned short) & 0x7fff]; \
        FIELD(gi_, 0x48, int) = 0; \
        FIELD(gi_, 0x4c, int) = 0; \
        FIELD(gi_, 0x50, int) = 15; \
    } \
}

// The zoom of the scope of the weapon w of the player by step (2..the
// maximum of the weapon, WEAPONDEF+0x34).
#define SCOPEZOOM(step) { \
    w = CURWEAPON(g_PlayerState.player); \
    if (!IsThirdPerson() || !w || !w->def) \
        break; \
    z = w->unknown10 + (step); \
    if (z < 2) \
        z = 2; \
    else if (z > w->def->unknown34) \
        z = w->def->unknown34; \
    if (w->unknown10 != z) \
        PlayMenuSound(g_Snd_GF_SCOPE); \
    w->unknown10 = z; \
}

// near: 40 different blocks (58 before wave 4). Wave 4 found: the cases
// are in the order of retail's bodies (read from the three jump tables;
// this order is not the order of the command numbers); the result is a
// local that is 1 (retail keeps it in ebx from the start and uses ebx
// for each constant 1: `xor %ebx,%eax`, `push %ebx`); the cases end with
// `break` and the default returns 0; the cases 59, 51 and 149 are
// written after retail; PLAYERLOOK makes the pointer to the instance two
// times. What stays: with `break`, VC6 merges equal ends of cases
// (UseVehicle and key_ScrollLockOff of the cases 152, 156, 157; the
// messages of the cases 170, 171, 173) that retail has one time for
// each case. With `return taken` in each case VC6 puts the constant 1
// in each return and ebx is not used. A `return taken` in the macro
// SCOPEZOOM only puts the local in a stack slot. Also open: the case 170
// (retail `and %dl,%al; neg; sbb` for the choice of the message), one
// `jl` that is `jle` in ours.
// 0x489cc0: a command of a soldier (the input mode "troop", pilot.cpp):
// the scope, the HUD, the zoom and the range of the sight, the fire and
// the reload, the use of a vehicle, the change of the weapon and the
// grenades; some debug commands. 1: the command is taken.
int TroopCommand(int cmd, int a, int b, int c, int d)
{
    WEAPON *w;
    int z;
    int n;
    int m;
    float f;
    short what;
    int taken = 1;
    char buf[120];
    switch (cmd) {
    case 6:
        ToggleScope();
        break;
    case 14:
        g_Unknown9f211c ^= 1;
        break;
    case 17:
        g_9f212c = g_9f212c + 1 & 3;
        break;
    case 59:
        if (!a) {
            a = g_9f20e8;
            if (!d)
                a += 16;
            else
                a -= 16;
        }
        g_9f20e8 = a;
        if (a >= 0x200)
            g_9f20e8 = a = 0x1ff;
        else if (a <= 0x80)
            g_9f20e8 = a = 0x80;
        sprintf(buf, "%i", a);
        Report(ExpandText(MenuText("Misc", "STRMISC_SCOPESCALE"), buf, 0, 0), -1, 0x3a2);
        break;
    case 27:
        g_Unknown9f2124++;
        if (g_Unknown9f2124 > 3)
            g_Unknown9f2124 = 0;
        SetHudItems(g_Unknown9f2124);
        break;
    case 35:
        if (!g_FireReadyFrame)
            g_PlayerState.unknown221 = !g_PlayerState.unknown221;
        break;
    case 38:
        Unknown4bc790();
        break;
    case 51:
        if (g_PlayerState.unknown22c) {
            g_PlayerState.unknown22c = 0;
            PlayMenuSound(g_Snd_NV_OFF);
        } else {
            g_PlayerState.unknown22c = 1;
            PlayMenuSound(g_Snd_NV_ON);
        }
        break;
    case 62:
        g_PlayerState.unknown22c = 2;
        break;
    case 120:
        PlayerAmmoPowerup(g_PlayerState.player);
        break;
    case 121:
        g_DebugFlags ^= 0x100;
        PlayerAmmoPowerup(g_PlayerState.player);
        if (g_DebugFlags & 0x100)
            Report(MenuText("Misc", "STRMISC_INFAMMO"), -1, 0x3a2);
        break;
    case 122:
        g_PlayerState.player->health = 0x4000;
        break;
    case 125:
        FIELD(g_PlayerState.player, 0xe4, short) = 0x2000;
        break;
    case 123:
        g_DebugFlags ^= 0x800;
        break;
    case 124:
        SetStrikesLeft(1, 8);
        break;
    case 149:
        if (g_PlayerState.unknown220)
            break;
        w = CURWEAPON(g_PlayerState.player);
        if (w && w->def && (n = w->def->slot) < 10) {
            g_9d9cc4[n] = 1;
            if (g_9d9cec[n])
                break;
        }
        if (!Fire(CURWEAPON(g_PlayerState.player)))
            break;
        if (!FIELD(g_PlayerState.player, 0x15c, unsigned short))
            break;
        PLAYERLOOK();
        break;
    case 150:
        if (g_PlayerState.unknown220)
            break;
        if (!g_FireReadyFrame || !CURWEAPON(g_PlayerState.player)
            || FIELD(CURWEAPON(g_PlayerState.player)->def, 0x288, int) != 3)
            return 0;
        f = (g_Frame - g_FireReadyFrame) * 0.010752688f;
        g_FireReadyFrame = 0;
        if (f > 1.0f)
            f = 1.0f;
        else if (f < 0.1f)
            f = 0.1f;
        if (!FireAt(CURWEAPON(g_PlayerState.player), 0x96, (int)(f * 255.0f)))
            break;
        if (!FIELD(g_PlayerState.player, 0x15c, unsigned short))
            break;
        PLAYERLOOK();
        break;
    case 151:
        if (!(g_DebugFlags & 0x20)) {
            if (g_PlayerState.player->attach) {
                UseVehicle(g_PlayerState.player);
                key_ScrollLockOff(0);
                break;
            }
            g_872360 |= 4;
        }
        key_ScrollLockOff(0);
        break;
    case 152:
        if (g_DebugFlags & 0x20)
            break;
        {
            OBJECT *o = CarriedObject(g_PlayerState.player);

            if (o && !AboveGround(o))
                SendControl(g_PlayerState.player, o, 0);
        }
        if (g_PlayerState.player->attach && !c) {
            UseVehicle(g_PlayerState.player);
            key_ScrollLockOff(0);
            break;
        }
        g_872360 |= 2;
        if (!c)
            key_ScrollLockOff(0);
        break;
    case 153:
        g_872360 |= 0x1000;
        break;
    case 154:
        if (!(g_DebugFlags & 0x20))
            g_872360 |= 0x40;
        break;
    case 155:
        if (!(g_DebugFlags & 0x20))
            g_872360 |= 0x20;
        break;
    case 156:
        if (!(g_DebugFlags & 0x20)) {
            if (g_PlayerState.player->attach) {
                UseVehicle(g_PlayerState.player);
                key_ScrollLockOff(0);
                break;
            }
            g_872360 |= 8;
        }
        key_ScrollLockOff(0);
        break;
    case 147:
        g_872360 |= 0x4000;
        break;
    case 148:
        g_872360 |= 0x2000;
        break;
    case 157:
        if (!(g_DebugFlags & 0x20)) {
            if (g_PlayerState.player->attach) {
                UseVehicle(g_PlayerState.player);
                key_ScrollLockOff(0);
                break;
            }
            g_872360 |= 0x10;
        }
        key_ScrollLockOff(0);
        break;
    case 176:
        key_ScrollLockOff(0);
        if (!g_PlayerState.unknown220)
            UseVehicle(g_PlayerState.player);
        break;
    case 168:
        g_872360 |= 1;
        break;
    case 170:
        if (g_PlayerState.player->attached && (g_PlayerState.player->attached->def->flags & 0x20))
            break;
        what = (FIELD(g_PlayerState.player, 0x100, int) & 0x40 ? 3 : 0) + 0xaa;
        g_Msg.len = BuildShort(g_Msg.data, 0x400, what);
        NetSend(0x1d, 1, -1, g_Msg.data, g_Msg.len);
        break;
    case 171:
        if (g_PlayerState.player->attached && (g_PlayerState.player->attached->def->flags & 0x20))
            break;
        what = (FIELD(g_PlayerState.player, 0x100, int) & 0x20 ? 2 : 0) + 0xab;
        g_Msg.len = BuildShort(g_Msg.data, 0x400, what);
        NetSend(0x1d, 1, -1, g_Msg.data, g_Msg.len);
        break;
    case 173:
        if (!g_PlayerState.player->attached || !(g_PlayerState.player->attached->def->flags & 0x20)) {
            g_Msg.len = BuildShort(g_Msg.data, 0x400, 0xad);
            NetSend(0x1d, 1, -1, g_Msg.data, g_Msg.len);
        }
        break;
    case 165:
        g_PlayerState.player->pitch -= a << 16;
        break;
    case 164:
        z = 0x38e38e00;
        if (FIELD(g_PlayerState.player, 0x100, unsigned char) & 0x20)
            z = 0x1c71c700;
        g_PlayerState.player->pitch += a * 0x10000;
        if (g_PlayerState.player->pitch > z)
            g_PlayerState.player->pitch = z;
        if (g_PlayerState.player->pitch < -0x38e38e00)
            g_PlayerState.player->pitch = -0x38e38e00;
        break;
    case 158:
        g_872360 |= 0x100;
        break;
    case 166:
        g_PlayerState.player->yaw -= a << 16;
        break;
    case 159:
        g_872360 |= 0x200;
        break;
    case 167:
        g_PlayerState.player->yaw += a * 0x10000;
        break;
    case 161:
        g_PlayerState.player->pitch = 0;
        break;
    case 160:
    case 162:
    case 172:
        break;
    case 201:
    case 202:
    case 203:
    case 204:
    case 205:
    case 206:
    case 207:
    case 208:
    case 209:
        if (!g_PlayerState.unknown220)
            SelectSlotWeapon((cmd * 5 - 1000) * 5, 1);
        break;
    case 210:
        if (g_PlayerState.unknown220)
            break;
        w = CURWEAPON(g_PlayerState.player);
        if (!w)
            break;
        n = AmmoCount(w->def->ammoclass, g_PlayerState.player);
        m = w->def->ammoslot;
        if (!m)
            m = w->rounds;
        else
            m = GetSlotAmmo(m, g_PlayerState.player);
        if (m == w->def->unknown0c || !n)
            break;
        Reload(w);
        break;
    case 215:
        g_SightZoom++;
        if (g_SightZoom > 2)
            g_SightZoom = 0;
        break;
    case 425:
        QueueCommand(0x98, 0, 0, 0, 1);
        break;
    case 219:
        w = CURWEAPON(g_PlayerState.player);
        if (w && w->def) {
            if (w->mode == 4) {
                QueueCommand2(cmd, g_Frame, a, b, c);
                break;
            }
            if (g_PlayerState.grenades && !g_PlayerState.grenades2 && !g_PlayerState.player->attach
                && g_PlayerState.grenades != w) {
                g_PlayerState.grenades2 = (DFINT)w;
                if (!g_PlayerState.grenades || !g_PlayerState.grenades->def) {
                    PlayMenuSound(g_Snd_DRY_CLAYSATCH);
                    g_PlayerState.grenades2 = 0;
                    break;
                }
                g_PlayerState.unknown14c = g_PlayerState.grenades->def->slot * 25
                    + FIELD(g_PlayerState.grenades->def, 4, int);
                SelectWeapon(g_PlayerState.grenades);
                g_PlayerState.unknown221 = 0;
                break;
            }
        }
        break;
    case 220:
        w = CURWEAPON(g_PlayerState.player);
        if (w && w->def) {
            if (w->mode == 4) {
                QueueCommand2(cmd, g_Frame, a, b, c);
                break;
            }
            if (g_PlayerState.grenades2 && !g_PlayerState.player->attach) {
                w = (WEAPON *)g_PlayerState.grenades2;
                if (!w || !w->def) {
                    // A retail bug: it reads the definition that is 0.
                    PlayMenuSound(g_Snd_DRY_CLAYSATCH);
#ifndef DFSRC_MODERN
                    SelectSlotWeapon(w->def->slot, 1);  // no weapon in the modern build
#endif
                } else {
                    g_PlayerState.unknown14c = w->def->slot * 25 + FIELD(w->def, 4, int);
                    SelectWeapon(w);
                }
                g_PlayerState.grenades2 = 0;
                g_PlayerState.unknown221 = 0;
                break;
            }
        }
        break;
    case 218:
        AttackPendingRoom();
        break;
    case 211:
        if (g_PlayerState.unknown220)
            break;
        w = CURWEAPON(g_PlayerState.player);
        if (!w || !w->def || !w->def->unknown30 || !IsThirdPerson()) {
            if (!d)
                CycleWeapon(1);
            else
                CycleWeapon(-1);
            break;
        }
        if (!d)
            SCOPEZOOM(-2)
        else
            SCOPEZOOM(2)
        break;
    case 212:
        if (!d)
            ChangeRange(1);
        else
            ChangeRange(-1);
        break;
    case 214:
        if (!d)
            SCOPEZOOM(2)
        else
            SCOPEZOOM(-2)
        break;
    default:
        return 0;
    }
    return taken;
}

// 0x48ad00: the keys of a soldier (the input mode "troop", pilot.cpp):
// the four directions (0x872360 bits 0x2, 0x4, 0x8, 0x10) give the move
// (OBJECT+0x100: 0..7, and the speed 1 or 2 with the bit 0x1 at bit 19);
// a move takes the scope of a weapon of the mode 1 down, no move brings it
// up again; then the flags of the other keys.
// near: block order (retail puts the block without a move before the
// switch, and the cases 3, 12, 15 and 1, 13 jump into it). Tried: the test
// written the other way (!dir && !(g_872360 & 1)) with the block first;
// a goto to the block from the cases 3, 12, 15. No change. Wave 6: the
// two zero values set before the test and no else (708 bytes, but VC6
// then sets them before the tests and keeps 0x872360 in edx; retail has
// it in ecx, which becomes the speed, and has `xor %eax,%eax` for the
// move at the start of the switch: the else block is in the source).
void TroopKeys(void)
{
    int dir;
    int speed;
    int move;
    WEAPONDEF *def;

    if (!g_PlayerState.player)
        return;
    dir = 0;
    if (g_872360 & 2)
        dir = 1;
    if (g_872360 & 4)
        dir |= 2;
    if (g_872360 & 8)
        dir |= 4;
    if (g_872360 & 0x10)
        dir |= 8;
    if (dir)
        g_PlayerState.unknown220 = 0;
    if (g_View.weapon && g_View.weapon->def && (g_View.weapon->def->flags & 1)) {
        if (dir) {
            if (g_View.moving && !g_View.start) {
                def = CURWEAPON(g_PlayerState.player)->def;
                g_View.Move(0xf, (VECTOR *)((char *)def + 0x64), (PLACE *)((char *)def + 0x7c));
                g_View.start = 1;
            }
            if (g_PlayerState.unknown150 && !g_View.moving && !g_View.start) {
                def = CURWEAPON(g_PlayerState.player)->def;
                g_View.Move(0xf, (VECTOR *)((char *)def + 0x94), (PLACE *)((char *)def + 0x7c));
                g_View.start = 1;
            }
        } else if (g_PlayerState.unknown150 && !g_View.moving && g_View.start) {
            g_PlayerState.unknown150 = 0;
            g_View.zoom = 1;
            def = CURWEAPON(g_PlayerState.player)->def;
            g_View.Move(0xf, (VECTOR *)((char *)def + 0x7c), (PLACE *)((char *)def + 0x94));
            g_View.start = 0;
        }
    }
    if (dir || (g_872360 & 1)) {
        speed = (g_872360 & 1) + 1;
        move = 0;
        switch (dir) {
        case 5:
            move = 1;
            break;
        case 4:
        case 7:
            move = 2;
            break;
        case 6:
            move = 3;
            break;
        case 2:
        case 14:
            move = 4;
            break;
        case 10:
            move = 5;
            break;
        case 8:
        case 11:
            move = 6;
            break;
        case 9:
            move = 7;
            break;
        case 1:
        case 13:
            move = 0;
            break;
        case 3:
        case 12:
        case 15:
            speed = 0;
            move = 0;
            break;
        }
    } else {
        speed = 0;
        move = 0;
    }
    FIELD(g_PlayerState.player, 0x100, int) = move;
    FIELD(g_PlayerState.player, 0x100, int) |= speed << 19;
    if (g_PlayerState.flag20)
        FIELD(g_PlayerState.player, 0x100, int) |= 0x20;
    if (g_PlayerState.flag40)
        FIELD(g_PlayerState.player, 0x100, int) |= 0x40;
    if ((g_872360 & 0x1000) && !(FIELD(g_PlayerState.player, 0x100, int) & 0x20))
        FIELD(g_PlayerState.player, 0x100, int) |= 0x10000;
    if (g_872360 & 0x2000)
        FIELD(g_PlayerState.player, 0x100, int) |= 0x20000;
    if (g_872360 & 0x4000)
        FIELD(g_PlayerState.player, 0x100, int) |= 0x40000;
    if (g_872360 & 0x100)
        FIELD(g_PlayerState.player, 0x100, int) |= 0x1000;
    if (g_872360 & 0x200)
        FIELD(g_PlayerState.player, 0x100, int) |= 0x2000;
    if (g_872360 & 0x20)
        FIELD(g_PlayerState.player, 0x100, int) |= 0x4000;
    if (g_872360 & 0x40)
        FIELD(g_PlayerState.player, 0x100, int) |= 0x8000;
}

// 0x48b000: a copy of the weapons of the player and his weapon.
void CopyPlayerWeapons(void)
{
    if (g_PlayerState.weapons != g_SavedWeapons) {
        memcpy(g_SavedWeapons, g_PlayerState.weapons, sizeof(g_SavedWeapons));
        g_SavedWeapon = CURWEAPON(g_PlayerState.player);
    }
}

// 0x48b030: the shown level goes to the level in steps of 10.
void StepLevel(void)
{
    if (g_Level != g_ShownLevel) {
        if (g_Level >= g_ShownLevel + 10)
            g_ShownLevel += 10;
        if (g_Level <= g_ShownLevel - 10)
            g_ShownLevel -= 10;
    }
}

// 0x48b060: the overlay menu (dfvovrly.mnu) on or off.
void ToggleOverlayMenu(void)
{
    if (g_PlayerState.player) {
        if (menus_Loaded()) {
            menus_FreeMenu();
            return;
        }
        menus_LoadMenu("dfvovrly.mnu", Unknown4e9990);
    }
}

// 0x48b090: the weapon of the player down (raise 0) or up again.
// Retail bug: without a weapon it reads WEAPON+0x38 of a null pointer.
void LowerWeapon(int raise)
{
    WEAPON *w;
    PLACE low;

    low.pos.x = -100;
    low.pos.y = -20;
    low.pos.z = -300;
    g_View2.weapon = CURWEAPON(g_PlayerState.player);
    g_View2.start = raise == 0;
    if (raise) {
        w = CURWEAPON(g_PlayerState.player);
        if (!w || !w->def || !(w->def->flags & 0x80))
            g_View2.Move(0x1f, &low.pos, (PLACE *)((char *)w->def + 0x7c));
        else
            g_View2.Move(1, &low.pos, (PLACE *)((char *)w->def + 0x7c));
    } else
        g_View2.Move(0x1f, (VECTOR *)((char *)CURWEAPON(g_PlayerState.player)->def + 100), &low);
}

// 0x48b140: one step of the move of the view; the place of the view of
// the weapon (0x96c4a4).
void VIEWSTATE::Step(void)
{
    float c;

    if (!weapon) {
        moving = 0;
        return;
    }
    if (!weapon->def) {
        moving = 0;
        return;
    }
    if (step.x == 0.0f && step.y == 0.0f && step.z == 0.0f) {
        moving = 0;
        return;
    }
    target.x -= step.x;
    c = (float)cur.pos.x;
    if (fabs(target.x - c) < fabs(step.x)) {
        step.x = 0.0f;
        target.x = c;
    }
    target.y -= step.y;
    c = (float)cur.pos.y;
    if (fabs(target.y - c) < fabs(step.y)) {
        step.y = 0.0f;
        target.y = c;
    }
    target.z -= step.z;
    c = (float)cur.pos.z;
    if (fabs(target.z - c) < fabs(step.z)) {
        step.z = 0.0f;
        target.z = c;
    }
    g_PlayerState.weaponview.x = (int)((target.x - FIELD(weapon->def, 0x7c, int)) * 256.0f);
    g_PlayerState.weaponview.y = (int)((target.y - FIELD(weapon->def, 0x80, int)) * 256.0f);
    g_PlayerState.weaponview.z = (int)((target.z - FIELD(weapon->def, 0x84, int)) * 256.0f);
}

// 0x48b280: the move of the view from the place from to the position to
// in frames steps.
void VIEWSTATE::Move(unsigned int frames, VECTOR *to, PLACE *from)
{
    float n;
    float d[6];                 // a place and angles: 24 bytes of the frame

    if ((from->pos.x || from->pos.y || from->pos.z) && (to->x || to->y || to->z)) {
        cur = *from;
        d[0] = (float)to->x - from->pos.x;
        d[1] = (float)to->y - from->pos.y;
        d[2] = (float)to->z - from->pos.z;
        n = (float)frames;
        step.x = d[0] / n;
        step.y = d[1] / n;
        step.z = d[2] / n;
        target.x = (float)to->x;
        target.y = (float)to->y;
        target.z = (float)to->z;
        moving = 1;
    }
}
