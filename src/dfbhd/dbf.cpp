// dbf.cpp -- the sounds of a mission: the sound banks, the dialog file
// (.dbf), the sound table, the position and velocity of the listener,
// the sounds of the dialogs, the dialogs by number (dlg%03i), the sounds
// with a timeout, the sounds that start after a delay (the time that the
// sound takes to come to the listener), the radio queue of the player,
// the sounds at a position.
// Reconstructed for dfsrc from dfbhd.exe (0x4bd560..0x4bf500?): one
// object; ObjectAmbient (0x4beba0) inlines ClearDialogSound (0x4bdbc0).
// The name of the file is ours (from the extension "dbf").

#include "dfint.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "object.h"
#include "game.h"
#include "nlib.h"
#include "menustack.h"
#include "player.h"
#include "playertail.h"
#ifdef DFSRC_MODERN
#include "modern.h"
extern "C" int menus_Loaded(void);                          // 0x4dc2b0 (mnumain.cpp)
#endif

// A sound of the table of the game (0x24 bytes, .data 0x6403d8).
struct SOUNDNAME {
    char name[32];
    DFINT *sound;
};

// A sound that a dialog plays (0x20 bytes).
struct DLGSOUND {
    DFINT unknown00;                              // +0x00
    DFINT sound;                                  // +0x04
    DFINT unknown08;                              // +0x08
    DFINT unknown0c;                              // +0x0c
    int channel;                                // +0x10
    int unknown14;                              // +0x14
    int volume;                                 // +0x18
    short unknown1c;                            // +0x1c
};

// The volume of a dialog sound (0x4bd590's argument).
struct DLGVOLUME {
    char unknown00[0x18];
    int unknown18;                              // +0x18
    unsigned int volume;                        // +0x1c
    int unknown20;                              // +0x20
};

// A loaded sound file of a mission (0x40 bytes).
struct MISSIONSOUND {
    char unknown00[0x30];
    void *data;                                 // +0x30
    int unknown34;                              // +0x34
    int flags;                                  // +0x38, 4: data is allocated
    int unknown3c;                              // +0x3c
};

// The position of the listener (0x14 bytes).
struct LISTENER {
    int x, y, z;
    int unknown0c;
    int unknown10;
};

// A channel of the dialog sounds (0x2c bytes, 511 of them at 0x9fbb10).
struct DLGCHANNEL {
    void *data;                                 // +0x00
    DFINT sound;                                  // +0x04
    int pos[3];                                 // +0x08
    int vel[3];                                 // +0x14
    int volume;                                 // +0x20
    unsigned short unknown24;                   // +0x24
    unsigned short unknown26;                   // +0x26
    signed char channel;                        // +0x28
    char unknown29;                             // +0x29
    unsigned char part;                         // +0x2a
    char unknown2b;
};

// A sound file (its length at +0x48).
struct SOUNDDATA {
    char unknown00[0x24];
    unsigned int parts;                         // +0x24
    char unknown28[0x48 - 0x28];
    int length;                                 // +0x48
};

// A sound with a timeout (8 bytes, 32 of them at 0xa01ee4).
struct TIMEDSOUND {
    int sound;
    int time;
};

// A sound that starts after a delay (0x18 bytes, 128 of them at
// 0xa012e4).
struct DELAYSOUND {
    int flags;                                  // +0x00, 1: used, 2: a sound of the bank
    int delay;                                  // +0x04, in frames
    DFINT sound;                                  // +0x08
    VECTOR pos;                                 // +0x0c
};

extern "C" {
int LoadSoundBank(char *name, char *bank);                   // 0x5626e0
void FreeSoundBank(char *bank);                              // 0x5627a0
DFINT FindSoundSet(char *name, char *bank);                   // 0x562a40
void SetExtension(char *name, char *ext);                    // 0x4c5f90
void ShowText(char *text, int a, int b);                 // 0x462cb0
void SetChannel(int channel, int on);                        // 0x44dbe0
void LoadDialogs(char *name);                             // 0x4425a0
void SetDialogMax(int n);                                    // 0x442c40
void SetDialogVolumeFn(int (*fn)(DLGVOLUME *));              // 0x442c50
void SetDialogTextFn(void (*fn)(char *));                    // 0x442c60
void ClearDialogQueue(void);
void UpdateSpeech(void);
void FreeDialogs(void);
void snd_Unknown56ba30(void);
void PlayDialog(DLGSOUND *sound);                            // 0x4bda00

void Unknown4bd570(void);
int DialogVolume(DLGVOLUME *v);
void DialogText(char *text);
void LoadMissionSounds(char *bank, char *bank2);
void Unknown4bd7a0(void);
void FreeMissionSounds(void);
void EndMissionSounds(void);
void EndMissionSounds2(void);
void MoveListener(LISTENER *pos);
void PlayDialogSound(int a, DFINT sound, int c, int channel, int e, int volume, short g, int h);
void ClearDialogSound(DFINT sound);
int SoundLength(SOUNDDATA *data);
}

// The initialiser of the sound state (0x4bd560) is empty.
struct SOUNDSTATE {
    SOUNDSTATE() {}
};

SOUNDSTATE g_SoundState;

extern int g_Unknowna02240;                                  // 0xa02240
extern int g_Unknowna01fe4;                                  // 0xa01fe4
extern int g_DialogVolume;                                   // 0x9f2138 (links.cpp)
extern int g_Unknown9fbacc;                                  // 0x9fbacc
extern int g_Unknowna01fe8;                                  // 0xa01fe8
extern int g_HaveBank;                                       // 0x9fbac4
extern int g_HaveBank2;                                      // 0x9fbac8
extern char g_SoundBank[];                                   // 0x9fb900
extern char g_SoundBank2[];                                  // 0x9fb9d0
// Fields of g_MapHeader (0x715698, a MAPHEADER of items.cpp: 0x268 bytes).
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698
#define g_DialogName ((char *)&g_MapHeader + 0x54)           // 0x7156ec
extern char g_9f1f62[];                                      // 0x9f1f62 (links.cpp)
extern int g_Frame;                                          // 0x9f374c

// The .bss of the sounds (0x9fb900..0xa02250). The size of a block that
// no code reads to its end comes from the address of the next global.
// A dialog channel that can be heard in this frame (0x10 bytes).
struct AMBCAND {
    int index;                                  // +0x00, in g_DialogChannels
    int volume;                                 // +0x04
    int pan;                                    // +0x08
    void *sample;                               // +0x0c
};
// A dialog channel that plays in this frame (0x20 bytes).
struct AMBPLAY {
    void *sample;                               // +0x00
    int id;                                     // +0x04, the object, the part and the channel
    int index;                                  // +0x08
    int volume;                                 // +0x0c
    int pan;                                    // +0x10
    int used;                                   // +0x14, it plays on a voice already
    int freq;                                   // +0x18
    int angle;                                  // +0x1c
};
AMBCAND g_AmbCands[64];                                      // 0x9fb440
AMBPLAY g_AmbPlay[6];                                        // 0x9fb840
char g_SoundBank[0xd0];                                      // 0x9fb900, a SNDBANK (sound.h)
char g_SoundBank2[0xd0];                                     // 0x9fb9d0, a SNDBANK
LISTENER g_Listener;                                         // 0x9fbaa0
int g_ListenerVel[3];                                        // 0x9fbab4
int g_HaveBank;                                              // 0x9fbac4
int g_HaveBank2;                                             // 0x9fbac8
int g_SoundSpeed;                                            // 0x9fbacc, 16.16
MISSIONSOUND *g_MissionSounds;                               // 0x9fbad4
int g_NumMissionSounds;                                      // 0x9fbad8
// The voices of the dialog channels (0x9fbae0): UpdateDialogSounds reads
// the two arrays from one pointer.
struct DLGVOICES {
    int ids[6];                                 // +0x00, the id of the AMBPLAY of each voice
    int sounds[6];                              // +0x18 (0x9fbaf8)
};
DLGVOICES g_DlgVoices;                                       // 0x9fbae0
#define g_SoundIds g_DlgVoices.ids
#define g_Sounds g_DlgVoices.sounds
DLGCHANNEL g_DialogChannels[511];                            // 0x9fbb10
DELAYSOUND g_DelaySounds[128];                               // 0xa012e4
TIMEDSOUND g_TimedSounds[32];                                // 0xa01ee4
int g_SavedVolume;                                           // 0xa01fe4
int g_Unknowna01fe8;                                         // 0xa01fe8
DFINT g_Snd_CMNCHE_BAY_OPEN;                                   // 0xa01ff0
DFINT g_Snd_CMNCHE_BAY_CLOSE;                                  // 0xa01ff4
DFINT g_Snd_CMNCHE_GEAR_DOWN;                                  // 0xa01ff8
DFINT g_Snd_CMNCHE_GEAR_UP;                                    // 0xa01ffc
DFINT g_Snd_EFAMS_OFF;                                         // 0xa02000
DFINT g_Snd_ENG_CMNCH_STRT;                                    // 0xa02004
DFINT g_Snd_GS_20MMTAIL;                                       // 0xa02008
DFINT g_ArriveSound;                                           // 0xa0200c (farp.cpp)
DFINT g_WingSound;                                             // 0xa02010 (wingman.cpp)
DFINT g_Snd_FARP_INCDEC;                                       // 0xa02014
DFINT g_RefuelSound;                                           // 0xa02018 (farp.cpp)
DFINT g_HealSound;                                             // 0xa0201c (airweapons.cpp)
DFINT g_Snd_GF_SCOPE;                                          // 0xa02020
DFINT g_RangeSound;                                            // 0xa02024 (waypoint.cpp)
DFINT g_Snd_NV_ON;                                             // 0xa02028
DFINT g_Snd_NV_OFF;                                            // 0xa0202c
DFINT g_Snd_DRY_CLAYSATCH;                                     // 0xa02030
DFINT g_Snd_OCV_GEARUP;                                        // 0xa02034
DFINT g_Snd_OCV_GEARDOWN;                                      // 0xa02038
DFINT g_Snd_OCV_GEARDMG;                                       // 0xa0203c
DFINT g_Snd_OCV_BAYOPEN;                                       // 0xa02040
DFINT g_Snd_OCV_BAYCLOSED;                                     // 0xa02044
DFINT g_Snd_OCV_BAYDMG;                                        // 0xa02048
DFINT g_Snd_OCV_CANNONDMG;                                     // 0xa0204c
DFINT g_Snd_OCV_ROCKETDMG;                                     // 0xa02050
DFINT g_Snd_OCV_MISSILEDMG;                                    // 0xa02054
DFINT g_Snd_OCV_TADSDMG;                                       // 0xa02058
DFINT g_Snd_OCV_TARGETINGDMG;                                  // 0xa0205c
DFINT g_Snd_OCV_FANTAILDMG;                                    // 0xa02060
DFINT g_Snd_OCV_ROTORDMG;                                      // 0xa02064
DFINT g_Snd_OCV_ENGINESDMG;                                    // 0xa02068
DFINT g_Snd_OCV_PASSWAYPNT;                                    // 0xa0206c
DFINT g_Snd_IMP_DEBSML_WATER;                                  // 0xa02070
DFINT g_Snd_IMP_DEBSML_LAND;                                   // 0xa02074
DFINT g_Snd_IMP_DEBMED_WATER;                                  // 0xa02078
DFINT g_Snd_IMP_DEBMED_LAND;                                   // 0xa0207c
void *g_a02080;                                              // 0xa02080, a sound (explode.cpp)
DFINT g_Snd_IMP_DEBLRG_LAND;                                   // 0xa02084
void *g_a02088;                                              // 0xa02088
void *g_a0208c;                                              // 0xa0208c
DFINT g_Snd_EXPLO_SHIP_SM;                                     // 0xa02090
DFINT g_Snd_EXPLO_SHIP_MED;                                    // 0xa02094
DFINT g_Snd_EXPLO_SHIP_LG;                                     // 0xa02098
void *g_a0209c;                                              // 0xa0209c
void *g_a020a0;                                              // 0xa020a0
void *g_a020a4;                                              // 0xa020a4
DFINT g_Snd_EXPLO_HELO_AIR;                                    // 0xa020a8
void *g_a020ac;                                              // 0xa020ac
DFINT g_Snd_SHIP_FIREALARM;                                    // 0xa020b0
DFINT g_Snd_SHIP_GNRLALARM;                                    // 0xa020b4
DFINT g_Snd_SHIP_HORN;                                         // 0xa020b8
DFINT g_Snd_SHIP_GONE;                                         // 0xa020bc
DFINT g_Snd_SHIP_HEEL;                                         // 0xa020c0
DFINT g_Snd_SHIP_WATERFLOW;                                    // 0xa020c4
DFINT g_Snd_SHIP_CREAK;                                        // 0xa020c8
DFINT g_Snd_SHIP_GURGLE;                                       // 0xa020cc
DFINT g_Snd_SHIP_CRUSH;                                        // 0xa020d0
DFINT g_Snd_SHIP_WATERSUCK;                                    // 0xa020d4
DFINT g_Snd_FLAME_ON;                                          // 0xa020d8
DFINT g_Snd_FLAME_OFF;                                         // 0xa020dc
DFINT g_Snd_SHSM_GONE;                                         // 0xa020e0
DFINT g_Snd_SHSM_HEEL;                                         // 0xa020e4
DFINT g_Snd_SHSM_WATERFLOW;                                    // 0xa020e8
DFINT g_Snd_SHSM_CREAK;                                        // 0xa020ec
DFINT g_Snd_SHSM_GURGLE;                                       // 0xa020f0
DFINT g_Snd_SHSM_CRUSH;                                        // 0xa020f4
DFINT g_Snd_SHSM_WATERSUCK;                                    // 0xa020f8
DFINT g_Snd_WING_MYTARGET;                                     // 0xa020fc
DFINT g_Snd_WING_ROGER;                                        // 0xa02100
DFINT g_Snd_WING_PATROL;                                       // 0xa02104
DFINT g_Snd_WING_RTB;                                          // 0xa02108
DFINT g_Snd_WING_FOLLOWENG;                                    // 0xa0210c
DFINT g_Snd_WING_FOLLOWEVD;                                    // 0xa02110
DFINT g_Snd_IMP_CMNCHE_GRND;                                   // 0xa02114
DFINT g_Snd_IMP_ROTOR_THING;                                   // 0xa02118
DFINT g_Snd_TIRE_SKID;                                         // 0xa0211c
DFINT g_Snd_WIN_WHOOSH;                                        // 0xa02120
DFINT g_Unknowna02124;                                         // 0xa02124, a sound (cinema.cpp)
DFINT g_Snd_THUNDER;                                           // 0xa02128
DFINT g_Snd_FS_DIRT_L;                                         // 0xa0212c
DFINT g_Snd_FS_DIRT_R;                                         // 0xa02130
DFINT g_HitSound;                                              // 0xa02134 (savegame.cpp)
DFINT g_RespawnEffect;                                         // 0xa02138 (dcb.cpp)
char *g_a0213c;                                              // 0xa0213c, a text (+4) (psp.cpp)
DFINT g_Snd_FLAG_DO_OT;                                        // 0xa02140
DFINT g_Snd_FLAG_PU_OT;                                        // 0xa02144
DFINT g_Snd_FLAG_SV_OT;                                        // 0xa02148
DFINT g_Snd_FLAG_DO_T;                                         // 0xa0214c
DFINT g_Snd_FLAG_PU_T;                                         // 0xa02150
DFINT g_Snd_FLAG_SV_T;                                         // 0xa02154
DFINT g_Snd_FLAG_DO_P;                                         // 0xa02158
DFINT g_Snd_FLAG_PU_P;                                         // 0xa0215c
DFINT g_Snd_FLAG_SV_P;                                         // 0xa02160
DFINT g_Snd_FLAG_VXDO_OT;                                      // 0xa02164
DFINT g_Snd_FLAG_VXPU_OT;                                      // 0xa02168
DFINT g_Snd_FLAG_VXSV_OT;                                      // 0xa0216c
DFINT g_Snd_FLAG_VXDO_T;                                       // 0xa02170
DFINT g_Snd_FLAG_VXPU_T;                                       // 0xa02174
DFINT g_Snd_FLAG_VXSV_T;                                       // 0xa02178
DFINT g_Snd_FLAG_VXDO_P;                                       // 0xa0217c
DFINT g_Snd_FLAG_VXPU_P;                                       // 0xa02180
DFINT g_Snd_FLAG_VXSV_P;                                       // 0xa02184
DFINT g_Snd_FLAG_WIN_OT;                                       // 0xa02188
DFINT g_Snd_FLAG_WIN_T;                                        // 0xa0218c
DFINT g_Snd_FLAG_WIN_P;                                        // 0xa02190
DFINT g_Snd_FLAG_VWIN_OT;                                      // 0xa02194
DFINT g_Snd_FLAG_VWIN_T;                                       // 0xa02198
DFINT g_Snd_FLAG_VWIN_P;                                       // 0xa0219c
DFINT g_TakeSound;                                             // 0xa021a0 (savegame.cpp)
DFINT g_Snd_NEW_GOAL;                                          // 0xa021a4
DFINT g_a021a8;                                                // 0xa021a8, a sound (powerup.cpp)
DFINT g_Snd_PSP_THREAT_T;                                      // 0xa021ac
DFINT g_Snd_PSP_THREAT_OT;                                     // 0xa021b0
DFINT g_Snd_PSP_WIN;                                           // 0xa021b4
DFINT g_Snd_PSP_LOST;                                          // 0xa021b8
DFINT g_Snd_PSP_LOSTVX;                                        // 0xa021bc
DFINT g_Snd_PSP_THREATVX_OT;                                   // 0xa021c0
int g_a021c4;                                                // 0xa021c4 (clientutil.cpp)
int g_SoundOk;                                               // 0xa021c8 (clientmsg.cpp)
int g_SoundDenied;                                           // 0xa021cc
int g_EffectPengDive;                                        // 0xa021d4 (objtype.cpp)
int g_EffectPengSurface;                                     // 0xa021d8
int g_a021dc;                                                // 0xa021dc
void *g_a021e4;                                              // 0xa021e4, a sound (psp.cpp)
void *g_a021e8;                                              // 0xa021e8
DFINT g_Snd_BODYWATER1;                                        // 0xa021ec
DFINT g_Snd_SURFACE_WTR;                                       // 0xa021f0
int g_unka021f8;                                             // 0xa021f8 (objtype.cpp)
int g_SoundSetSgulDie;                                       // 0xa021fc
int g_SoundSetSgulCall;                                      // 0xa02200
int g_SoundSetPengDie;                                       // 0xa02204
DFINT g_ClickSound;                                            // 0xa02208 (neticon.cpp)
DFINT g_Unknowna0220c;                                         // 0xa0220c (gameloop.cpp)
DFINT g_Unknowna02210;                                         // 0xa02210
DFINT g_Snd_PU_EXIT_CONFIRM;                                   // 0xa02214
DFINT g_Bell0;                                                 // 0xa02218 (client.cpp)
DFINT g_Bell1;                                                 // 0xa0221c
struct MEDTEXT *g_a02220;                                    // 0xa02220 (server.cpp)
DFINT g_Snd_TO_CROUCH;                                         // 0xa02224
DFINT g_Snd_TO_PRONE;                                          // 0xa02228
DFINT g_Snd_TO_STAND;                                          // 0xa0222c
DFINT g_Snd_VX_BERZERKER;                                      // 0xa02230
DFINT g_Snd_VX_BERZERKER_NEUT;                                 // 0xa02234
DFINT g_Snd_VX_WARN_TEAM;                                      // 0xa02238
DFINT g_Snd_VX_WARN_NEUT;                                      // 0xa0223c
int g_Unknowna02240;                                         // 0xa02240
int g_Unknowna02248;                                         // 0xa02248 (gameloop.cpp)
int g_Unknowna0224c;                                         // 0xa0224c

// The sounds of the game by their names in the sound bank: the global that
// keeps the handle of each (dbf.cpp's .bss 0xa01ff0..0xa02240).
SOUNDNAME g_SoundNames[136] = {                              // 0x6403d8
    { "CMNCHE_BAY_OPEN", &g_Snd_CMNCHE_BAY_OPEN },
    { "CMNCHE_BAY_CLOSE", &g_Snd_CMNCHE_BAY_CLOSE },
    { "CMNCHE_GEAR_DOWN", &g_Snd_CMNCHE_GEAR_DOWN },
    { "CMNCHE_GEAR_UP", &g_Snd_CMNCHE_GEAR_UP },
    { "EFAMS_OFF", &g_Snd_EFAMS_OFF },
    { "GS_20MMTAIL", &g_Snd_GS_20MMTAIL },
    { "ENG_CMNCH_STRT", &g_Snd_ENG_CMNCH_STRT },
    { "FARP_START", &g_ArriveSound },
    { "FARP_SELECT", &g_WingSound },
    { "FARP_INCDEC", &g_Snd_FARP_INCDEC },
    { "FARP_DONE", &g_RefuelSound },
    { "FARP_REPAIRDONE", &g_HealSound },
    { "GF_SCOPE", &g_Snd_GF_SCOPE },
    { "GF_SCOPE_ZERO", &g_RangeSound },
    { "NV_ON", &g_Snd_NV_ON },
    { "NV_OFF", &g_Snd_NV_OFF },
    { "DRY_CLAYSATCH", &g_Snd_DRY_CLAYSATCH },
    { "OCV_GEARUP", &g_Snd_OCV_GEARUP },
    { "OCV_GEARDOWN", &g_Snd_OCV_GEARDOWN },
    { "OCV_GEARDMG", &g_Snd_OCV_GEARDMG },
    { "OCV_BAYOPEN", &g_Snd_OCV_BAYOPEN },
    { "OCV_BAYCLOSED", &g_Snd_OCV_BAYCLOSED },
    { "OCV_BAYDMG", &g_Snd_OCV_BAYDMG },
    { "OCV_CANNONDMG", &g_Snd_OCV_CANNONDMG },
    { "OCV_ROCKETDMG", &g_Snd_OCV_ROCKETDMG },
    { "OCV_MISSILEDMG", &g_Snd_OCV_MISSILEDMG },
    { "OCV_TADSDMG", &g_Snd_OCV_TADSDMG },
    { "OCV_TARGETINGDMG", &g_Snd_OCV_TARGETINGDMG },
    { "OCV_FANTAILDMG", &g_Snd_OCV_FANTAILDMG },
    { "OCV_ROTORDMG", &g_Snd_OCV_ROTORDMG },
    { "OCV_ENGINESDMG", &g_Snd_OCV_ENGINESDMG },
    { "OCV_PASSWAYPNT", &g_Snd_OCV_PASSWAYPNT },
    { "IMP_DEBSML_WATER", &g_Snd_IMP_DEBSML_WATER },
    { "IMP_DEBSML_LAND", &g_Snd_IMP_DEBSML_LAND },
    { "IMP_DEBMED_WATER", &g_Snd_IMP_DEBMED_WATER },
    { "IMP_DEBMED_LAND", &g_Snd_IMP_DEBMED_LAND },
    { "IMP_DEBLRG_WATER", (DFINT *)&g_a02080 },
    { "IMP_DEBLRG_LAND", &g_Snd_IMP_DEBLRG_LAND },
    { "IMP_VCL_DROP", (DFINT *)&g_a02088 },
    { "EXPLO_SHIP_TINY", (DFINT *)&g_a0208c },
    { "EXPLO_SHIP_SM", &g_Snd_EXPLO_SHIP_SM },
    { "EXPLO_SHIP_MED", &g_Snd_EXPLO_SHIP_MED },
    { "EXPLO_SHIP_LG", &g_Snd_EXPLO_SHIP_LG },
    { "EXPLO_SHIP_SM", (DFINT *)&g_a0209c },
    { "EXPLO_VEHCL_LG", (DFINT *)&g_a020a0 },
    { "EXPLO_HELO_WATER", (DFINT *)&g_a020a4 },
    { "EXPLO_HELO_LAND", (DFINT *)&g_a020ac },
    { "EXPLO_HELO_AIR", &g_Snd_EXPLO_HELO_AIR },
    { "SHIP_FIREALARM", &g_Snd_SHIP_FIREALARM },
    { "SHIP_GNRLALARM", &g_Snd_SHIP_GNRLALARM },
    { "SHIP_HORN", &g_Snd_SHIP_HORN },
    { "SHIP_GONE", &g_Snd_SHIP_GONE },
    { "SHIP_HEEL", &g_Snd_SHIP_HEEL },
    { "SHIP_WATERFLOW", &g_Snd_SHIP_WATERFLOW },
    { "SHIP_CREAK", &g_Snd_SHIP_CREAK },
    { "SHIP_GURGLE", &g_Snd_SHIP_GURGLE },
    { "SHIP_CRUSH", &g_Snd_SHIP_CRUSH },
    { "SHIP_WATERSUCK", &g_Snd_SHIP_WATERSUCK },
    { "FLAME_ON", &g_Snd_FLAME_ON },
    { "FLAME_OFF", &g_Snd_FLAME_OFF },
    { "SHSM_WATERFLOW", &g_Snd_SHSM_WATERFLOW },
    { "SHSM_CREAK", &g_Snd_SHSM_CREAK },
    { "SHSM_GURGLE", &g_Snd_SHSM_GURGLE },
    { "SHSM_CRUSH", &g_Snd_SHSM_CRUSH },
    { "SHSM_HEEL", &g_Snd_SHSM_HEEL },
    { "SHSM_WATERSUCK", &g_Snd_SHSM_WATERSUCK },
    { "SHSM_GONE", &g_Snd_SHSM_GONE },
    { "WING_MYTARGET", &g_Snd_WING_MYTARGET },
    { "WING_ROGER", &g_Snd_WING_ROGER },
    { "WING_PATROL", &g_Snd_WING_PATROL },
    { "WING_RTB", &g_Snd_WING_RTB },
    { "WING_FOLLOWENG", &g_Snd_WING_FOLLOWENG },
    { "WING_FOLLOWEVD", &g_Snd_WING_FOLLOWEVD },
    { "WING_ROGER", &g_Snd_WING_ROGER },
    { "IMP_CMNCHE_GRND", &g_Snd_IMP_CMNCHE_GRND },
    { "IMP_ROTOR_THING", &g_Snd_IMP_ROTOR_THING },
    { "TIRE_SKID", &g_Snd_TIRE_SKID },
    { "WIN_WHOOSH", &g_Snd_WIN_WHOOSH },
    { "TEXT_END", &g_Unknowna02124 },
    { "THUNDER", &g_Snd_THUNDER },
    { "FS_DIRT_L", &g_Snd_FS_DIRT_L },
    { "FS_DIRT_R", &g_Snd_FS_DIRT_R },
    { "PUP_EMPTY", &g_a021a8 },
    { "GLASS_SMASH", &g_HitSound },
    { "MEDIC_KIT_USE", &g_RespawnEffect },
    { "WATER_GAG", (DFINT *)&g_a0213c },
    { "SURFACE_GASP", (DFINT *)&g_a021e4 },
    { "SURFACE_BREATH", (DFINT *)&g_a021e8 },
    { "BODYWATER1", &g_Snd_BODYWATER1 },
    { "SURFACE_WTR", &g_Snd_SURFACE_WTR },
    { "FLAG_DO_OT", &g_Snd_FLAG_DO_OT },
    { "FLAG_PU_OT", &g_Snd_FLAG_PU_OT },
    { "FLAG_SV_OT", &g_Snd_FLAG_SV_OT },
    { "FLAG_DO_T", &g_Snd_FLAG_DO_T },
    { "FLAG_PU_T", &g_Snd_FLAG_PU_T },
    { "FLAG_SV_T", &g_Snd_FLAG_SV_T },
    { "FLAG_DO_P", &g_Snd_FLAG_DO_P },
    { "FLAG_PU_P", &g_Snd_FLAG_PU_P },
    { "FLAG_SV_P", &g_Snd_FLAG_SV_P },
    { "FLAG_VXDO_OT", &g_Snd_FLAG_VXDO_OT },
    { "FLAG_VXPU_OT", &g_Snd_FLAG_VXPU_OT },
    { "FLAG_VXSV_OT", &g_Snd_FLAG_VXSV_OT },
    { "FLAG_VXDO_T", &g_Snd_FLAG_VXDO_T },
    { "FLAG_VXPU_T", &g_Snd_FLAG_VXPU_T },
    { "FLAG_VXSV_T", &g_Snd_FLAG_VXSV_T },
    { "FLAG_VXDO_P", &g_Snd_FLAG_VXDO_P },
    { "FLAG_VXPU_P", &g_Snd_FLAG_VXPU_P },
    { "FLAG_VXSV_P", &g_Snd_FLAG_VXSV_P },
    { "FLAG_WIN_OT", &g_Snd_FLAG_WIN_OT },
    { "FLAG_WIN_T", &g_Snd_FLAG_WIN_T },
    { "FLAG_WIN_P", &g_Snd_FLAG_WIN_P },
    { "FLAG_VWIN_OT", &g_Snd_FLAG_VWIN_OT },
    { "FLAG_VWIN_T", &g_Snd_FLAG_VWIN_T },
    { "FLAG_VWIN_P", &g_Snd_FLAG_VWIN_P },
    { "SPGOAL_PU", &g_TakeSound },
    { "NEW_GOAL", &g_Snd_NEW_GOAL },
    { "PSP_THREAT_T", &g_Snd_PSP_THREAT_T },
    { "PSP_THREAT_OT", &g_Snd_PSP_THREAT_OT },
    { "PSP_WIN", &g_Snd_PSP_WIN },
    { "PSP_LOST", &g_Snd_PSP_LOST },
    { "PSP_LOSTVX", &g_Snd_PSP_LOSTVX },
    { "PSP_THREATVX_OT", &g_Snd_PSP_THREATVX_OT },
    { "PU_CSCREEN_BUTN", &g_ClickSound },
    { "PU_CSCREEN_CLOSE", &g_Unknowna0220c },
    { "PU_CSCREEN_OPEN", &g_Unknowna02210 },
    { "PU_EXIT_CONFIRM", &g_Snd_PU_EXIT_CONFIRM },
    { "PU_STATMESSAGE", &g_Bell0 },
    { "PROMOTION", &g_Bell1 },
    { "MEDIC_REQUEST", (DFINT *)&g_a02220 },
    { "TO_CROUCH", &g_Snd_TO_CROUCH },
    { "TO_PRONE", &g_Snd_TO_PRONE },
    { "TO_STAND", &g_Snd_TO_STAND },
    { "VX_BERZERKER", &g_Snd_VX_BERZERKER },
    { "VX_BERZERKER_NEUT", &g_Snd_VX_BERZERKER_NEUT },
    { "VX_WARN_TEAM", &g_Snd_VX_WARN_TEAM },
    { "VX_WARN_NEUT", &g_Snd_VX_WARN_NEUT },
};
int g_NumSoundNames = 136;                                   // 0x6416f8

// 0x4bd570
void Unknown4bd570(void)
{
    g_Unknowna02240 = 0xff;
    g_SavedVolume = 0;
}

// 0x4bd590: gives a dialog sound the volume of the dialogs; 0 when the
// dialogs are off.
int DialogVolume(DLGVOLUME *v)
{
    if (!g_DialogVolume)
        return 0;
    v->unknown18 = 0;
    v->unknown20 = 0x10000;
    if (v->volume)
        v->volume = v->volume * g_DialogVolume >> 8;
    else
        v->volume = g_DialogVolume * 255 >> 8;
    return 1;
}

// 0x4bd5f0: shows the text of a dialog.
void DialogText(char *text)
{
    if (text && strlen(text))
        ShowText(text, -1, 0x3a2);
}

// 0x4bd620: loads the sound banks and the dialog file of a mission and
// finds the sounds of the table.
void LoadMissionSounds(char *bank, char *bank2)
{
    char name[80];
    int i;

    g_SoundSpeed = 0x14a0000;
    g_Unknowna01fe8 = 0;
    g_HaveBank = LoadSoundBank(bank, g_SoundBank) != 0;
    if (file_ExistsEx(bank2))
        g_HaveBank2 = LoadSoundBank(bank2, g_SoundBank2) != 0;
    else
        g_HaveBank2 = 0;
    for (i = 0; i < 6; i++)
        SetChannel(i + 4, 1);
    if (g_DialogName[0])
        strcpy(name, g_DialogName);
    else
        strcpy(name, g_9f1f62);
    SetExtension(name, "dbf");
    if (file_ExistsEx(name)) {
        LoadDialogs(name);
        SetDialogMax(0x3e);
        SetDialogVolumeFn(DialogVolume);
        SetDialogTextFn(DialogText);
    }
    for (i = 0; i < g_NumSoundNames; i++)
        *g_SoundNames[i].sound = FindSoundSet(g_SoundNames[i].name, g_SoundBank2);
    for (i = 0; i < g_NumSoundNames; i++)
        if (!*g_SoundNames[i].sound)
            *g_SoundNames[i].sound = FindSoundSet(g_SoundNames[i].name, g_SoundBank);
    memset(g_Radio.sounds, 0, 9 * sizeof(int));     // retail: one more than the queue holds
    memset(g_DelaySounds, 0, sizeof(g_DelaySounds));
}

// 0x4bd7a0
void Unknown4bd7a0(void)
{
    snd_Unknown56ba30();
    memset(g_Sounds, 0, sizeof(g_Sounds));
}

#pragma auto_inline(off)
// 0x4bd7c0: stops the sounds and frees the sound files of the mission.
void FreeMissionSounds(void)
{
    int i;

    for (i = 0; i < 6; i++)
        if (g_Sounds[i]) {
            snd_Unknown56ba40((void *)g_Sounds[i]);
            g_Sounds[i] = 0;
        }
    for (i = 0; i < g_NumMissionSounds; i++) {
        if (g_MissionSounds[i].flags & 4)
            fmem_Free(g_MissionSounds[i].data);
        g_MissionSounds[i].data = 0;
        g_MissionSounds[i].flags &= ~4;
    }
    memset(g_DialogChannels, 0, sizeof(g_DialogChannels));
}

#pragma auto_inline(on)

// 0x4bd850: the end of the sounds of a mission.
void EndMissionSounds(void)
{
    int i;

    ClearDialogQueue();
    snd_Unknown56ba30();
    FreeMissionSounds();
    UpdateSpeech();
    for (i = 0; i < 6; i++)
        SetChannel(i + 4, 0);
    FreeSoundBank(g_SoundBank);
    FreeSoundBank(g_SoundBank2);
}

// 0x4bd8a0: the same, then 0x442890.
void EndMissionSounds2(void)
{
    int i;

    ClearDialogQueue();
    snd_Unknown56ba30();
    FreeMissionSounds();
    UpdateSpeech();
    for (i = 0; i < 6; i++)
        SetChannel(i + 4, 0);
    FreeSoundBank(g_SoundBank);
    FreeSoundBank(g_SoundBank2);
    FreeDialogs();
}

// 0x4bd8f0: moves the listener and computes its velocity over the frames
// (0 when it jumps).
void MoveListener(LISTENER *pos)
{
    int frames;
    int dx, dy, dz;

    frames = g_Frame;
    if (!frames)
        return;
    dx = g_Listener.x - pos->x;
    dy = g_Listener.y - pos->y;
    dz = g_Listener.z - pos->z;
    g_Listener.x = pos->x;
    g_Listener.y = pos->y;
    g_Listener.z = pos->z;
    g_Listener.unknown0c = pos->unknown0c;
    g_Listener.unknown10 = pos->unknown10;
    if (frames == 1) {
        g_ListenerVel[0] = dx;
        g_ListenerVel[1] = dy;
        g_ListenerVel[2] = dz;
    } else {
        g_ListenerVel[0] = dx / frames;
        g_ListenerVel[1] = dy / frames;
        g_ListenerVel[2] = dz / frames;
    }
    if (abs(g_ListenerVel[0]) > 0x19ce7) {
        g_ListenerVel[0] = 0;
        g_ListenerVel[1] = 0;
        g_ListenerVel[2] = 0;
    }
}

// 0x4bd9b0
void PlayDialogSound(int a, DFINT sound, int c, int channel, int e, int volume, short g, int h)
{
    DLGSOUND s;

    if (!sound)
        return;
    s.unknown00 = a;
    s.sound = sound;
    s.unknown08 = c;
    s.channel = channel;
    s.unknown14 = e;
    s.volume = volume;
    s.unknown1c = g;
    s.unknown0c = h;
    PlayDialog(&s);
}


extern int g_9f2194;                                         // 0x9f2194 (links.cpp), the sounds are on

// The dialog channels that play sound on channel stop (inline in
// PlayDialog).
static void StopDialogSound(DFINT sound, int channel)
{
    int i;
    DLGCHANNEL *c;

    for (i = 0, c = g_DialogChannels; i < 511; i++, c++)
        if (c->sound == sound && c->channel == channel)
            memset(c, 0, sizeof(DLGCHANNEL));
}

// 0x4bda00: plays the parts of a dialog sound on the dialog channels: a
// channel that plays the same sound (unknown00) and part on the same
// channel gets the new position, else a free channel gets them. Without a
// volume (or with the flag unknown1c 0) it stops the sound on the channel.
// Retail bug: c and found are not set again for each part (RETAIL_BUGS.md).
// The locals are declared in the order of their stack slots and set in
// another order (c, found, data, channel): this gives retail's registers
// and its compare of g_9f2194 with the zero register.
void PlayDialog(DLGSOUND *s)
{
    SOUNDDATA *data;
    int channel;
    int found;
    DLGCHANNEL *c;
    unsigned int part;
    int i;

    c = g_DialogChannels;
    found = 0;
    data = (SOUNDDATA *)s->sound;
    channel = s->channel;
    if (!g_9f2194)
        return;
    if ((s->unknown1c == 0) | (s->volume == 0)) {
        StopDialogSound(s->unknown00, channel);
        return;
    }
    for (part = 0; part < data->parts; part++) {
        for (i = 0; i < 511; i++, c++)
            if (c->sound == s->unknown00 && c->channel == channel && c->part == part) {
                found = 1;
                break;
            }
        if (!found) {
            for (c = g_DialogChannels, i = 0; i < 511; i++, c++)
                if (!c->sound) {
                    c->data = data;
                    c->part = part;
                    c->sound = s->unknown00;
                    c->pos[0] = ((int *)s->unknown08)[0];
                    c->pos[1] = ((int *)s->unknown08)[1];
                    c->pos[2] = ((int *)s->unknown08)[2];
                    if (s->unknown0c) {
                        c->vel[0] = ((int *)s->unknown0c)[0];
                        c->vel[1] = ((int *)s->unknown0c)[1];
                        c->vel[2] = ((int *)s->unknown0c)[2];
                    } else {
                        c->vel[0] = 0;
                        c->vel[1] = 0;
                        c->vel[2] = 0;
                    }
                    c->channel = channel;
                    c->unknown29 = (char)0x80;
                    c->volume = s->volume;
                    c->unknown24 = s->unknown1c;
                    c->unknown26 = (short)s->unknown14;
                    break;
                }
        } else {
            c->data = data;
            c->part = part;
            c->pos[0] = ((int *)s->unknown08)[0];
            c->pos[1] = ((int *)s->unknown08)[1];
            c->pos[2] = ((int *)s->unknown08)[2];
            if (s->unknown0c) {
                c->vel[0] = ((int *)s->unknown0c)[0];
                c->vel[1] = ((int *)s->unknown0c)[1];
                c->vel[2] = ((int *)s->unknown0c)[2];
            } else {
                c->vel[0] = 0;
                c->vel[1] = 0;
                c->vel[2] = 0;
            }
            c->channel = channel;
            c->unknown29 = (char)0x80;
            c->volume = s->volume;
            c->unknown24 = s->unknown1c;
            c->unknown26 = (short)s->unknown14;
        }
    }
}

// 0x4bdbc0: frees the dialog channels that play a sound.
void ClearDialogSound(DFINT sound)
{
    int i;
    DLGCHANNEL *c;

    for (i = 0, c = g_DialogChannels; i < 511; i++, c++)
        if (c->sound == sound)
            memset(c, 0, sizeof(DLGCHANNEL));
}

extern "C" {
int SoundVolume(int dist, int range, int vol, int max);      // 0x563790 (sndtrig.c)
void UpdateDialogSounds(int time);
void LoadSound(void *e, void *bank, int arg);                // 0x562910 (sound.h)
int VisibleParts(OBJECT *a, OBJECT *b, VECTOR *from, VECTOR *to, int dz, int c, int d); // 0x4c3fa0
void Doppler(int *freq, VECTOR *pos, VECTOR *vel, VECTOR *lpos, VECTOR *lvel);
}
extern OBJECT *g_Objects;                                    // 0x715900
extern int g_SoundVolume;                                    // 0x9f213c (links.cpp)
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8 (neticon.cpp)
#define g_Clock7c72bc (*(int *)((char *)&g_Clock + 4))       // 0x7c72bc
#ifndef OBJINDEX
#define OBJINDEX(o) (((unsigned int)(o) - (unsigned int)g_Objects) / sizeof(OBJECT))
#endif
#define DBF_RAD2ANGLE 683565275.57643158                     // 2^31/pi

// The length of (x, y, z), rounded by the FPU.
inline int DbfLength(int x, int y, int z)
{
#ifdef DFSRC_NOASM
    x = dfsrc_length3(x, y, z);
#else
    __asm {
        fild x
        fmul st, st(0)
        fild y
        fmul st, st(0)
        fild z
        fmul st, st(0)
        faddp st(1), st
        faddp st(1), st
        fsqrt
        fistp x
    }
#endif
    return x;
}

// The voices get int arguments here (nlib.h declares them char).
#define SND_SET ((int (*)(void *, int, int, int, int))snd_Unknown56bad0)
#define SND_PLAY ((int (*)(void *, int, int, int, int, int))snd_Unknown56baa0)

// 0x4bdbf0: the frame of the dialog channels at the time time: each
// channel that the listener hears (by its range, the user point of its
// part and the lines of sight) is a candidate; the 6 loudest play on the
// voices of the dialogs (with the Doppler shift and their direction).
// near: wave 4 compared it with retail and corrected the source (index
// loops, the unsigned fields +0x24 and +0x26, the two tests of the lines
// of sight as `? 2 : 3` and `? 0 : 1`, the three forms of the SoundVolume
// call, the signed object index, int arguments of the voices, the count
// m, the voices as one structure). The size is 1502 bytes (retail 1498);
// the code after the first loop differs only in stack slots. Left, in
// the first loop:
// 1. 0x4bdc7e: retail loads +0x26 with `xor %eax,%eax; mov (%ebx),%ax`
//    for the compare and subtracts with `sub %cx,(%ebx)`; ours loads it
//    one time (`mov; and $0xffff`) and stores the difference. A volatile
//    read gives retail's `sub` but not the load. Tried: `<`, `<=`, casts
//    of dt and of the field, goto. Wave 6, without result: a pointer to
//    the channel for the subtraction only (1512 bytes, the loop pointer
//    moves to esi), a cast lvalue `*(unsigned short *)((char *)&CH +
//    0x26)` for the compare or for the subtraction (same code).
// 2. 0x4bdd0d: retail has range in ecx and its slot -0x14, min in edi,
//    adx in esi, ady in a slot; ours has range in edi and min in a slot.
//    Tried: the order of the two assignments, `<<= 16` as statements,
//    adx for d, a local r for `range - min` (worse).
// 3. 0x4bde66: retail computes the pan (a) before `je`; ours computes it
//    after the test of b. Tried: the order of a and b, `>>= 8` as
//    statements.
// 4. the stack slots: retail has n -0x4, snd -0x8, i -0xc (freq uses it
//    later), ady -0x10, range -0x14, the candidate pointer -0x18.
void UpdateDialogSounds(int time)
{
    int dt;
    int i, j, k;
    int n;
    DLGCHANNEL *c;
    AMBCAND *cand;
    AMBPLAY *pl;
    char *part;
    int *snd;
    char *e;
    void *sample;
    unsigned int range, min, d;
    unsigned int adx, ady, adz;
    int vol;
    int lo, hi;
    int a, b;
    int dx, dy;
    AMBCAND tmp;
    OBJECT *obj;
    unsigned int vis;
    int m;
    int ang;

    dt = time - g_Unknowna01fe8;
    g_Unknowna01fe8 = time;
    n = 0;
#define CH g_DialogChannels[i]
#define usnd ((unsigned int *)snd)
    for (i = 0; i < 511; i++) {
        if (!CH.data)
            continue;
        if (g_Clock7c72bc) {
            memset(&CH, 0, sizeof(CH));
            continue;
        }
        if (!CH.sound) {
            memset(&CH, 0, sizeof(CH));
            continue;
        }
        if (!*(int *)CH.sound) {
            memset(&CH, 0, sizeof(CH));
            continue;
        }
        if (!(CH.unknown29 & 0x80) && CH.unknown26) {
            CH.unknown29 |= 0x80;
            if (dt > CH.unknown26)
                CH.unknown26 = 0;
            else
                CH.unknown26 -= dt;
        }
        part = *(char **)((char *)CH.data + 0x28 + CH.part * 4);
        snd = *(int **)(part + 0x10);
        e = (char *)*snd;
        if (!e)
            continue;
        if (!e[0x23]) {
            LoadSound(e, g_SoundBank, 0);
            if (!e[0x23])
                continue;
            fmem_SetId(*(void **)(e + 0x24), *(int *)(e + 0x30));
        }
        sample = *(void **)(e + 0x24);
        if (CH.unknown29 & 0x80) {
            if (CH.unknown24 && CH.volume) {
                range = *(unsigned short *)(part + 4) << 16;
                min = *(unsigned short *)(part + 6) << 16;
                if ((adx = abs(CH.pos[0] - g_Listener.x)) <= range
                    && (ady = abs(CH.pos[1] - g_Listener.y)) <= range
                    && (adz = abs(CH.pos[2] - g_Listener.z)) <= range
                    && (d = DbfLength(adx, ady, adz)) <= range) {
                    obj = (OBJECT *)CH.sound;
                    vis = VisibleParts(g_PlayerState.player, obj, (VECTOR *)&g_Listener, (VECTOR *)CH.pos, 0, 0, 0) ? 2 : 3;
                    vis += VisibleParts(g_PlayerState.player, obj, (VECTOR *)&g_Listener, (VECTOR *)CH.pos, -0x8000, 0, 0) ? 0 : 1;
                    d = vis * (d >> 1);
                    vol = CH.unknown24 >> 8;
                    if (min) {
                        if (d < min)
                            vol = SoundVolume((min - d) >> 16, min >> 16, usnd[3] * vol >> 8, usnd[4] * vol >> 8);
                        else {
                            d -= min;
                            range -= min;
                            if (d <= 0)
                                d = 0;
                            vol = SoundVolume(d >> 16, range >> 16, usnd[3] * vol >> 8, usnd[4] * vol >> 8);
                        }
                    } else if (range)
                        vol = SoundVolume(d >> 16, range >> 16, usnd[3] * vol >> 8, usnd[4] * vol >> 8);
                    a = (vol & 0xff) * g_Unknowna02240 >> 8;
                    b = (vol >> 8) * g_Unknowna02240 >> 8;
                    if (b) {
                        g_AmbCands[n].index = i;
                        g_AmbCands[n].volume = b;
                        g_AmbCands[n].pan = a;
                        g_AmbCands[n].sample = sample;
                        n++;
                        if (n >= 64)
                            break;
                    }
                }
            }
            CH.unknown29 &= 0x7f;
        } else
            memset(&CH, 0, sizeof(CH));
    }
#undef CH
#undef usnd
    if (n <= 6)
        m = n;
    else {
        m = 6;
        for (i = 0; i < 6; i++)
            for (j = i + 1; j < n; j++)
                if (g_AmbCands[i].volume < g_AmbCands[j].volume) {
                    tmp = g_AmbCands[i];
                    g_AmbCands[i] = g_AmbCands[j];
                    g_AmbCands[j] = tmp;
                }
    }
#define n m
    for (k = 0; k < n; k++) {
        c = &g_DialogChannels[g_AmbCands[k].index];
        g_AmbPlay[k].id = ((OBJECT *)c->sound - g_Objects) + ((((unsigned char)c->part - 0x800) * 16 + c->channel) << 16);
        g_AmbPlay[k].index = g_AmbCands[k].index;
        g_AmbPlay[k].volume = g_AmbCands[k].volume * g_SoundVolume >> 8;
        g_AmbPlay[k].pan = g_AmbCands[k].pan * g_SoundVolume >> 8;
        g_AmbPlay[k].used = 0;
        g_AmbPlay[k].sample = g_AmbCands[k].sample;
        int freq = c->volume;
        if (!freq)
            freq = 0x10000;
        Doppler(&freq, (VECTOR *)&g_Listener, (VECTOR *)g_ListenerVel, (VECTOR *)c->pos, (VECTOR *)c->vel);
        g_AmbPlay[k].freq = freq;
        dx = c->pos[0] - g_Listener.x;
        dy = c->pos[1] - g_Listener.y;
        if (abs(dx) <= 0x8000 && abs(dy) <= 0x8000
            || OBJPTR(g_PlayerState.player, 0x130) == (OBJECT *)c->sound
            || OBJPTR(g_PlayerState.player, 0x13c) == (OBJECT *)c->sound
            || g_PlayerState.player == (OBJECT *)c->sound)
            ang = 0;
        else
            ang = (unsigned int)(0x800000 - (int)(atan2((double)dy, (double)dx) * -DBF_RAD2ANGLE) - g_Listener.unknown0c) >> 24;
        g_AmbPlay[k].angle = ang;
    }
    for (i = 0; i < 6; i++) {
        if (!g_Sounds[i])
            continue;
        for (k = 0; k < n; k++)
            if (g_SoundIds[i] == g_AmbPlay[k].id)
                break;
        if (k < n) {
            SND_SET((void *)g_Sounds[i], g_AmbPlay[k].angle, g_AmbPlay[k].volume, g_AmbPlay[k].pan, g_AmbPlay[k].freq);
            g_AmbPlay[k].used = 1;
            continue;
        }
        snd_Unknown56ba40((void *)g_Sounds[i]);
        g_Sounds[i] = 0;
    }
    for (k = 0, pl = g_AmbPlay; k < n; k++, pl++) {
        if (pl->used)
            continue;
        for (i = 0; i < 6; i++)
            if (!g_Sounds[i])
                break;
        if (i < 6) {
            g_SoundIds[i] = pl->id;
            g_Sounds[i] = SND_PLAY(pl->sample, pl->angle, pl->volume, pl->pan, pl->freq, i + 4);
        }
    }
#undef n
}

// 0x4be1d0: the length of a sound in 16.16 (its +0x48), 0 without one.
int SoundLength(SOUNDDATA *data)
{
    if (!data)
        return 0;
    return data->length << 16;
}

#define RAD2ANGLE 683565275.57643158                // 2^31/pi

// A sound file (its range at +0x48).
struct SOUNDFILE {
    char unknown00[0x48];
    unsigned int range;                         // +0x48
};

// The parameters of a sound of the bank (0x1c bytes).
struct SOUNDPARAMS {
    int unknown00;                              // +0x00, 0x10000
    int pan;                                    // +0x04
    int volume;                                 // +0x08
    int unknown0c;                              // +0x0c
    int distance;                               // +0x10
    int unknown14;                              // +0x14
    int unknown18;                              // +0x18
};

extern "C" {
void PlayNamedDialog(char *name);                            // 0x442900
void PlayBankSound(DFINT sound, SOUNDPARAMS *p, char *bank);   // 0x562cf0
void PlaySoundAt(DFINT sound, VECTOR *pos, OBJECT *src, int volume);
int Distance(int dx, int dy, int dz);                       // 0x55e6a0
void PrecacheWeaponSounds(void);
void PrecacheAmmoDefs(void);

void PlayDialogNumber(int n);
int AddTimedSound(DFINT sound, int time);
void Unknown4be280(void);
void UpdateTimedSounds(void);
void UpdateDelayedSounds(void);
void PlayBankSoundEx(DFINT sound, int distance, int pan);
void PlayMenuSound(DFINT sound);
void QueueRadio(OBJECT *obj, DFINT sound);
void PlayRadio(SOUNDFILE *sound, VECTOR *pos);
void PlaySound3(DFINT sound, VECTOR *pos, OBJECT *src);
void AddDelayedSound(DFINT sound, VECTOR *pos, int delay, int flags);
void PlaySoundDelayed(SOUNDFILE *sound, VECTOR *pos, OBJECT *src);
int VisibleParts(OBJECT *a, OBJECT *b, VECTOR *from, VECTOR *to, int dz, int c, int d); // 0x4c3fa0
void PlaySound2(DFINT sound, VECTOR *pos);
void PlaySoundVolume(DFINT sound, VECTOR *pos, int volume);
void ObjectAmbient(OBJECT *obj, int channel, int volume);
void MuteSounds(void);
void UnmuteSounds(void);
void ScaleUnknowna033a0(float scale);
void FixInterp(int *out, int x, int x0, int x1, int y0, int y1);
void Doppler(int *freq, VECTOR *pos, VECTOR *vel, VECTOR *lpos, VECTOR *lvel);
}

extern int g_SoundVolume;                                    // 0x9f213c (links.cpp)
#define g_ListenerYaw g_Listener.unknown0c
extern unsigned int g_Unknowna033a0;                         // 0xa033a0 (defined below)

// 0x4be1f0: plays the dialog number n.
void PlayDialogNumber(int n)
{
    char name[32];

    if (n) {
        sprintf(name, "dlg%03i", n);
        PlayNamedDialog(name);
    }
}

// 0x4be220: keeps a sound for time frames; 0 when it is already kept or
// when there is no free entry.
int AddTimedSound(DFINT sound, int time)
{
    int i;
    int free;

    if (!sound)
        return 0;
    free = -1;
    for (i = 0; i < 32; i++) {
        if (g_TimedSounds[i].sound == sound)
            return 0;
        if (!g_TimedSounds[i].sound && free == -1)
            free = i;
    }
    if (free == -1)
        return 0;
    g_TimedSounds[free].sound = sound;
    g_TimedSounds[free].time = time;
    return 1;
}

// 0x4be280
void Unknown4be280(void)
{
    PrecacheWeaponSounds();
    PrecacheAmmoDefs();
}

// 0x4be290
void UpdateTimedSounds(void)
{
    int i;

    for (i = 0; i < 32; i++)
        if (g_TimedSounds[i].sound && !--g_TimedSounds[i].time)
            g_TimedSounds[i].sound = 0;
}

// 0x4be2b0: plays the delayed sounds whose time came.
void UpdateDelayedSounds(void)
{
    int i;
    SOUNDPARAMS p;

    for (i = 0; i < 128; i++) {
        if (!(g_DelaySounds[i].flags & 1) || --g_DelaySounds[i].delay)
            continue;
        if (g_DelaySounds[i].flags & 2) {
            if (g_9f2194) {
                p.unknown00 = 0x10000;
                p.pan = 0;
                p.volume = g_SoundVolume;
                p.unknown0c = 0;
                p.distance = 0;
                p.unknown14 = 0;
                p.unknown18 = 0;
                PlayBankSound(g_DelaySounds[i].sound, &p, g_SoundBank);
            }
        } else
            PlaySoundAt(g_DelaySounds[i].sound, &g_DelaySounds[i].pos, 0, 0xff);
        memset(&g_DelaySounds[i], 0, sizeof(DELAYSOUND));
    }
}

// 0x4be350
void PlayBankSoundEx(DFINT sound, int distance, int pan)
{
    SOUNDPARAMS p;

    p.unknown00 = 0x10000;
    p.pan = pan;
    p.volume = g_SoundVolume;
    p.unknown0c = 0;
    p.distance = distance;
    p.unknown14 = 0;
    p.unknown18 = 0;
    PlayBankSound(sound, &p, g_SoundBank);
}

// 0x4be3a0
void PlayMenuSound(DFINT sound)
{
    SOUNDPARAMS p;

    if (g_9f2194) {
        p.unknown00 = 0x10000;
        p.pan = 0;
        p.volume = g_SoundVolume;
        p.unknown0c = 0;
        p.distance = 0;
        p.unknown14 = 0;
        p.unknown18 = 0;
        PlayBankSound(sound, &p, g_SoundBank);
    }
}

// 0x4be3f0: the radio messages of the player: plays one when the radio is
// quiet, else keeps it (at most 8); sound 0 plays the next one, -1 clears
// the queue.
void QueueRadio(OBJECT *obj, DFINT sound)
{
    int t;
    int i;

    if (g_PlayerState.player != obj)
        return;
    t = g_Frame - g_Radio.time;
    if (sound == -1) {
        g_Radio.time = 0;
        g_Radio.count = 0;
        return;
    }
    if (sound) {
        if (t > 0xba && !g_Radio.count) {
            PlayRadio((SOUNDFILE *)sound, &obj->pos);
            g_Radio.time = g_Frame;
            return;
        }
        if (g_Radio.count < 8) {
            g_Radio.sounds[g_Radio.count] = sound;
            g_Radio.count++;
        }
        return;
    }
    if (t > 0x7c && g_Radio.count) {
        if (g_9f2194)
            PlayRadio((SOUNDFILE *)g_Radio.sounds[0], &obj->pos);
        if (--g_Radio.count)
#ifdef DFSRC_MODERN
            for (i = 0; i < g_Radio.count; i++)     // retail: <= (RETAIL_BUGS.md)
#else
            for (i = 0; i <= g_Radio.count; i++)
#endif
                g_Radio.sounds[i] = g_Radio.sounds[i + 1];
        g_Radio.time = g_Frame;
    }
}

// 0x4be4d0: plays a radio sound with the pan of its direction from the
// listener.
void PlayRadio(SOUNDFILE *sound, VECTOR *pos)
{
    int dx, dy, dz;
    int ax, ay;
    unsigned int dist;
    int pan;
    SOUNDPARAMS p;

    if (!g_9f2194 || !sound)
        return;
    dx = pos->x - g_Listener.x;
    dy = pos->y - g_Listener.y;
    dz = pos->z - g_Listener.z;
    ay = abs(dy);
    ax = abs(dx);
    dist = Distance(ax, ay, abs(dz));
    if (dist >> 16 > sound->range)
        return;
    if (ax <= 0x4000 && ay <= 0x4000)
        pan = 0;
    else
        pan = (unsigned int)(0x800000 - (int)(atan2((double)dy, (double)dx) * -RAD2ANGLE)
                             - g_ListenerYaw) >> 24;
    memset(&p, 0, sizeof(p));
    p.unknown00 = 0x10000;
    p.volume = g_DialogVolume;
    p.pan = pan;
    p.unknown0c = 0;
    p.distance = dist;
    PlayBankSound((DFINT)sound, &p, g_SoundBank);
}

// 0x4be5d0
void PlaySound3(DFINT sound, VECTOR *pos, OBJECT *src)
{
    PlaySoundAt(sound, pos, src, 0xff);
}

// 0x4be5f0: keeps a sound to play after delay frames.
void AddDelayedSound(DFINT sound, VECTOR *pos, int delay, int flags)
{
    int i;

    for (i = 0; i < 128; i++)
        if (!(g_DelaySounds[i].flags & 1)) {
            g_DelaySounds[i].flags = flags | 1;
            g_DelaySounds[i].sound = sound;
            g_DelaySounds[i].pos = *pos;
            g_DelaySounds[i].delay = delay;
            if (!delay)
                g_DelaySounds[i].delay = 1;
            return;
        }
}

// 0x4be660: plays a sound at a position; a far sound starts after the
// time that it takes to come to the listener.
void PlaySoundDelayed(SOUNDFILE *sound, VECTOR *pos, OBJECT *src)
{
    int dx, dy, dz;
    unsigned int dist;

    if (!g_9f2194 || !sound)
        return;
    dx = pos->x - g_Listener.x;
    dy = pos->y - g_Listener.y;
    dz = pos->z - g_Listener.z;
    dist = Distance(abs(dx), abs(dy), abs(dz)) >> 16;
    if (dist > sound->range)
        return;
    if (dist >= 30 && g_SoundSpeed) {
        AddDelayedSound((DFINT)sound, pos, dist * 62 / (g_SoundSpeed >> 16) >> 2, 0);
        return;
    }
    PlaySoundAt((DFINT)sound, pos, src, 0xff);
}

// near: registers (the sound and the volume are in other registers).
// 0x4be770: plays a sound at a position, with its distance (longer when
// the way from the listener is blocked) and its pan; src: the object
// that makes it.
void PlaySoundAt(DFINT sound, VECTOR *pos, OBJECT *src, int volume)
{
    unsigned int range;
    OBJECT *player2;            // retail loads g_PlayerState.player again for the second test
    int ay, ax, az;             // this order of the stack slots is retail's
    unsigned int dist;
    int heard;
    int dx;
    int pan;
    SOUNDPARAMS p;
    int dy;

    if (g_9f2194 && sound) {
        range = ((SOUNDFILE *)sound)->range << 16;
        dx = pos->x - g_Listener.x;
        ax = abs(dx);
        if ((unsigned int)ax > range)
            return;
        dy = pos->y - g_Listener.y;
        ay = abs(dy);
        if ((unsigned int)ay > range)
            return;
        az = abs(pos->z - g_Listener.z);
        if ((unsigned int)az > range)
            return;
        dist = Distance(ax, ay, az);
        if (dist > range)
            return;
        OBJECT *player = g_PlayerState.player;
        heard = (VisibleParts(player, src, (VECTOR *)&g_Listener, pos, 0, 0, 0) ? 2 : 3);
        player2 = g_PlayerState.player;
        heard += (VisibleParts(player2, src, (VECTOR *)&g_Listener, pos, -0x8000, 0, 0) ? 0 : 1);
        heard *= dist >> 1;
        if ((unsigned int)heard > range)
            return;
        if ((ax > 0x8000 || ay > 0x8000) && g_PlayerState.player->attached != src && g_PlayerState.player->carrier != src
            && g_PlayerState.player != src)
            pan = (unsigned int)(0x800000 - (int)(atan2((double)dy, (double)dx) * -RAD2ANGLE)
                                 - g_ListenerYaw) >> 24;
        else
            pan = 0;
        memset(&p, 0, sizeof(p));
        p.unknown00 = 0x10000;
        p.volume = g_SoundVolume * volume >> 8;
        p.pan = pan;
        p.unknown0c = 0;
        p.distance = heard;
        PlayBankSound(sound, &p, g_SoundBank);
    }
}

// 0x4be910
void PlaySound2(DFINT sound, VECTOR *pos)
{
    PlaySoundAt(sound, pos, 0, 0xff);
}

// 0x4be930
void PlaySoundVolume(DFINT sound, VECTOR *pos, int volume)
{
    PlaySoundAt(sound, pos, 0, volume);
}

// 0x4be950: the value at x (16.16) of the line from (x0, y0) to (x1, y1),
// y0 before x0 and y1 after x1; nothing if x1 is not after x0.
void FixInterp(int *out, int x, int x0, int x1, int y0, int y1)
{
    float t;

    if (x0 >= x1)
        return;
    if (y1 >= y0) {
        if (x < x0)
            *out = y0;
        else if (x > x1)
            *out = y1;
        else {
            t = (((float)x - x0) / 65535.0f) / (((float)x1 - x0) / 65535.0f);
            *out = y0 - (int)(t * (((float)y1 - y0) / 65535.0f) * -65535.0f);
        }
    } else {
        if (x < x0)
            *out = y0;
        else if (x > x1)
            *out = y1;
        else {
            t = (((float)x - x0) / 65535.0f) / (((float)x1 - x0) / 65535.0f);
            *out = y0 - (int)(t * (((float)y0 - y1) / 65535.0f) * 65535.0f);
        }
    }
}

// 0x4bea30: the Doppler shift of the frequency *freq (16.16) of a sound
// at pos that moves by vel, for the listener at lpos that moves by lvel:
// half or double when the distance changes by half the speed of sound in
// a frame (a 62nd of a second) or more.
void Doppler(int *freq, VECTOR *pos, VECTOR *vel, VECTOR *lpos, VECTOR *lvel)
{
    double dx;
    double dy;
    double dz;
    double d;
    double c;
    double half;

    if (vel->x || vel->y || vel->z || lvel->x || lvel->y || lvel->z) {
        dx = ((double)pos->x - lpos->x) / 65535.0;
        dy = ((double)pos->y - lpos->y) / 65535.0;
        dz = ((double)pos->z - lpos->z) / 65535.0;
        d = sqrt(dx * dx + dy * dy + dz * dz);
        dx += ((double)vel->x - lvel->x) / 65535.0;
        dy += ((double)vel->y - lvel->y) / 65535.0;
        dz += ((double)vel->z - lvel->z) / 65535.0;
        d = d - sqrt(dx * dx + dy * dy + dz * dz);
        if (d != 0.0) {
            c = (g_SoundSpeed / 62.0) * (1.0 / 65535.0);
            half = c * 0.5;
            if (d >= half)
                *freq /= 2;
            else if (fabs(d) >= half)
                *freq *= 2;
            else
                *freq = (int)((c + d) / c * (*freq / 65535.0) * 65535.0);
        }
    }
}

// 0x4beba0: plays the ambient sound of an object that moves, or stops it.
void ObjectAmbient(OBJECT *obj, int channel, int volume)
{
    DLGSOUND s;

    if (obj->speed && obj->def->ambient) {
        s.sound = obj->def->ambient;
        s.unknown00 = (DFINT)obj;
        s.unknown08 = (DFINT)&obj->pos;
        s.channel = channel;
        s.unknown14 = 10;
        s.volume = volume;
        s.unknown1c = -1;
        s.unknown0c = 0;
        PlayDialog(&s);
    } else
        ClearDialogSound((DFINT)obj);
}

// 0x4bec30: mutes the sounds (keeps their volume).
void MuteSounds(void)
{
    if (!g_SavedVolume) {
        g_SavedVolume = g_SoundVolume;
        g_SoundVolume = 0;
    }
}

// 0x4bec50
void UnmuteSounds(void)
{
    if (g_SavedVolume) {
        g_SoundVolume = g_SavedVolume;
        g_SavedVolume = 0;
    }
}

// 0x4bec70
void ScaleUnknowna033a0(float scale)
{
    g_Unknowna033a0 = (unsigned int)(g_Unknowna033a0 * scale);
}

MENUREC *g_CurMenu;                                          // 0xa02250
DFINT g_a02254;                                                // 0xa02254
MENUSTACK g_Menus;                                           // 0xa02258
int g_a03390;                                                // 0xa03390
int g_a03394;                                                // 0xa03394
int g_Unknowna03398;                                         // 0xa03398 (gameloop.cpp)
unsigned int g_FrameCount;                                   // 0xa0339c (airweapons.cpp)
unsigned int g_Unknowna033a0;                                // 0xa033a0: the frame time (1/16 ms)
int g_a033a4;                                                // 0xa033a4: the frames wait
unsigned int g_a033a8;                                       // 0xa033a8: the frames in 16000 units
unsigned int g_a033ac;                                       // 0xa033ac: 16000 / the longest frame
unsigned int g_a033b0;                                       // 0xa033b0: 16000 / the shortest frame
unsigned int g_a033b4;                                       // 0xa033b4: the frames counted
unsigned int g_a033b8;                                       // 0xa033b8: their time
int g_a033bc;                                                // 0xa033bc: the draw took long
unsigned int g_FrameMin = 2000;                              // 0x641710
unsigned int g_FrameMax = 1;                                 // 0x641714
int g_Unknowna033c0;                                         // 0xa033c0 (cinema.cpp, missiondlg.cpp)

extern "C" {
void SetGameMenu(MENUREC *rec);
char *CurrentMenu(void);
MENUREC *MenuBack(char *name);
void key_Flush(void);                                        // 0x56a390
int TakeA03390(void);
void ScreenGoto(char *name);
void ScreenBack(char *name);
void RunMenus(MENUREC *rec);
int UpdateMusic(void);                                       // 0x561040 (sound.h)
void mnu_Nop(void);                                          // 0x5382e0
extern int g_95b9e4;                                         // 0x95b9e4 (main.cpp)
}
extern int g_ShotFlags;                                      // 0x95b9e8 (main.cpp)
extern int g_ShotRate;                                       // 0x95b9ec: the frame time of the shots (not defined yet)
extern int g_MenusInit;                                      // 0xa3470c
extern int g_aa7ddc;                                         // 0xaa7ddc (mnupost.cpp)
extern int g_9dae10;                                         // 0x9dae10 (script.cpp)
extern unsigned int g_9dae14;                                // 0x9dae14 (not defined yet)

// 0x4beca0: the loop of the menus from rec: for each record its start
// (+0x20), then the frames until its frame function (+0x24) returns
// nonzero: the time of a frame is measured (1/16 ms, smoothed), the
// frame waits for the next tick when g_a033a4 is set, and the frame
// function runs at each fourth step of 4 ms; +0x28 runs at each step,
// +0x2c draws, +0x30 ends the record. The next record is g_a02254.
// near: registers and the order of the stores (the start is in ebx).
// Wave 4: retail loads g_CurMenu again after the copies to g_Menus.rec
// (`mov g_CurMenu,%eax; test %eax,%eax; mov $0x10,%ebx` at 0x4bed85); ours
// uses rec and makes a copy of the loop head. A test with g_CurMenu
// (0xa02250) and g_a02254 as the first two members of MENUSTACK (one
// global at 0xa02250) gives retail's load and loop (1140 bytes of 1142):
// the three globals are probably one structure. This needs a change of
// menustack.h, which other files use: not done here. After that change
// the differences left are a zero register (ebx; retail has `xor
// %eax,%eax` before the eight stores and `test` for the tests) and the
// registers of t, rate and tick.
#ifndef DFSRC_MODERN
void RunMenus(MENUREC *rec)
{
    unsigned int t;
    unsigned int rate;
    unsigned int k;
    unsigned int f;
    DWORD start;
    DWORD tick;
    DWORD now;
    int done;
    int i;
    int n;

    g_Menus.top = 0;
    g_a02254 = 0;
    g_CurMenu = rec;
    strcpy(g_Menus.rec[0].name, rec->name);
    g_Menus.rec[g_Menus.top].unknown20 = rec->unknown20;
    g_Menus.rec[g_Menus.top].unknown24 = rec->unknown24;
    g_Menus.rec[g_Menus.top].unknown2c = rec->unknown2c;
    g_Menus.rec[g_Menus.top].unknown30 = rec->unknown30;
    strcpy(g_Menus.rec[g_Menus.top].next, rec->next);
    t = 16;
    while (g_CurMenu) {
        done = 0;
        if (g_CurMenu->unknown20) {
            ((void (*)(void))g_CurMenu->unknown20)();
            g_FrameCount = 0;
            g_Unknowna033a0 = 0;
            g_a033a4 = 0;
            g_a033a8 = 0;
            g_a033ac = 0;
            g_a033b0 = 0;
            g_a033b4 = 0;
            g_a033b8 = 0;
            t = 16;
        }
        start = GetTickCount();
        do {
            tick = GetTickCount();
            t += (tick - start) * 16;
            if (t > 8000)
                t = 8000;
            if (g_Unknowna033a0)
                t = g_Unknowna033a0 * 7 + 4 + t >> 3;
            rate = t;
            if (g_95b9e4 && (g_ShotFlags & 2))
                rate = g_ShotRate << 8;
            if (g_MenusInit || g_IsHost && g_Multiplayer)
                g_a033a4 = 1;
            else
                g_a033a4 = 0;
            g_Unknowna033a0 = t;
            if (!g_Unknowna033c0) {
                for (i = 0; rate < (unsigned int)(g_a033a4 << 8); i++) {
                    if (i >= 500)
                        break;
                    Sleep(1);
                    now = GetTickCount();
                    rate += (now - tick) * 16;
                    tick = now;
                }
            }
            if (g_Unknowna033a0)
                rate = g_Unknowna033a0 * 7 + 4 + rate >> 3;
            g_Unknowna033a0 = rate;
            if (g_95b9e4 && (g_ShotFlags & 2))
                g_Unknowna033a0 = g_ShotRate << 8;
            g_a033b4++;
            g_a033b8 += g_Unknowna033a0;
            if (g_Unknowna033a0 > g_FrameMax)
                g_FrameMax = g_Unknowna033a0;
            t = g_FrameMax;
            if (g_Unknowna033a0 < g_FrameMin)
                g_FrameMin = g_Unknowna033a0;
            if (g_a033b8 >= 32000) {
                k = g_FrameMin;
                if (!k)
                    k = 1;
                g_a033a8 = g_a033b4 * 16000 / g_a033b8;
                g_FrameMin = 32000;
                g_FrameMax = 1;
                g_a033b0 = 16000 / k;
                g_a033ac = 16000 / t;
                g_a033b4 = 0;
                g_a033b8 = 0;
            }
            t = g_Unknowna033a0;
            if (!g_CurMenu->unknown24)
                break;
            n = 0;
            g_Unknowna02248 = 0;
            if (g_Unknowna033a0 >> 4 > 3) {
                f = g_FrameCount;
                for (k = g_Unknowna033a0 >> 6; k; k--, f++)
                    if (!(f & 3))
                        n++;
                g_Unknowna02248 = n;
            }
            g_Unknowna03398 = 1;
            g_9dae14 = g_Unknowna033a0;
            start = tick;
            while (!done && (t & ~15) > 0x30) {
                g_9dae10 += 4;
                t -= 0x40;
                if (t <= 0xff && !g_Unknowna033c0)
                    g_Unknowna0224c = 1;
                else
                    g_Unknowna0224c = 0;
                if (!(g_FrameCount & 3)) {
                    done = ((int (*)(void))g_CurMenu->unknown24)();
                    g_Unknowna03398 = 0;
                }
                if (g_CurMenu->unknown28)
                    ((void (*)(void))g_CurMenu->unknown28)();
                g_FrameCount++;
                if (g_Unknowna033c0) {
                    t = 0x100;
                    start = GetTickCount();
                }
            }
            if (!g_a02254) {
                if (!done && g_CurMenu->unknown2c) {
                    g_a033bc = 0;
                    g_CurMenu->unknown2c();
                    if (g_a033bc)
                        start = GetTickCount();
                }
                if (g_aa7ddc) {
                    mnu_Nop();
                    UpdateMusic();
                }
            }
            g_a03390 += GetTickCount() - tick;
        } while (!done);
        if (g_CurMenu->unknown30)
            ((void (*)(void))g_CurMenu->unknown30)();
        g_CurMenu = (MENUREC *)g_a02254;
        g_a02254 = 0;
    }
}
#endif /* !DFSRC_MODERN */

#ifdef DFSRC_MODERN
// The modern build: the same loop with the exact time of the frame
// (timing.c) in place of GetTickCount and the mean of 1/8. The sum of the
// 4 ms steps is the real time at each frame rate; the simulation (the
// frame function at each fourth step, +0x28 at each step) does not change
// with the frame rate. The frame limit (modern.ini) waits before each
// frame, in place of the wait of 16 ms of retail in the menus. A dedicated
// server (no local player) keeps the 16 ms of retail. The controller is
// read once in each frame (xinput.c).
void RunMenus(MENUREC *rec)
{
    unsigned int t;
    unsigned int k;
    unsigned int f;
    DWORD tick;
    int done;
    int i;
    int n;
    int steps;
    int ticks;
    int server;

    g_Menus.top = 0;
    g_a02254 = 0;
    g_CurMenu = rec;
    strcpy(g_Menus.rec[0].name, rec->name);
    g_Menus.rec[g_Menus.top].unknown20 = rec->unknown20;
    g_Menus.rec[g_Menus.top].unknown24 = rec->unknown24;
    g_Menus.rec[g_Menus.top].unknown2c = rec->unknown2c;
    g_Menus.rec[g_Menus.top].unknown30 = rec->unknown30;
    strcpy(g_Menus.rec[g_Menus.top].next, rec->next);
    timing_Init();
    pad_Init();
    t = 16;
    while (g_CurMenu) {
        done = 0;
        if (g_CurMenu->unknown20) {
            ((void (*)(void))g_CurMenu->unknown20)();
            g_FrameCount = 0;
            g_Unknowna033a0 = 0;
            g_a033a4 = 0;
            g_a033a8 = 0;
            g_a033ac = 0;
            g_a033b0 = 0;
            g_a033b4 = 0;
            g_a033b8 = 0;
            t = 16;
        }
        timing_Reset();
        do {
            tick = GetTickCount();
            if (g_MenusInit || g_IsHost && g_Multiplayer)
                g_a033a4 = 1;
            else
                g_a033a4 = 0;
            server = g_IsHost && g_Multiplayer && !g_9f2194 && !g_MenusInit;
            if (!g_Unknowna033c0 && !server)
                timing_Limit(g_MenusInit != 0);
            t += timing_Elapsed16();
            if (!g_Unknowna033c0 && server) {
                for (i = 0; t < (unsigned int)(g_a033a4 << 8) && i < 500; i++) {
                    Sleep(1);
                    t += timing_Elapsed16();
                }
            }
            if (t > 8000)
                t = 8000;
            if (g_95b9e4 && (g_ShotFlags & 2))
                t = g_ShotRate << 8;
            g_Unknowna033a0 = t;
            g_a033b4++;
            g_a033b8 += g_Unknowna033a0;
            if (g_Unknowna033a0 > g_FrameMax)
                g_FrameMax = g_Unknowna033a0;
            t = g_FrameMax;
            if (g_Unknowna033a0 < g_FrameMin)
                g_FrameMin = g_Unknowna033a0;
            if (g_a033b8 >= 32000) {
                k = g_FrameMin;
                if (!k)
                    k = 1;
                g_a033a8 = g_a033b4 * 16000 / g_a033b8;
                g_FrameMin = 32000;
                g_FrameMax = 1;
                g_a033b0 = 16000 / k;
                g_a033ac = 16000 / t;
                g_a033b4 = 0;
                g_a033b8 = 0;
            }
            t = g_Unknowna033a0;
            if (!g_CurMenu->unknown24)
                break;
            n = 0;
            g_Unknowna02248 = 0;
            if (g_Unknowna033a0 >> 4 > 3) {
                f = g_FrameCount;
                for (k = g_Unknowna033a0 >> 6; k; k--, f++)
                    if (!(f & 3))
                        n++;
                g_Unknowna02248 = n;
            }
            pad_Poll(g_CurMenu == &g_GameLoopRec && !menus_Loaded(), n);
            g_Unknowna03398 = 1;
            g_9dae14 = g_Unknowna033a0;
            steps = 0;
            ticks = 0;
            while (!done && (t & ~15) > 0x30) {
                g_9dae10 += 4;
                t -= 0x40;
                if (t <= 0xff && !g_Unknowna033c0)
                    g_Unknowna0224c = 1;
                else
                    g_Unknowna0224c = 0;
                if (!(g_FrameCount & 3)) {
                    done = ((int (*)(void))g_CurMenu->unknown24)();
                    g_Unknowna03398 = 0;
                    ticks++;
                }
                if (g_CurMenu->unknown28)
                    ((void (*)(void))g_CurMenu->unknown28)();
                g_FrameCount++;
                steps++;
                if (g_Unknowna033c0) {
                    t = 0x100;
                    timing_Reset();
                }
            }
            g_DrawTicks += ticks;
            if (!g_a02254) {
                if (!done && g_CurMenu->unknown2c) {
                    g_a033bc = 0;
                    g_CurMenu->unknown2c();
                    g_DrawTicks = 0;
                    // a test (timing.c, DFSRC_TEST_DRAWS): more draws
                    // without a frame of the game between them, as at a
                    // high frame rate
                    for (i = 1; i < g_TestDraws && g_CurMenu == &g_GameLoopRec; i++)
                        g_CurMenu->unknown2c();
                    if (g_a033bc)
                        timing_Reset();
                }
                if (g_aa7ddc) {
                    mnu_Nop();
                    UpdateMusic();
                }
            }
            timing_Frame(steps, ticks);
            g_a03390 += GetTickCount() - tick;
        } while (!done);
        if (g_CurMenu->unknown30)
            ((void (*)(void))g_CurMenu->unknown30)();
        g_CurMenu = (MENUREC *)g_a02254;
        g_a02254 = 0;
    }
}
#endif /* DFSRC_MODERN */

// 0x4bf120: the record rec of the menus goes on the top of their stack
// (at most 50; the last place is written again); it becomes 0xa02254.
// near: retail pushes the saved registers before the call of key_Flush
// (ours after the test of rec; also with SP4). Tried: if (rec) { ... }.
// Wave 6, without result (same code): `goto done`, `while (rec) { ...
// break; }`, `do { if (!rec) break; ... } while (0)`.
void SetGameMenu(MENUREC *rec)
{
    MENUREC *r;

    key_Flush();
    g_a02254 = (DFINT)rec;
    if (!rec)
        return;
    if (g_Menus.top < 49)
        r = &g_Menus.rec[++g_Menus.top];
    else
        r = &g_Menus.rec[g_Menus.top];
    strcpy(r->name, rec->name);
    g_Menus.rec[g_Menus.top].unknown20 = rec->unknown20;
    g_Menus.rec[g_Menus.top].unknown24 = rec->unknown24;
    g_Menus.rec[g_Menus.top].unknown2c = rec->unknown2c;
    g_Menus.rec[g_Menus.top].unknown30 = rec->unknown30;
    strcpy(g_Menus.rec[g_Menus.top].next, rec->next);
}

// 0x4bf250: the record that SetGameMenu set last (its name is first).
char *CurrentMenu(void)
{
    return (char *)g_a02254;
}

// 0x4bf260: the menus go back to the screen name (to the last one
// without a name): the last record before it that is not the current
// one goes on the top again. Without one, the search starts again from
// the top of the stack; the result is the record of the top.
// near: our compiler copies the first step of each of the three loops
// before the loop (retail jumps back to the start of the loop body: the
// loop fact of the 8799 objects, docs/DFBHD.md).
MENUREC *MenuBack(char *name)
{
    int n;

    n = g_Menus.top;
    if (name) {
        g_Menus.top = 0;
        while (_stricmp(g_Menus.rec[g_Menus.top].next, name)) {
            if (g_Menus.top >= n)
                break;
            g_Menus.top++;
        }
        if (g_Menus.top > 0)
            do {
                g_Menus.top--;
                if (g_Menus.ptrs[g_Menus.top] != g_CurMenu)
                    break;
            } while (g_Menus.top >= 0);
        if (g_Menus.top < 0) {
            g_Menus.top = n;
            do {
                g_Menus.top--;
                if (g_Menus.ptrs[g_Menus.top] != g_CurMenu)
                    break;
            } while (g_Menus.top >= 0);
            if (g_Menus.top < 0)
                g_Menus.top = 0;
            else
                SetGameMenu(g_Menus.ptrs[g_Menus.top]);
        } else
            SetGameMenu(g_Menus.ptrs[g_Menus.top]);
    } else {
        g_Menus.top = n;
        do {
                g_Menus.top--;
                if (g_Menus.ptrs[g_Menus.top] != g_CurMenu)
                    break;
            } while (g_Menus.top >= 0);
        if (g_Menus.top < 0)
            g_Menus.top = 0;
        else
            SetGameMenu(g_Menus.ptrs[g_Menus.top]);
    }
    return g_Menus.ptrs[g_Menus.top];
}

// 0x4bf3c0: the value of 0xa03390; it is cleared.
int TakeA03390(void)
{
    int v = g_a03390;

    g_a03390 = 0;
    return v;
}

// 0x4bf3d0: the menus go to the screen name (from the current one).
void ScreenGoto(char *name)
{
    MENUREC rec;

    strcpy(rec.name, g_CurMenu->name);
    rec.unknown20 = g_CurMenu->unknown20;
    rec.unknown24 = g_CurMenu->unknown24;
    rec.unknown2c = g_CurMenu->unknown2c;
    rec.unknown30 = g_CurMenu->unknown30;
    strcpy(rec.next, name);
    screen_Close(g_Menus.rec[g_Menus.top].next);
    SetGameMenu(&rec);
    g_a02254 = 0;
    screen_Open(g_Menus.rec[g_Menus.top].next, 0);
    mnu_SoundNewScreen();
}

// 0x4bf4a0: the menus go back to the screen name.
void ScreenBack(char *name)
{
    screen_Close(g_Menus.rec[g_Menus.top].next);
    MenuBack(name);
    screen_Open(g_Menus.rec[g_Menus.top].next, g_a03394);
    mnu_SoundNewScreen();
}
