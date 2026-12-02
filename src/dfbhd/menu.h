// menu.h -- the menus of the game (package P8, docs/DFBHD.md: menus.cpp,
// mnumulti.cpp, mnusingle.cpp, mnucursor.cpp, keyremap.cpp, mnuopts.cpp,
// mnustats.cpp, mnupost.cpp), built over the menu primitives of the C
// library (nlib.h). Only the fields that the code uses are named; the
// others keep their offsets.

#ifndef MENU_H
#define MENU_H

#include <string.h>
#include <windows.h>
#include "nlib.h"
#include "tokfile.h"
#include "gcolor.h"

// A key of the key map (0x40 bytes; g_KeyDefs, 0xa11760: g_NumKeys of them).
struct KEYDEF {
    short id;                                   // +0x00
    char unknown02[0x04 - 0x02];
    int cmd;                                    // +0x04, the index of the command (KEYCMD)
    unsigned int flags;                         // +0x08
    int order;                                  // +0x0c, in the list; 0 last
    int order2;                                 // +0x10, the order of the command
    short bind[4];                              // +0x14
    char bind1c;                                // +0x1c
    char bind1d;                                // +0x1d
    char name[0x40 - 0x1e];                     // +0x1e
};

// A name of a list of names (0x28 bytes): used, and the name.
struct NAMEITEM {
    char used;
    char name[0x27];
};

// A player (a pilot) of the menus (0x655c bytes; g_Players, 0xa146e8:
// five of them in dfvplr.sav).
struct PLAYER {
    char version[4];                            // +0x0000, "0133"
    char name[0x14 - 0x04];                     // +0x0004
    int unknown14;                              // +0x0014
    char unknown18[0x30 - 0x18];
    int campaign;                               // +0x0030, the campaign of the chooser
    char unknown34[0xb4 - 0x34];
    signed char progress[0x20d4 - 0xb4];        // +0x00b4, of the campaigns
    char macros[10][0x28];                      // +0x20d4, MACRO_0..9
    int unknown2264;                            // +0x2264
    char unknown2268[0x2278 - 0x2268];
    int mpstats[13];                            // +0x2278, of the multiplayer games ([2] a time)
    char unknown22ac[0x23c4 - 0x22ac];
    int unknown23c4;                            // +0x23c4
    int unknown23c8;
    int unknown23cc;                            // +0x23cc
    char unknown23d0[0x23ec - 0x23d0];
    int intro;                                  // +0x23ec, -1: never played
    int unknown23f0;                            // +0x23f0
    int unknown23f4;                            // +0x23f4
    int unknown23f8;                            // +0x23f8
    int unknown23fc;                            // +0x23fc
    int unknown2400;                            // +0x2400
    int unknown2404;                            // +0x2404
    int unknown2408;                            // +0x2408
    int unknown240c;                            // +0x240c
    int unknown2410;                            // +0x2410
    int unknown2414;                            // +0x2414
    int unknown2418;                            // +0x2418
    int unknown241c;
    int unknown2420;                            // +0x2420
    int unknown2424;                            // +0x2424
    char unknown2428[0x2430 - 0x2428];
    int unknown2430;                            // +0x2430
    int unknown2434;                            // +0x2434
    int unknown2438;                            // +0x2438
    int unknown243c;                            // +0x243c
    int unknown2440;                            // +0x2440
    int unknown2444;                            // +0x2444
    int unknown2448;                            // +0x2448
    int unknown244c;                            // +0x244c
    int unknown2450;                            // +0x2450
    int unknown2454;                            // +0x2454
    int unknown2458;                            // +0x2458
    int unknown245c;                            // +0x245c
    int unknown2460;                            // +0x2460
    char loadout[5][0x258];                     // +0x2464
    char unknown301c[0x34cc - 0x301c];
    int numCampaigns;                           // +0x34cc
    char unknown34d0[0x3544 - 0x34d0];
    int unknown3544;                            // +0x3544
    int unknown3548;                            // +0x3548, autocry (0: on)
    char unknown354c[0x35d8 - 0x354c];
    int numKeys;                                // +0x35d8
    KEYDEF keys[190];                           // +0x35dc
};

// The header of a saved game (ReadSaveHeader, 0x428 bytes).
struct SAVEHDR {
    char unknown00[0x20];
    char desc[0x50 - 0x20];                     // +0x20
    int time;                                   // +0x50, in frames (62 a second)
    char unknown54[0x428 - 0x54];
};

// A saved game of the list of the menus (0x730 bytes; g_Saves, 0xa3f688).
struct SAVEGAME {
    char name[0x10c];                           // +0x000, the file
                                                // (+0x104: the campaign, SAVECAMPAIGN)
    unsigned int flags;                         // +0x10c, of a mission: 1, 2
    char unknown110[0x20f - 0x110];
    char desc[0xff];                            // +0x20f
    char brief[0x102];                          // +0x30e, the text of the briefing
    void *image;                                // +0x410
    char text[0x100];                           // +0x414
    char *brief2;                               // +0x514, else this briefing
    int unknown518;
    char loadout[0x710 - 0x51c];                // +0x51c
    int valid;                                  // +0x710
    int selected;                               // +0x714
    int session;                                // +0x718, of a game of the network: its index
    int gametype;                               // +0x71c, of a game of the network
    FILETIME time;                              // +0x720, of its creation
    char unknown728[0x730 - 0x728];
};

#define SAVECAMPAIGN(s) (*(int *)((s)->name + 0x104))

// The record of a mission of a pilot (0x40 bytes, 128 at PLAYER+0xd4,
// PLAYERMISSIONS): its statistics.
struct MISSIONREC {
    unsigned char used;                         // +0x00
    unsigned char unknown01;
    unsigned char unknown02;
    unsigned char unknown03;
    int unknown04;
    short unknown08;
    short unknown0a;
    short unknown0c;
    short unknown0e;
    short unknown10;
    short unknown12;
    unsigned char unknown14;
    unsigned char unknown15;
    short unknown16;
    short unknown18;
    char unknown1a[0x40 - 0x1a];
};
#define PLAYERMISSIONS(p) ((MISSIONREC *)((char *)(p) + 0xd4))

// A weapon of the host's list of the weapons (0x78 bytes; 0x870440).
struct WPNAVAIL {
    int used;
    int unknown04;
    char *name;                                 // +0x08
    char unknown0c[0x78 - 0x0c];
};

// A campaign of the single player game (0x12c bytes; g_Campaigns,
// 0xa35fb8).
struct CAMPAIGN {
    char name[0x20];
    int num;                                    // +0x20
    int needed;                                 // +0x24
    unsigned int flags;                         // +0x28: 1 instant action, 4 last mission, 8 last campaign, 0x10, 0x20, 0x40
    char param1[0x12c - 0x2c];                  // +0x2c
};

// The options (dfv.cfg; g_Options, 0xa341b8, 0x538 bytes). The names
// are those of the keys of the file.
struct OPTIONS {
    int player_index;                           // +0x000
    int unknown004;                             // +0x004
    int play_exit_credits;                      // +0x008
    int version;                                // +0x00c
    int windowed;                               // +0x010
    char unknown014[0x018 - 0x014];
    char hw3d_name[0x20];                   // +0x018
    char hw3d_guid[0x24];                   // +0x038
    unsigned int res512x384 : 1;               // +0x05c, hw3d_res*
    unsigned int res640x480 : 1;
    unsigned int res800x600 : 1;
    unsigned int res1024x768 : 1;
    unsigned int res1280x1024 : 1;
    unsigned int res1600x1200 : 1;
    unsigned int res1920x1440 : 1;
    unsigned int res2048x1536 : 1;
    int hw3d_matchz;                            // +0x060
    int game_res;                               // +0x064
    int bit_depth;                              // +0x068
    char unknown06c[0x070 - 0x06c];
    int disable_vshaders;                       // +0x070
    int disable_pshaders;                       // +0x074
    char unknown078[0x07c - 0x078];
    int no_anim;                                // +0x07c
    float gamma;                                // +0x080
    int unknown084;                             // +0x084
    int window_size;                            // +0x088
    int dual_cpu;                               // +0x08c
    char unknown090[0xec - 0x090];              // +0x090, the caps of the device (GHWCAPS)
    unsigned int aaModes;                       // +0x0ec, the modes of the antialiasing
    int canGamma;                               // +0x0f0
    char unknown0f4[0x100 - 0x0f4];
    int unknown100;                             // +0x100
    int unknown104;                             // +0x104
    char unknown108[0x114 - 0x108];
    int terrain_detail;                         // +0x114
    int object_detail;                          // +0x118
    int texture_res;                            // +0x11c
    int water_quality;                          // +0x120
    int shadow_quality;                         // +0x124
    int particle_density;                       // +0x128
    int antialias_mode;                         // +0x12c
    int foliage;                                // +0x130
    int rotorwash;                              // +0x134
    int grouping;                               // +0x138
    int unknown13c[(0x164 - 0x13c) / 4];        // +0x13c, the limits of the details
    int NoBlood;                                // +0x164
    int NoSmoke;                                // +0x168
    int NoCasings;                              // +0x16c
    int AltLock;                                // +0x170
    int AltLockType;                            // +0x174
    int crosshairs;                             // +0x178
    int showgun;                                // +0x17c
    int picinpic;                               // +0x180
    int preempt_pff;                            // +0x184
    char unknown188[0x18c - 0x188];
    int unknown18c;                             // +0x18c
    int unknown190;                             // +0x190
    int unknown194;                             // +0x194
    int unknown198;                             // +0x198
    int unknown19c;                             // +0x19c
    int map_infrared;                           // +0x1a0
    int map_iff;                                // +0x1a4
    int map_AWAC;                               // +0x1a8
    char unknown1ac[0x1bc - 0x1ac];
    int windows_volume;                         // +0x1bc
    int music_volume;                           // +0x1c0
    int SFXLevel;                               // +0x1c4
    int DialogueLevel;                          // +0x1c8
    int rotor_volume;                           // +0x1cc
    int audio_channels;                         // +0x1d0
    int mp_eula_accepted;                       // +0x1d4
    int mpattrib;                               // +0x1d8
    int mp_gameport;                            // +0x1dc
    int mp_vonport;                             // +0x1e0
    int mp_usealtnwport;                        // +0x1e4
    char host_password[0x11];               // +0x1e8
    char join_password[0x11];               // +0x1f9
    char team_password[0x11];               // +0x20a
    char red_password[0x11];                // +0x21b
    char blue_password[0x11];               // +0x22c
    char yellow_password[0x11];             // +0x23d
    char violet_password[0x11];             // +0x24e
    char game_name[0x20];                   // +0x25f
    char country[0x4];                     // +0x27f
    char phone_number[0x20];                // +0x283
    char internet_address[0x21];            // +0x2a3
    int mp_gametype;                            // +0x2c4
    int maxplayers;                             // +0x2c8
    int dedicated;                              // +0x2cc
    int com_port;                               // +0x2d0
    int baud_rate;                              // +0x2d4
    int max_team_lives;                         // +0x2d8
    int max_kills;                              // +0x2dc
    int startdelay;                             // +0x2e0
    int destroybuild;                           // +0x2e4
    int deathmes;                               // +0x2e8
    int flagreturntime;                         // +0x2ec
    int team_req;                               // +0x2f0
    int replay;                                 // +0x2f4
    int time_limit;                             // +0x2f8
    int koth_limit;                             // +0x2fc
    int timeout;                                // +0x300
    int mp_service;                             // +0x304
    int mp_difficulty;                          // +0x308
    int mp_numteams;                            // +0x30c
    int mp_NoCharAbilities;                     // +0x310
    int mp_NoWeaponRecoil;                      // +0x314
    int mp_NoScopeDrift;                        // +0x318
    int mp_NoCrossHairSpread;                   // +0x31c
    int mp_gpsicons;                            // +0x320
    int mp_wind;                                // +0x324
    int mp_DroppedWeaponDisappear;              // +0x328
    int mp_NoDropWeapons;                       // +0x32c
    int mp_NoRespawnWithPrimary;                // +0x330
    int showtags;                               // +0x334
    int contest;                                // +0x338
    int level_restricted;                       // +0x33c
    int min_level;                              // +0x340
    int max_level;                              // +0x344
    char unknown348[0x34c - 0x348];
    int ping;                                   // +0x34c
    int sendplayerlist;                         // +0x350
    int teamchange_time;                        // +0x354
    char msg[0x18];                         // +0x358
    int hud_color_index;                        // +0x370
    int hud_detail;                             // +0x374
    int whichbrowser;                           // +0x378
    int turbo;                                  // +0x37c
    int mp_verbose;                             // +0x380
    int crosshairs_color;                       // +0x384
    int mp_ServerGamePort;                      // +0x388
    int mp_ClientGamePort;                      // +0x38c
    int allowcustomskins;                       // +0x390
    int hostrequiresnovaworldlogin;             // +0x394
    int oneshotonekill;                         // +0x398
    int fatbullets;                             // +0x39c
    int unknown3a0;                             // +0x3a0
    int nwisptype;                              // +0x3a4
    int lanmode;                                // +0x3a8
    int minping;                                // +0x3ac
    int dominpingcheck;                         // +0x3b0
    int maxping;                                // +0x3b4
    int domaxpingcheck;                         // +0x3b8
    int dirtyupstream;                          // +0x3bc
    int dirtyupstreampost;                      // +0x3c0
    char servermsg[0x80];                   // +0x3c4
    int numallowablefriendlykills;              // +0x444
    int avail[60];                            // +0x448
};

// The header of dfvplr.sav (0x10 bytes).
struct PLAYERHDR {
    unsigned int magic;                         // "FPBC"
    char version[4];                            // +0x04
    unsigned int flags;                         // +0x08
    char unknown0c[4];
};

// A color given by value: GLib2's GColor (gcolor.h).
typedef GColor MCOLOR;

// GLib2 (glib.h, C++ linkage).
void Ghw_SetBackColor(MCOLOR c);                             // 0x5a9d00
void Ghw_SetBlendMode(DWORD mode);                           // 0x5aabf0
void Ghw_SetE9eeb8(int a, int b);                            // 0x5ab250
struct GHWCAPS;
void Ghw_GetDeviceCaps(GHWCAPS *caps);                       // 0x5a9210
void Ghw_SetGammaRamp(float gamma);                          // 0x5ab270
int Ghw_TestDevice();                                        // 0x5a9410
int Ghw_BeginScene();                                        // 0x5a9690
int Ghw_EndScene();                                          // 0x5a96e0
int Ghw_Present();                                           // 0x5a9760
void Ghw_SetClearColor(GColor c);                            // 0x5a9d10
void Ghw_SetClearZ(float z);                                 // 0x5a9d40
void Ghw_Clear(RECT *r, int flags);                          // 0x5a9dd0

extern "C" {
// mnumain.cpp
int Unknown4de010(char *name);                               // 0x4de010 (startup.h)
void mp_joingame(BUTTONPRIM *b, int state);                  // 0x4de140
void searchgames(BUTTONPRIM *b, int state);                  // 0x4de340
void hostgame_OptionTab(BUTTONPRIM *b, int state);           // 0x4dd830
int Unknown4df180(unsigned int mask);                        // 0x4df180 (mnusingle.cpp)
// menus.cpp
void CopyString(char *dst, char *src, int size);             // 0x4d7590
char **GetText(TEXTRES *res, char *label, char *name);       // 0x4d75d0
void menus_Init(void);                                       // 0x4d7620
int menus_Load(void);                                        // 0x4d77f0
void menus_Free(void);                                       // 0x4d78c0
void SaveOptions(void);                                      // 0x4d7900
void ResetOptions(void);                                     // 0x4d8400
void LoadOptions(void);                                      // 0x4d87d0
void CheckOptions(void);                                     // 0x4d8830
int ParseOptions2(TOKENS *t, int line);                      // 0x4d8970
int ParseOptions(TOKENS *t, int line);                       // 0x4d8c30
void SavePlayers(void);                                      // 0x4da140
void InitPlayer(PLAYER *p, char *loadout);                   // 0x4da1d0
void SetNames(NAMEITEM *list, char *names);                  // 0x4da470
void MergeKeys(KEYDEF *dst, KEYDEF *src, int n);             // 0x4da4d0
void LoadPlayers(void);                                      // 0x4da560
void SetResolutions(void);                                   // 0x4dbc10
void menus_Unknown4dbcc0(void);                              // 0x4dbcc0
void menus_Unknown4dbcd0(void);                              // 0x4dbcd0
void menus_Start(void);                                      // 0x4dbce0

// mnumulti.cpp
void menus_TextDone(void);                                   // 0x4dccc0

// The other menu files.
void menus_Sound(char *name, char *bank);                    // 0x4e92f0
void menus_StopSound(void);                                  // 0x4e92e0
void menus_Unknown4e92a0(void);                              // 0x4e92a0
void Unknown4e7730(void);                                    // 0x4e7730
void PlayMovie(char *name);                                  // 0x4e6890

// mnumain.cpp
int menus_Pump(void);                                        // 0x4dc0e0
void menus_Unknown4dc140(void);                              // 0x4dc140
void menus_Unknown4dc160(void);                              // 0x4dc160
void menus_End(void);                                        // 0x4dc1a0
void menus_LoadMenu(char *file, void (*init)(void));         // 0x4dc1f0
void menus_FreeMenu(void);                                   // 0x4dc280
int menus_Loaded(void);                                      // 0x4dc2b0
int change_screen(BUTTONPRIM *b, int state);                 // 0x4dc2c0
void mp_change_screen(BUTTONPRIM *b, int state);             // 0x4dc350
void menus_Back(BUTTONPRIM *b, int state);                   // 0x4dc3e0
void menus_BackNR(BUTTONPRIM *b, int state);                 // 0x4dc430
void menus_accept(BUTTONPRIM *b, int state);                 // 0x4dc450
void menus_exit(BUTTONPRIM *b, int state);                   // 0x4dc4e0
int RunProcess(char *cmd, int wait, DWORD *exit, char *log);  // 0x4dc500
void update_game(BUTTONPRIM *b, int state);                  // 0x4dc610
int loadgame_slct(BUTTONPRIM *b, int state);                 // 0x4dc690
void loadgame_del(BUTTONPRIM *b, int state);                 // 0x4dc740
void initloadgame(void);                                     // 0x4dc7e0
int FindSaves(void);                                         // 0x4dc940
void SortSaves(int n);                                       // 0x4dca20
void loadgame_play(BUTTONPRIM *b, int state);                // 0x4dcac0
void SetGameOptions(void);                                   // 0x4dcbd0
void textentry(BUTTONPRIM *b, int state);                    // 0x4dccd0
void PostAccept(BUTTONPRIM *b, int state);                   // 0x4dcd50
int hostgame_use_stat_srvr(BUTTONPRIM *b, int state);        // 0x4dcd90
int menus_disable(BUTTONPRIM *b);                            // 0x4dcdc0
int EulaLine(TOKENS *t, int line);                           // 0x4dcde0
void splash_init(SCREENITEM *s);                             // 0x4dce40
void initEULA(SCREENITEM *s);                                // 0x4dce80
void eula_accept(BUTTONPRIM *b, int state);                  // 0x4dcef0
void EULA_DN(BUTTONPRIM *b, int state);                      // 0x4dcf20
int scroll_EULA(SCROLLPRIM *s, int pos);                     // 0x4dcf40
void initmp(void);                                           // 0x4dd010
void hostgame_inc_players(BUTTONPRIM *b, int state);         // 0x4dd0c0
void hostsrvplay(BUTTONPRIM *b, int state);                  // 0x4ddab0
void hostslcttype_up(BUTTONPRIM *b, int state);              // 0x4ddaf0
void connecttype(BUTTONPRIM *b, int state);                  // 0x4ddc20
void select_team(BUTTONPRIM *b, int state);                  // 0x4ddcc0
void menus_StopNetwork(void);                                // 0x4de810
int menus_JoinSelected(BUTTONPRIM *b, int state);            // 0x4de860
void uninitmp(SCREENITEM *s);                                // 0x4dea10
void inithostgame(SCREENITEM *s);                            // 0x4dea80
void ScrollListDown(BUTTONPRIM *b, int state);               // 0x4dec70
int mpgame_scroll(SCROLLPRIM *s, int pos);                   // 0x4decb0
void hostgame_WeapDn(BUTTONPRIM *b, int state);              // 0x4def40
int hostgame_weap_scroll(SCROLLPRIM *s, int pos);            // 0x4def60
int set_replay(BUTTONPRIM *b, int state);                    // 0x4defb0
int set_delay(BUTTONPRIM *b, int state);                     // 0x4df040
int hostgame_SelMisson(BUTTONPRIM *b, int state);            // 0x4df0d0
void Unknown4df630(void);                                    // 0x4df630

// mnusingle.cpp
void hostgame_diff(BUTTONPRIM *b, int state);                // 0x4df740
void hostgame_nw_login(BUTTONPRIM *b, int state);            // 0x4df7c0
void hostgame_skins(BUTTONPRIM *b, int state);               // 0x4df800
void hostgame_internet_speed(BUTTONPRIM *b, int state);      // 0x4df840
void menus_Backmp(BUTTONPRIM *b, int state);                 // 0x4df8d0
int CampaignsOpen(void);                                     // 0x4df900
void briefing_adjust(BUTTONPRIM *b, int state);              // 0x4df9a0
int briefing_scroll(SCROLLPRIM *s, int pos);                 // 0x4dfa00
int misScroll_camp(SCROLLPRIM *s, int pos);                  // 0x4dfa80
int misScroll_ia(SCROLLPRIM *s, int pos);                    // 0x4dfaf0
int misScroll(SCROLLPRIM *s, int pos);                       // 0x4dfb60
void misScrollDown_camp(BUTTONPRIM *b, int state);           // 0x4dfbb0
void misScrollDown_ia(BUTTONPRIM *b, int state);             // 0x4dfc00
void misScrollDown(BUTTONPRIM *b, int state);                // 0x4dfc50
void SetMission(BUTTONPRIM *b, int state, int *pos, int kind); // 0x4dfca0
void SetMission_camp(BUTTONPRIM *b, int state);              // 0x4dfec0
void SetMission_ia(BUTTONPRIM *b, int state);                // 0x4dfee0
void MissionHover(BUTTONPRIM *b, int state, int *pos, int kind); // 0x4e0010
void MissionHoverIn_camp(BUTTONPRIM *b, int state);          // 0x4e02c0
void MissionHoverIn_ia(BUTTONPRIM *b, int state);            // 0x4e02e0
void MissionHoverIn(BUTTONPRIM *b, int state);               // 0x4e0300
void newgame_HoverOut(BUTTONPRIM *b, int state);             // 0x4e0320
void SP_changeloadout(BUTTONPRIM *b, int state);             // 0x4e0480
void mis_UseDefaultLoadout(BUTTONPRIM *b, int state);        // 0x4e04d0
void loadsavedgame(BUTTONPRIM *b, int state);                // 0x4e0560
void newgame_PreStartJump(BUTTONPRIM *b, int state);         // 0x4e05a0
int Unknown4e08d0(int a);                                    // 0x4e08d0: the missions, their count
void initnewgame(SCREENITEM *s);                             // 0x4e1220
void uninitnewgame(void);                                    // 0x4e14a0
void newgame_LoadGame(BUTTONPRIM *b, int state);             // 0x4e14f0
void exitLoadGameSP(void);                                   // 0x4e1540
void initLoadGameSP(SCREENITEM *s);                          // 0x4e1570
void SlotLabel(int player, int slot, char *out);             // 0x4e16b0
void SetLoadGame(BUTTONPRIM *b, int state);                  // 0x4e17a0
void loadgame_Start(BUTTONPRIM *b, int state);               // 0x4e1870
void loadgame_image(BUTTONPRIM *b, int state);               // 0x4e1930
void menus_backloadout(BUTTONPRIM *b, int state);            // 0x4e19e0
void newgame_Start(BUTTONPRIM *b, int state);                // 0x4e0370
void SaveGameName(int player, char *dir, int slot, char *file); // 0x4721d0
void MenuBack(char *name);                                   // 0x4bf260 (dbf.cpp)
void Unknown4e1180(char *loadout);                           // 0x4e1180
void SetLoadout(char *loadout);                           // 0x45eb10

// mnucursor.cpp
void browse_Unknown4e1a60(void);                             // 0x4e1a60
void browse_Unknown4e1a70(void);                             // 0x4e1a70
void browse_SetCursor(int type);                                  // 0x4e1a90
void browse_ResetCursor(void);                                  // 0x4e1ae0
int browse_UpdateImage(void);                                // 0x4e1af0
int MSense_slider(SCROLLPRIM *s, int pos);                   // 0x4e2730
void MSense_up(BUTTONPRIM *b, int state);                    // 0x4e27b0
int SMSense_slider(SCROLLPRIM *s, int pos);                  // 0x4e2800
void SMSense_up(BUTTONPRIM *b, int state);                   // 0x4e2880
int browse_Key(int key);                                     // 0x4e21a0
void uninitibrowse(void);                                    // 0x4e2580
void browse_Mouse(UINT event, int buttons);                  // 0x4e2610
void Unknown56f19c(void *pixels);                            // 0x56f19c

// keyremap.cpp
void Unknown4e39e0(int pos, char *name);                     // 0x4e39e0
void WriteKeyList(void);                                     // 0x4e43d0
void LoadKeyDefs(void);                                      // 0x4e45c0
void Key_default(BUTTONPRIM *b, int state);                  // 0x4e47b0
int keylist_scroll(SCROLLPRIM *s, int pos);                  // 0x4e3420
void Key_listDOWN(BUTTONPRIM *b, int state);                 // 0x4e3490
void Unknown4e3e40(int pos, char *name);                     // 0x4e3e40
int playcreditsnow(BUTTONPRIM *b, int state);                // 0x4e6ae0
void slip_control(BUTTONPRIM *b, int state);                 // 0x4e6600
void limit_cyclic(BUTTONPRIM *b, int state);                 // 0x4e66a0
void rotor_damage(BUTTONPRIM *b, int state);                 // 0x4e6740
int Maplist_scroll(SCROLLPRIM *s, int pos);                  // 0x4e4f70
void Map_listUP(BUTTONPRIM *b, int state);                   // 0x4e4fd0
int MainVol_slider(SCROLLPRIM *s, int pos);                  // 0x4e5020
void Main_Volup(BUTTONPRIM *b, int state);                   // 0x4e5050
int FxVol_slider(SCROLLPRIM *s, int pos);                    // 0x4e5090
void FxVolup(BUTTONPRIM *b, int state);                      // 0x4e50c0
int MusVol_slider(SCROLLPRIM *s, int pos);                   // 0x4e5100
void MusVolup(BUTTONPRIM *b, int state);                     // 0x4e5140
int DialVol_slider(SCROLLPRIM *s, int pos);                  // 0x4e5190
void DialVolup(BUTTONPRIM *b, int state);                    // 0x4e51c0
int RotorVol_slider(SCROLLPRIM *s, int pos);                 // 0x4e5200
void RotorVolup(BUTTONPRIM *b, int state);                   // 0x4e5270
void SetMusicVolume(int volume);                             // 0x561110
int mouseonoff(BUTTONPRIM *b, int state);                    // 0x4e59e0
int joystickonoff(BUTTONPRIM *b, int state);                 // 0x4e5a10
void flipmouse(BUTTONPRIM *b, int state);                    // 0x4e5a70
void wdmsound(BUTTONPRIM *b, int state);                     // 0x4e5ab0
void flipjoystick(BUTTONPRIM *b, int state);                 // 0x4e5b30
int altaslagl(BUTTONPRIM *b, int state);                     // 0x4e6580
int altlckonoff(BUTTONPRIM *b, int state);                   // 0x4e65c0
int playintro(BUTTONPRIM *b, int state);                     // 0x4e6920
int playcredits(BUTTONPRIM *b, int state);                   // 0x4e6960
int Gamma_slider(SCROLLPRIM *s, int pos);                    // 0x4e6e40
void CB_Gamma(BUTTONPRIM *b, int state);                     // 0x4e6ee0
void CB_TerrainDetail(BUTTONPRIM *b, int state);             // 0x4e6f50
void CB_ObjectDetail(BUTTONPRIM *b, int state);              // 0x4e6fc0
void CB_TextureQuality(BUTTONPRIM *b, int state);            // 0x4e7030
void CB_WaterQuality(BUTTONPRIM *b, int state);              // 0x4e70b0
void CB_ShadowQuality(BUTTONPRIM *b, int state);             // 0x4e7130
void CB_ParticleDensity(BUTTONPRIM *b, int state);           // 0x4e71a0
void Unknown56f1a2(int a);                                   // 0x56f1a2
void Unknown56f1ba(int key);                                 // 0x56f1ba
void Unknown56f1c0(int c);                                   // 0x56f1c0
void Unknown56f1c6(int key);                                 // 0x56f1c6
void Unknown56f1d2(int which, void (*fn)(void));             // 0x56f1d2
void Unknown56f1de(void);                                    // 0x56f1de
void Unknown56f1e4(int x, int y, int flags);                 // 0x56f1e4
int GImage_CreateFrames(void *img, void *data, int width, int height,
                        int frameHeight, int format, unsigned long flags); // 0x5acf30
void Unknown4e1020(int a, char *name, int c);                // 0x4e1020
int ReadSaveHeader(char *file, void *hdr);                   // 0x43c150
void Unknown4b8fb0(void);                                    // 0x4b8fb0
void ApplyServerOptions(void);                               // 0x4265b0
void Unknown4e29c0(void);                                    // 0x4e29c0
void Unknown45e100(void);                                    // 0x45e100
int Unknown431a00(int isp, int a, int dedicated);            // 0x431a00
int ParseFile(char *file, PARSEFN fn, int magic);            // 0x4c6230
void ServerReport(int a);                                   // 0x4ad230
void ServerShutdown(void);                                   // 0x4a4530 (srvgame.cpp)
void Unknown4a49b0(void);                                    // 0x4a49b0
void CloseClient(void);                                      // 0x425a30
void InitClient(void);                                       // 0x4258d0
void Unknown4e9290(int game);                                // 0x4e9290

// The other packages.
void SetGameMenu(char *name);                                // 0x4bf120
void ScreenGoto(char *name);                                 // 0x4bf3d0
void ScreenBack(char *name);                                 // 0x4bf4a0
void Unknown4628b0(void);                                    // 0x4628b0
void credits_Unknown4d6e80(void);                            // 0x4d6e80
int credits_Unknown4d6eb0(void);                             // 0x4d6eb0
void credits_Unknown4d6ed0(void);                            // 0x4d6ed0
void menus_SetVideo(void);                                   // 0x4e6b10
void Unknown4ea490(void);                                    // 0x4ea490
void Unknown4ea4f0(void);                                    // 0x4ea4f0
int Unknown4ea530(void);                                     // 0x4ea530
void Unknown50c950(void);                                    // 0x50c950
void Unknown50c9a0(void);                                    // 0x50c9a0
void Unknown4f90c0(int size);                                // 0x4f90c0
void SetGameFog(int a, int b, int c);                     // 0x4fc100
void InitLights(void);                                    // 0x50c7f0
void FreeLights(void);                                    // 0x50c8c0
void Unknown4d66d0(void);                                    // 0x4d66d0
void Unknown4d66f0(void);                                    // 0x4d66f0
void Unknown4f9910(void);                                    // 0x4f9910
void Unknown467ca0(void *p);                                 // 0x467ca0
}

// menus.cpp
extern OPTIONS g_Options;                                    // 0xa341b8
extern TEXTRES *g_GameText;                                  // 0xa146e0
extern PLAYER g_Players[5];                                  // 0xa146e8
extern int g_NumKeys;                                        // 0xa11758
extern KEYDEF g_KeyDefs[190];                                   // 0xa11760
extern char *g_UnknownText;                                       // 0xa346f8
extern int g_MenusInit;                                      // 0xa3470c
extern HANDLE g_MenuMutex;                                   // 0xa3471c
extern PLAYER *g_Pilot;                                      // 0xa34828


// The text buffers of the screens (menus_Start).
extern int g_a35580;                                         // 0xa35580
extern int g_a03388;                                         // 0xa03388
extern int g_af65550;                                        // 0xf65550
extern int g_a35378;                                         // 0xa35378
extern char g_PilotName[0x10];                               // 0xa352f8
extern char g_VersionText[0x20];                             // 0x95bb4c
extern char *g_GameStatus;                                   // 0xaa7a74
extern char g_HostStatus[0x80];                              // 0xa3576c
extern char g_PlayerLimit[8];                                // 0xa35648
extern char g_RecMaxPL[0x80];                                // 0xa35598
extern char g_TimeLimit[0x20];                               // 0xa3574c
extern char g_RespawnTime[0x20];                             // 0xa3572c
extern char g_ScoreLimit[8];                                 // 0xa356d8
extern char g_FFKills[0x20];                                 // 0xa35624
extern char g_SPLoadoutPrimary[0x80];                        // 0xa3f600
extern char g_SPLoadoutSecondary[0x80];                      // 0xa35804
extern char g_SPLoadoutAccessory[0x80];                      // 0xa78e90
extern char g_LOPrimary[0x80];                               // 0x8702a0
extern char g_LOSecondary[0x80];                             // 0x8720c4
extern char g_LOAccessory[0x80];                             // 0x870220
extern char g_LOPrimaryDesc[0x80];                           // 0x8703a0
extern char g_LOSecondaryDesc[0x80];                         // 0x870320
extern char g_LOAccessoryDesc[0x80];                         // 0x8700a8
extern char g_MaxSavesAvail[0x80];                           // 0x872044
extern char g_SearchStat[0x80];                              // 0xa35658
extern int g_a34714;                                         // 0xa34714
extern int g_a34718;                                         // 0xa34718
extern int g_a0338c;                                         // 0xa0338c
extern char g_Screens0[][0x54];                              // 0xa02354
extern int g_a34708;                                         // 0xa34708
extern int g_a34710;                                         // 0xa34710
extern int g_ResAvail[11];                                   // 0x95b858, the resolutions of the device
void PlayBink(char *path);                                   // 0x4d6750 (credits.cpp)
extern int g_a34720;                                         // 0xa34720
extern int g_a35594;                                         // 0xa35594
extern int g_GameState;                                      // 0x9f3704
extern int g_a11728;                                         // 0xa11728
extern int g_ScreenW;                                        // 0x95b8ac
extern int g_ScreenH;                                        // 0x95b8b0
extern float g_Gamma;                                        // 0x95b8c0
extern BUTTONCB g_MenuCallbacks[];                           // 0x644510
extern SAVEGAME g_Saves[128];                                // 0xa3f688
extern int g_NumSaves;                                       // 0xa3483c
extern int g_a34840;                                         // 0xa34840
extern int g_a03394;                                         // 0xa03394
extern int g_a357ec;                                         // 0xa357ec
extern int g_a78e8c;                                         // 0xa78e8c
extern int g_aa7a40;                                         // 0xaa7a40
extern TEXTRES *g_ErrText;                                   // 0x95b8d0
extern int g_NumWpnAvail;                                    // 0x870128
extern WPNAVAIL g_WpnAvail[];                                // 0x870440
extern SCROLLPRIM *g_a35644;                                 // 0xa35644
extern char g_a34850[];                                      // 0xa34850
extern char g_a356ec[];                                      // 0xa356ec
extern int g_a78e88;                                         // 0xa78e88
extern CAMPAIGN g_Campaigns[];                               // 0xa35fb8
extern int g_a3484c;                                         // 0xa3484c
extern int g_a348d4;                                         // 0xa348d4
extern int g_a3f5fc;                                         // 0xa3f5fc
extern int g_a35800;                                         // 0xa35800
extern SAVEGAME *g_CurMission;                               // 0xa3f680
extern int g_a35fb4;                                         // 0xa35fb4
extern IMAGEPRIM g_SlotImages[9];                            // 0xa35888
extern int g_a35884;                                         // 0xa35884
extern char g_9f1f62[];                                      // 0x9f1f62
extern int g_LoadoutPrimary;                                 // 0x872040
extern int g_LoadoutSecondary;                               // 0x87012c
extern int g_LoadoutAccessory;                               // 0x8700a0
extern char g_a3537c[];                                      // 0xa3537c
extern int g_a78f9c;                                         // 0xa78f9c
extern int g_a78fa0;                                         // 0xa78fa0
extern void *g_BrowsePixels;                                 // 0xa78f40
extern BUTTONPRIM *g_BrowseButton;                           // 0xa78f44
extern int g_BrowseW;                                        // 0xa78f50
extern int g_BrowseH;                                        // 0xa78f54
extern int g_BrowseX;                                        // 0xa78f48
extern int g_BrowseY;                                        // 0xa78f4c
extern unsigned int g_BrowseShift;                           // 0xa78f1c
extern unsigned int g_a78f18;                                // 0xa78f18
extern int g_a78f28;                                         // 0xa78f28
extern int g_a8703c;                                         // 0xa8703c
extern int g_a78fb4;                                         // 0xa78fb4, the device of the remap
extern int g_a78fa8;                                         // 0xa78fa8
extern int g_a87040;                                         // 0xa87040, the version line of userdef.key was read
extern "C" int HexValue(char *s);                            // 0x4c6090 (tokfile.cpp)
extern int g_a78fbc;                                         // 0xa78fbc
extern int g_a78fc0;                                         // 0xa78fc0
void Unknown4e37e0(void);                                    // 0x4e37e0
int Unknown4e34e0(void);                                     // 0x4e34e0
extern int g_a87034;                                         // 0xa87034
extern int g_a87038;                                         // 0xa87038
extern char g_a78ff0[];                                      // 0xa78ff0
extern char g_HaveJoyAxis0;                                  // 0xe93730
extern char g_HaveJoyAxis1;                                  // 0xe93731
extern char g_HaveJoyAxis2;                                  // 0xe93732
extern char g_HaveJoyFF;                                     // 0xe93737

#endif
