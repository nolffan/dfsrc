// player.h -- the player and his weapons (player.cpp, package P5).
// world.h includes it. The files that only use the player include this
// header alone (world.h does not agree with the NAMELIST of server.cpp).

#ifndef PLAYER_H
#define PLAYER_H

#include "dfint.h"
#include "object.h"

// The player and his weapons (0x96c290..): one structure, as retail loads
// player again after each store to bases[] (P1's MsgStart 0x41a9e0).
struct PLAYERSTATE {
    OBJECT *player;                             // 0x96c290, g_Player
    struct WEAPON *next;                        // 0x96c294, the weapon after the change
    struct WEAPON *weapons;                     // 0x96c298, the ten slots
    DFINT unknown0c;                              // 0x96c29c
    struct WEAPONSAVE *save;                    // 0x96c2a0
    struct WEAPON *grenades;                    // 0x96c2a4
    DFINT grenades2;                              // 0x96c2a8
    int switchtime;                             // 0x96c2ac
    int ammo[30];                               // 0x96c2b0, g_Ammo: by class
    int slotammo[10];                           // 0x96c328, g_SlotAmmo: by slot
    int location;                               // 0x96c350
    int unknownc4;                              // 0x96c354
    OBJECT *bases[32];                          // 0x96c358, the bases of the side of the player
    int deathtime;                              // 0x96c3d8
    int unknown14c;                             // 0x96c3dc
    int unknown150;                             // 0x96c3e0
    int flag40;                                 // 0x96c3e4
    int flag20;                                 // 0x96c3e8
    int request40;                              // 0x96c3ec, sets flag40 (once)
    int request20;                              // 0x96c3f0, sets flag20 (once)
    int requestoff;                             // 0x96c3f4, clears both (once)
    char unknown168[0x16c - 0x168];
    int cmapzoom;                               // 0x96c3fc
    char unknown170[0x178 - 0x170];
    int cmapperm;                               // 0x96c408
    char unknown17c[0x184 - 0x17c];
    OBJECT *unknown184;                         // 0x96c414
    char unknown188[0x19c - 0x188];
    int unknown19c;                             // 0x96c42c
    char unknown1a0[0x1b0 - 0x1a0];
    PLACE weaponplace;                          // 0x96c440, the place of the weapon in the view
    MATRIX weaponmatrix;                        // 0x96c458, its matrix (with the sway)
    VECTOR recoil;                              // 0x96c498, the kick of the view
    VECTOR weaponview;                          // 0x96c4a4, the place of the view of the weapon
    char unknown220;                            // 0x96c4b0
    char unknown221;                            // 0x96c4b1
    char unknown222[0x224 - 0x222];
    int swayx;                                  // 0x96c4b4
    int swayy;                                  // 0x96c4b8
    int unknown22c;                             // 0x96c4bc
    char unknown230[0x238 - 0x230];
    int unknown238;                             // 0x96c4c8
    int unknown23c;                             // 0x96c4cc
    DFINT unknown240;                             // 0x96c4d0
    // 0x96c4d4: the objects of the map (130), then the fields of
    // PLAYERTAIL (playertail.h, 0x96c6dc..0x96d0d8). Retail clears, saves and loads all
    // 0xe48 bytes (player.cpp's memset, mapfile.cpp's player record).
    // One more member here changes the registers of scores.cpp's
    // DrawEndGame (0x51acd0), so the tail is a part of this array.
    OBJECT *objects[(0xe48 - 0x244) / 4];
};
extern PLAYERSTATE g_PlayerState;                            // 0x96c290 (player.cpp)

// The radio queue of the player (0x96c73c, player.cpp; dbf.cpp uses it).
struct RADIOQUEUE {
    int time;                                   // +0x00, the frame of the last message
    int count;                                  // +0x04
    int sounds[8];                              // +0x08 (dbf.cpp clears 9: RETAIL_BUGS.md)
};



#endif
