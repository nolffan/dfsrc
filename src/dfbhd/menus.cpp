// menus.cpp -- the menus of the game: the start and the end of the menus
// (dfvmenus.mnu and the table of the callbacks), the texts of game.bin,
// the options (dfv.cfg) and the players (dfvplr.sav).
// Reconstructed for dfsrc from dfbhd.exe (0x4d7590..). The name of the
// file is ours. It starts at 0x4d7590: GetText (0x4d75d0) and CopyString
// (0x4d7590) are inlined into InitPlayer (0x4da1d0), and SavePlayers
// (0x4da140) into menus_Init (0x4d7620); "??%s??" (0x646898) is the first
// literal of the file.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "tokfile.h"
#include "menu.h"
#include "display.h"

extern "C" int ParseTextFile(char *file, PARSEFN fn);       // 0x4c63f0
extern "C" int FindLoadout(char *name);                    // 0x45eac0
extern "C" void StrCopy(char *dst, char *src, int size);     // 0x446ed0

extern int g_VideoMem;                                       // 0x95b83c
extern int g_VideoCard;                                      // 0x95b84c
extern char g_HaveFgn2;                                      // 0x9f2f0c
extern char *g_a63b61c;                                      // 0x63b61c (main.cpp)

// The callbacks of the menus (C++ linkage: their files define them so).
struct BUTTONPRIM;
struct SCREENITEM;
void CB_BitDepth(BUTTONPRIM *b, int a);                      // 0x4e6da0
void CB_FSAntiAlias(BUTTONPRIM *b, int a);                   // 0x4e6ca0
int CB_Resolution(BUTTONPRIM *b, int a);                     // 0x4e6c20
void SetCampaign_chooser(BUTTONPRIM *b, int a);              // 0x4dff00
void autocry(BUTTONPRIM *b, int a);                          // 0x4e7d40
void autoreload(BUTTONPRIM *b, int a);                       // 0x4e7ce0
int change_player(BUTTONPRIM *b, int a);                     // 0x4e7920
extern "C" void changecharacter(BUTTONPRIM *b, int a);                  // 0x4e77b0
void changeface(BUTTONPRIM *b, int a);                       // 0x4e7820
void changeloadout(BUTTONPRIM *b, int a);                    // 0x4e7da0
void delete_player(BUTTONPRIM *b, int a);                    // 0x4e7bc0
void difficulty(BUTTONPRIM *b, int a);                       // 0x4e67e0
void flight_control(BUTTONPRIM *b, int a);                   // 0x4e5bd0
void flightctrl_set(BUTTONPRIM *b, int a);                   // 0x4e5710
void hat_switch(BUTTONPRIM *b, int a);                       // 0x4e6460
void hostgame_weapavail(BUTTONPRIM *b, int a);               // 0x4dedb0
void initChangePlayer(SCREENITEM *item);                     // 0x4e76c0
void initPreGame(void);                                      // 0x4e9040
int initkeyremap(SCREENITEM *item);                          // 0x4e3780
int joingame_slct(BUTTONPRIM *b, int a);                     // 0x4de930
void joyforcefeedback(BUTTONPRIM *b, int a);                 // 0x4e6140
void mix_fantail(BUTTONPRIM *b, int a);                      // 0x4e6220
void pchange_screen(BUTTONPRIM *b, int a);                   // 0x4e7c70
int play_bink_now(BUTTONPRIM *b, int a);                     // 0x4e69a0
void preAccept(BUTTONPRIM *b, int a);                        // 0x4e8f90
void pumpPreGame(void);                                      // 0x4e8ff0
void pumpmpgamesearch(void);                                 // 0x4de530
void render_wep(void);                                       // 0x4ea460
void reverse_rudder(BUTTONPRIM *b, int a);                   // 0x4e6090
void reverse_throttle(BUTTONPRIM *b, int a);                 // 0x4e5f30
void rudderonoff(BUTTONPRIM *b, int a);                      // 0x4e5fe0
int select_control(BUTTONPRIM *b, int a);                    // 0x4e28d0
void starthosting(BUTTONPRIM *b, int a);                     // 0x4ddd60
void target_device(BUTTONPRIM *b, int a);                    // 0x4e5d90
void target_friendlies(BUTTONPRIM *b, int a);                // 0x4e64e0
void targeting_set(BUTTONPRIM *b, int a);                    // 0x4e5930
void throttleonoff(BUTTONPRIM *b, int a);                    // 0x4e5e50
void view_set(BUTTONPRIM *b, int a);                         // 0x4e5820
void wd_charactertypechange(BUTTONPRIM *b, int a);           // 0x4ea250
void wd_cs_grenade(BUTTONPRIM *b, unsigned int a);           // 0x4ea1b0
void wd_primary_wep_change(BUTTONPRIM *b, int a);            // 0x4ea2a0

// The callbacks of other files with C linkage that menu.h does not declare.
extern "C" {
void StartMenuGame(char *mission);                           // 0x4d6da0 (credits.cpp)
void dplay_Nop(void);                                        // 0x5382e0
void LoadoutMenuStart(void);                                 // 0x45f230 (loadout.cpp)
void ClassLoadout(void);                                     // 0x45f2e0
void LoadoutPrimary(BUTTONPRIM *b, int dir);                 // 0x45f510
void LoadoutSecondary(BUTTONPRIM *b, int dir);               // 0x45f530
void LoadoutItem(BUTTONPRIM *b, int dir);                    // 0x45f550
void LoadoutButtonName(BUTTONPRIM *b);                       // 0x45f570
void LoadoutFromMission(BUTTONPRIM *b, int state);           // 0x45f5c0
void LoadoutClass(BUTTONPRIM *b, int state);                 // 0x45f660
int TerrainRay(struct VECTOR *a, struct VECTOR *dir, int len);// 0x543320 (folded: returns 1)
void credits_init(void);                                     // 0x4d73e0 (credits.cpp)
void credits_back(BUTTONPRIM *b, int state);                 // 0x4d7500
void credits_render(void);                                   // 0x4d73f0
void FreeMenuModel(char *name);                              // 0x4d65b0 (menuctrl.cpp)
}

// The callbacks that no file defines yet (the code at their addresses
// serves several buttons: the data of the entry tells which).
extern "C" {
int hostgame_inc(BUTTONPRIM *b, int a);                      // 0x4dd1b0
int init_3di(BUTTONPRIM *b, int a);                          // 0x4d5ea0
int pumpctrlremap(BUTTONPRIM *b, int a);                     // 0x4e2a40
int render_3di(BUTTONPRIM *b, int a);                        // 0x4d57f0
extern "C++" void wd_accept(BUTTONPRIM *b, int a);                         // 0x4e99f0
}

// The table of the callbacks of the menus (227 entries, the last one
// empty): dfvmenus.mnu names a callback, menus_Init finds it here. Retail
// folds the identical functions into one (0x5382e0 is an empty function,
// 0x543320 returns 1): an entry gives a function of ours with the same
// code.
// DFSRC_LC: dfbhdlc.exe cannot host a game and has no campaigns and no
// browser. Its table does not have the callbacks of some of the host
// options; for the other ones of those it has menus_disable (LC_OFF) or a
// function that returns 0 (LC_ZERO).
#ifdef DFSRC_LC
extern "C" int Nop44dbe0(void);                              // (folded.cpp)
#define LC_OFF(f) menus_disable
#define LC_ZERO(f) Nop44dbe0
#else
#define LC_OFF(f) f
#define LC_ZERO(f) f
#endif
BUTTONCB g_MenuCallbacks[] = {
    { "disable", (BUTTONFUNC)menus_disable, 0 },             // 0x4dcdc0
    { "initbms", (BUTTONFUNC)StartMenuGame, 0 },             // 0x4d6da0
    { "initcine", (BUTTONFUNC)dplay_Nop, 0 },                // 0x5382e0
    { "initloadgame", (BUTTONFUNC)initloadgame, 0 },         // 0x4dc7e0
    { "change_screen", (BUTTONFUNC)change_screen, 1 },       // 0x4dc2c0
    { "pchange_screen", (BUTTONFUNC)pchange_screen, 1 },     // 0x4e7c70
    { "menus_Back", (BUTTONFUNC)menus_Back, 1 },             // 0x4dc3e0
    { "menus_backloadout", (BUTTONFUNC)menus_backloadout, 1 }, // 0x4e19e0
    { "menus_BackNR", (BUTTONFUNC)menus_BackNR, 1 },         // 0x4dc430
    { "menus_Backmp", (BUTTONFUNC)menus_Backmp, 1 },         // 0x4df8d0
    { "menus_exit", (BUTTONFUNC)menus_exit, 1 },             // 0x4dc4e0
    { "menus_BackAccept", (BUTTONFUNC)menus_accept, 1 },     // 0x4dc450
    { "menus_accept", (BUTTONFUNC)menus_accept, 1 },         // 0x4dc450
    { "loadgame_slct", (BUTTONFUNC)loadgame_slct, 3 },       // 0x4dc690
    { "loadgame_del", (BUTTONFUNC)loadgame_del, 1 },         // 0x4dc740
    { "loadgame_play", (BUTTONFUNC)loadgame_play, 1 },       // 0x4dcac0
    { "update_game", (BUTTONFUNC)update_game, 1 },           // 0x4dc610
    { "initSP", (BUTTONFUNC)LC_ZERO(initnewgame), 0 },       // 0x4e1220
    { "uninitnewgame", (BUTTONFUNC)LC_ZERO(uninitnewgame), 0 }, // 0x4e14a0
    { "newgame_LoadGame", (BUTTONFUNC)newgame_LoadGame, 1 }, // 0x4e14f0
    { "briefing_scroll", (BUTTONFUNC)briefing_scroll, 1 },   // 0x4dfa00
    { "briefing_adjust", (BUTTONFUNC)briefing_adjust, 1 },   // 0x4df9a0
    { "misScrollUp_ia", (BUTTONFUNC)misScrollDown_ia, -1 },  // 0x4dfc00
    { "misScrollUp_camp", (BUTTONFUNC)misScrollDown_camp, -1 }, // 0x4dfbb0
    { "misScrollUp", (BUTTONFUNC)misScrollDown, -1 },        // 0x4dfc50
    { "misScrollDown_ia", (BUTTONFUNC)misScrollDown_ia, 1 }, // 0x4dfc00
    { "misScrollDown_camp", (BUTTONFUNC)misScrollDown_camp, 1 }, // 0x4dfbb0
    { "misScrollDown", (BUTTONFUNC)misScrollDown, 1 },       // 0x4dfc50
    { "misScroll_ia", (BUTTONFUNC)misScroll_ia, 1 },         // 0x4dfaf0
    { "misScroll_camp", (BUTTONFUNC)misScroll_camp, 1 },     // 0x4dfa80
    { "misScroll", (BUTTONFUNC)misScroll, 1 },               // 0x4dfb60
    { "SetCampaign_chooser", (BUTTONFUNC)SetCampaign_chooser, 1 }, // 0x4dff00
    { "Chooser_UP", (BUTTONFUNC)SetCampaign_chooser, 1 },    // 0x4dff00
    { "Chooser_DN", (BUTTONFUNC)SetCampaign_chooser, -1 },   // 0x4dff00
    { "SetMission_camp", (BUTTONFUNC)SetMission_camp, 1 },   // 0x4dfec0
    { "SetMission_ia", (BUTTONFUNC)SetMission_ia, 1 },       // 0x4dfee0
    { "MissionHoverIn_ia", (BUTTONFUNC)MissionHoverIn_ia, 1 }, // 0x4e02e0
    { "MissionHoverIn_camp", (BUTTONFUNC)MissionHoverIn_camp, 1 }, // 0x4e02c0
    { "newgame_HoverOut", (BUTTONFUNC)newgame_HoverOut, 1 }, // 0x4e0320
    { "newgame_Start", (BUTTONFUNC)newgame_Start, 1 },       // 0x4e0370
    { "loadsavedgame", (BUTTONFUNC)loadsavedgame, 1 },       // 0x4e0560
    { "newgame_PreStartJump", (BUTTONFUNC)newgame_PreStartJump, 1 }, // 0x4e05a0
    { "SP_changeloadout", (BUTTONFUNC)SP_changeloadout, 1 }, // 0x4e0480
    { "mis_UseDefaultLoadout", (BUTTONFUNC)mis_UseDefaultLoadout, 1 }, // 0x4e04d0
    { "initLoadGameSP", (BUTTONFUNC)initLoadGameSP, 1 },     // 0x4e1570
    { "exitLoadGameSP", (BUTTONFUNC)exitLoadGameSP, 1 },     // 0x4e1540
    { "SetLoadGame", (BUTTONFUNC)SetLoadGame, 1 },           // 0x4e17a0
    { "loadgame_Start", (BUTTONFUNC)loadgame_Start, 1 },     // 0x4e1870
    { "loadgame_image", (BUTTONFUNC)loadgame_image, 1 },     // 0x4e1930
    { "initLoadoutSP", (BUTTONFUNC)LoadoutMenuStart, 1 },    // 0x45f230
    { "initLoadoutMP", (BUTTONFUNC)ClassLoadout, 1 },        // 0x45f2e0
    { "Primary_UP", (BUTTONFUNC)LoadoutPrimary, 1 },         // 0x45f510
    { "Primary_DN", (BUTTONFUNC)LoadoutPrimary, -1 },        // 0x45f510
    { "Secondary_UP", (BUTTONFUNC)LoadoutSecondary, 1 },     // 0x45f530
    { "Secondary_DN", (BUTTONFUNC)LoadoutSecondary, -1 },    // 0x45f530
    { "Accessory_UP", (BUTTONFUNC)LoadoutItem, 1 },          // 0x45f550
    { "Accessory_DN", (BUTTONFUNC)LoadoutItem, -1 },         // 0x45f550
    { "ShowIcon", (BUTTONFUNC)LoadoutButtonName, -1 },       // 0x45f570
    { "UseDefaultLoadout", (BUTTONFUNC)LoadoutFromMission, 1 }, // 0x45f5c0
    { "LOchangecharacter", (BUTTONFUNC)LoadoutClass, 1 },    // 0x45f660
    { "exitOptions", (BUTTONFUNC)TerrainRay, 1 },            // 0x543320
    { "CB_Vidretest", (BUTTONFUNC)dplay_Nop, 1 },            // 0x5382e0
    { "CB_Resolution", (BUTTONFUNC)CB_Resolution, 1 },       // 0x4e6c20
    { "CB_FSAntiAlias", (BUTTONFUNC)CB_FSAntiAlias, 1 },     // 0x4e6ca0
    { "CB_BitDepth", (BUTTONFUNC)CB_BitDepth, 1 },           // 0x4e6da0
    { "CB_Gamma", (BUTTONFUNC)CB_Gamma, 1 },                 // 0x4e6ee0
    { "Gamma_slider", (BUTTONFUNC)Gamma_slider, 1 },         // 0x4e6e40
    { "CB_TerrainDetail", (BUTTONFUNC)CB_TerrainDetail, 1 }, // 0x4e6f50
    { "CB_ObjectDetail", (BUTTONFUNC)CB_ObjectDetail, 1 },   // 0x4e6fc0
    { "CB_TextureQuality", (BUTTONFUNC)CB_TextureQuality, -1 }, // 0x4e7030
    { "CB_WaterQuality", (BUTTONFUNC)CB_WaterQuality, 1 },   // 0x4e70b0
    { "CB_ShadowQuality", (BUTTONFUNC)CB_ShadowQuality, 1 }, // 0x4e7130
    { "CB_ParticleDensity", (BUTTONFUNC)CB_ParticleDensity, 1 }, // 0x4e71a0
    { "MainVol_slider", (BUTTONFUNC)MainVol_slider, 1 },     // 0x4e5020
    { "Main_Volup", (BUTTONFUNC)Main_Volup, 1 },             // 0x4e5050
    { "Main_Voldn", (BUTTONFUNC)Main_Volup, -1 },            // 0x4e5050
    { "FxVol_slider", (BUTTONFUNC)FxVol_slider, 1 },         // 0x4e5090
    { "FxVolup", (BUTTONFUNC)FxVolup, 1 },                   // 0x4e50c0
    { "FxVoldn", (BUTTONFUNC)FxVolup, -1 },                  // 0x4e50c0
    { "MusVol_slider", (BUTTONFUNC)MusVol_slider, 1 },       // 0x4e5100
    { "MusVolup", (BUTTONFUNC)MusVolup, 1 },                 // 0x4e5140
    { "MusVoldn", (BUTTONFUNC)MusVolup, -1 },                // 0x4e5140
    { "DialVol_slider", (BUTTONFUNC)DialVol_slider, 1 },     // 0x4e5190
    { "DialVolup", (BUTTONFUNC)DialVolup, 1 },               // 0x4e51c0
    { "DialVoldn", (BUTTONFUNC)DialVolup, -1 },              // 0x4e51c0
    { "RotorVol_slider", (BUTTONFUNC)RotorVol_slider, 1 },   // 0x4e5200
    { "RotorVolup", (BUTTONFUNC)RotorVolup, 1 },             // 0x4e5270
    { "RotorVoldn", (BUTTONFUNC)RotorVolup, -1 },            // 0x4e5270
    { "wdmsound", (BUTTONFUNC)wdmsound, 1 },                 // 0x4e5ab0
    { "initkeyremap", (BUTTONFUNC)initkeyremap, 0 },         // 0x4e3780
    { "select_control", (BUTTONFUNC)select_control, 1 },     // 0x4e28d0
    { "Input_remap", (BUTTONFUNC)Input_remap, 1 },           // 0x4e4a70
    { "keylist_scroll", (BUTTONFUNC)keylist_scroll, 1 },     // 0x4e3420
    { "Key_listUP", (BUTTONFUNC)Key_listDOWN, -1 },          // 0x4e3490
    { "Key_listDOWN", (BUTTONFUNC)Key_listDOWN, 1 },         // 0x4e3490
    { "Key_default", (BUTTONFUNC)Key_default, 1 },           // 0x4e47b0
    { "pumpctrlremap", (BUTTONFUNC)pumpctrlremap, 1 },       // 0x4e2a40
    { "Input_remapKM", (BUTTONFUNC)Input_remap, 4 },         // 0x4e4a70
    { "Input_remapMB", (BUTTONFUNC)Input_remap, 5 },         // 0x4e4a70
    { "Input_remapJB", (BUTTONFUNC)Input_remap, 6 },         // 0x4e4a70
    { "Input_remapJBO", (BUTTONFUNC)Input_remap, 7 },        // 0x4e4a70
    { "Input_remapJAX", (BUTTONFUNC)Input_remap, 8 },        // 0x4e4a70
    { "Maplist_scroll", (BUTTONFUNC)Maplist_scroll, 1 },     // 0x4e4f70
    { "Map_listUP", (BUTTONFUNC)Map_listUP, 1 },             // 0x4e4fd0
    { "Map_listDOWN", (BUTTONFUNC)Map_listUP, -1 },          // 0x4e4fd0
    { "MSense_slider", (BUTTONFUNC)MSense_slider, 1 },       // 0x4e2730
    { "MSense_up", (BUTTONFUNC)MSense_up, 1 },               // 0x4e27b0
    { "MSense_dn", (BUTTONFUNC)MSense_up, -1 },              // 0x4e27b0
    { "init_controls", (BUTTONFUNC)init_controls, 1 },       // 0x4e52b0
    { "flightctrl_set", (BUTTONFUNC)flightctrl_set, 1 },     // 0x4e5710
    { "view_set", (BUTTONFUNC)view_set, 1 },                 // 0x4e5820
    { "targeting_set", (BUTTONFUNC)targeting_set, 1 },       // 0x4e5930
    { "flight_control", (BUTTONFUNC)flight_control, 1 },     // 0x4e5bd0
    { "target_device", (BUTTONFUNC)target_device, 1 },       // 0x4e5d90
    { "joyforcefeedback", (BUTTONFUNC)joyforcefeedback, 1 }, // 0x4e6140
    { "slip_control", (BUTTONFUNC)slip_control, 1 },         // 0x4e6600
    { "limit_cyclic", (BUTTONFUNC)limit_cyclic, 1 },         // 0x4e66a0
    { "rotor_damage", (BUTTONFUNC)rotor_damage, 1 },         // 0x4e6740
    { "difficulty", (BUTTONFUNC)difficulty, 1 },             // 0x4e67e0
    { "SMSense_slider", (BUTTONFUNC)SMSense_slider, 1 },     // 0x4e2800
    { "SMSense_up", (BUTTONFUNC)SMSense_up, 1 },             // 0x4e2880
    { "SMSense_dn", (BUTTONFUNC)SMSense_up, -1 },            // 0x4e2880
    { "mp_joingame", (BUTTONFUNC)mp_joingame, 1 },           // 0x4de140
    { "select_team", (BUTTONFUNC)select_team, 1 },           // 0x4ddcc0
    { "connecttype", (BUTTONFUNC)connecttype, 1 },           // 0x4ddc20
    { "searchgames", (BUTTONFUNC)searchgames, 1 },           // 0x4de340
    { "joingame_slct", (BUTTONFUNC)joingame_slct, 1 },       // 0x4de930
    { "pumpmpgamesearch", (BUTTONFUNC)pumpmpgamesearch, 1 }, // 0x4de530
    { "hostgame_inc_BulletSprd", (BUTTONFUNC)hostgame_inc, 16 }, // 0x4dd1b0
    { "starthosting", (BUTTONFUNC)starthosting, 1 },         // 0x4ddd60
    { "hostgame_SelMisson", (BUTTONFUNC)hostgame_SelMisson, 1 }, // 0x4df0d0
    { "set_delay", (BUTTONFUNC)LC_OFF(set_delay), 1 },       // 0x4df040
    { "set_replay", (BUTTONFUNC)LC_OFF(set_replay), 1 },     // 0x4defb0
    { "hostgame_OptionTab", (BUTTONFUNC)LC_OFF(hostgame_OptionTab), 1 }, // 0x4dd830
    { "hostgame_inc_players", (BUTTONFUNC)LC_OFF(hostgame_inc_players), 1 }, // 0x4dd0c0
    { "hostgame_inc_time", (BUTTONFUNC)LC_OFF(hostgame_inc), 2 }, // 0x4dd1b0
    { "hostgame_inc_score", (BUTTONFUNC)LC_OFF(hostgame_inc), 3 }, // 0x4dd1b0
    { "hostgame_inc_ff", (BUTTONFUNC)LC_OFF(hostgame_inc), 4 }, // 0x4dd1b0
    { "hostgame_inc_ft", (BUTTONFUNC)LC_OFF(hostgame_inc), 5 }, // 0x4dd1b0
    { "hostgame_inc_ct", (BUTTONFUNC)LC_OFF(hostgame_inc), 6 }, // 0x4dd1b0
    { "hostgame_inc_warn", (BUTTONFUNC)LC_OFF(hostgame_inc), 7 }, // 0x4dd1b0
    { "hostgame_inc_lives", (BUTTONFUNC)LC_OFF(hostgame_inc), 8 }, // 0x4dd1b0
    { "hostgame_ff_kills", (BUTTONFUNC)LC_OFF(hostgame_inc), 9 }, // 0x4dd1b0
    { "hostgame_tracers", (BUTTONFUNC)LC_OFF(hostgame_inc), 10 }, // 0x4dd1b0
#ifndef DFSRC_LC
    { "hostgame_clayff", (BUTTONFUNC)hostgame_inc, 11 },     // 0x4dd1b0
    { "hostgame_autorange", (BUTTONFUNC)hostgame_inc, 12 },  // 0x4dd1b0
#endif
    { "hostgame_respawn", (BUTTONFUNC)LC_OFF(hostgame_inc), 16 }, // 0x4dd1b0
    { "hostgame_internet_speed", (BUTTONFUNC)LC_OFF(hostgame_internet_speed), 1 }, // 0x4df840
    { "hostgame_connect_mode", (BUTTONFUNC)LC_OFF(dplay_Nop), 1 }, // 0x5382e0
#ifndef DFSRC_LC
    { "hostgame_nw_login", (BUTTONFUNC)hostgame_nw_login, 1 }, // 0x4df7c0
    { "hostgame_skins", (BUTTONFUNC)hostgame_skins, 1 },     // 0x4df800
    { "hostgame_use_stat_srvr", (BUTTONFUNC)hostgame_use_stat_srvr, 1 }, // 0x4dcd90
#endif
    { "hostsrvplay", (BUTTONFUNC)LC_OFF(hostsrvplay), 1 },   // 0x4ddab0
    { "mpgame_scroll", (BUTTONFUNC)mpgame_scroll, 1 },       // 0x4decb0
    { "hostslcttype_up", (BUTTONFUNC)LC_OFF(hostslcttype_up), 1 }, // 0x4ddaf0
    { "hostslcttype_dn", (BUTTONFUNC)LC_OFF(hostslcttype_up), -1 }, // 0x4ddaf0
    { "hostgame_diff", (BUTTONFUNC)LC_OFF(hostgame_diff), 1 }, // 0x4df740
    { "ScrollListUp", (BUTTONFUNC)ScrollListDown, -1 },      // 0x4dec70
    { "ScrollListDown", (BUTTONFUNC)ScrollListDown, 1 },     // 0x4dec70
#ifndef DFSRC_LC
    { "hostgame_weapavail", (BUTTONFUNC)hostgame_weapavail, 1 }, // 0x4dedb0
    { "hostgame_weap_scroll", (BUTTONFUNC)hostgame_weap_scroll, 1 }, // 0x4def60
    { "hostgame_WeapUp", (BUTTONFUNC)hostgame_WeapDn, -1 },  // 0x4def40
    { "hostgame_WeapDn", (BUTTONFUNC)hostgame_WeapDn, 1 },   // 0x4def40
#endif
    { "initibrowse", (BUTTONFUNC)LC_ZERO(initibrowse), 1 },  // 0x4e21f0
    { "uninitibrowse", (BUTTONFUNC)LC_ZERO(uninitibrowse), 1 }, // 0x4e2580
    { "browser", (BUTTONFUNC)LC_OFF(dplay_Nop), 1 },         // 0x5382e0
    { "inithostgame", (BUTTONFUNC)LC_ZERO(inithostgame), 0 }, // 0x4dea80
    { "uninitmp", (BUTTONFUNC)uninitmp, 0 },                 // 0x4dea10
    { "initmp", (BUTTONFUNC)initmp, 0 },                     // 0x4dd010
    { "initChangePlayer", (BUTTONFUNC)initChangePlayer, 0 }, // 0x4e76c0
    { "uninitChangePlayer", (BUTTONFUNC)dplay_Nop, 0 },      // 0x5382e0
    { "change_player", (BUTTONFUNC)change_player, 1 },       // 0x4e7920
    { "delete_player", (BUTTONFUNC)delete_player, 1 },       // 0x4e7bc0
    { "changeface", (BUTTONFUNC)changeface, 1 },             // 0x4e7820
    { "changecharacter", (BUTTONFUNC)changecharacter, 1 },   // 0x4e77b0
    { "autoreload", (BUTTONFUNC)autoreload, 1 },             // 0x4e7ce0
    { "autocry", (BUTTONFUNC)autocry, 1 },                   // 0x4e7d40
    { "changeloadout", (BUTTONFUNC)changeloadout, 1 },       // 0x4e7da0
    { "player_changescreen", (BUTTONFUNC)pchange_screen, 1 }, // 0x4e7c70
    { "initPreGame", (BUTTONFUNC)initPreGame, 1 },           // 0x4e9040
    { "pumpPreGame", (BUTTONFUNC)pumpPreGame, 1 },           // 0x4e8ff0
    { "preAccept", (BUTTONFUNC)preAccept, 1 },               // 0x4e8f90
    { "PostAccept", (BUTTONFUNC)PostAccept, 1 },             // 0x4dcd50
    { "textentry", (BUTTONFUNC)textentry, 1 },               // 0x4dccd0
    { "mouseonoff", (BUTTONFUNC)mouseonoff, 1 },             // 0x4e59e0
    { "joystickonoff", (BUTTONFUNC)joystickonoff, 1 },       // 0x4e5a10
    { "flipmouse", (BUTTONFUNC)flipmouse, 1 },               // 0x4e5a70
    { "flipjoystick", (BUTTONFUNC)flipjoystick, 1 },         // 0x4e5b30
    { "throttleonoff", (BUTTONFUNC)throttleonoff, 1 },       // 0x4e5e50
    { "rudderonoff", (BUTTONFUNC)rudderonoff, 1 },           // 0x4e5fe0
    { "reverse_throttle", (BUTTONFUNC)reverse_throttle, 1 }, // 0x4e5f30
    { "reverse_rudder", (BUTTONFUNC)reverse_rudder, 1 },     // 0x4e6090
    { "mix_fantail", (BUTTONFUNC)mix_fantail, 1 },           // 0x4e6220
    { "hat_switch", (BUTTONFUNC)hat_switch, 1 },             // 0x4e6460
    { "altaslagl", (BUTTONFUNC)altaslagl, 1 },               // 0x4e6580
    { "altlckonoff", (BUTTONFUNC)altlckonoff, 1 },           // 0x4e65c0
    { "target_friendlies", (BUTTONFUNC)target_friendlies, 1 }, // 0x4e64e0
    { "credits_pump", (BUTTONFUNC)dplay_Nop, 0 },            // 0x5382e0
    { "credits_init", (BUTTONFUNC)credits_init, 0 },         // 0x4d73e0
    { "credits_back", (BUTTONFUNC)credits_back, 1 },         // 0x4d7500
    { "credits_render", (BUTTONFUNC)credits_render, 1 },     // 0x4d73f0
    { "playcredits", (BUTTONFUNC)playcredits, 1 },           // 0x4e6960
    { "playcreditsnow", (BUTTONFUNC)playcreditsnow, 1 },     // 0x4e6ae0
    { "playintro", (BUTTONFUNC)playintro, 1 },               // 0x4e6920
    { "play_bink_now", (BUTTONFUNC)play_bink_now, 1 },       // 0x4e69a0
    { "render_3di", (BUTTONFUNC)render_3di, 0 },             // 0x4d57f0
    { "init_3di", (BUTTONFUNC)init_3di, 0 },                 // 0x4d5ea0
    { "uninit_3di", (BUTTONFUNC)FreeMenuModel, 0 },          // 0x4d65b0
    { "wd_cancel", (BUTTONFUNC)wd_accept, 1 },               // 0x4e99f0
    { "wd_accept", (BUTTONFUNC)wd_accept, 2 },               // 0x4e99f0
    { "wd_frag_grenade", (BUTTONFUNC)wd_cs_grenade, 1 },     // 0x4ea1b0
    { "wd_flashbang_grenade", (BUTTONFUNC)wd_cs_grenade, 2 }, // 0x4ea1b0
    { "wd_smoke_grenade", (BUTTONFUNC)wd_cs_grenade, 3 },    // 0x4ea1b0
    { "wd_cs_grenade", (BUTTONFUNC)wd_cs_grenade, 4 },       // 0x4ea1b0
    { "wd_primary_wep_change", (BUTTONFUNC)wd_primary_wep_change, 1 }, // 0x4ea2a0
    { "wd_secondary_wep_change", (BUTTONFUNC)wd_primary_wep_change, 2 }, // 0x4ea2a0
    { "wd_accessory_wep_change", (BUTTONFUNC)wd_primary_wep_change, 3 }, // 0x4ea2a0
    { "wd_charactertypechange", (BUTTONFUNC)wd_charactertypechange, 1 }, // 0x4ea250
    { "render_wep", (BUTTONFUNC)render_wep, 0 },             // 0x4ea460
    { "splash_init", (BUTTONFUNC)splash_init, 0 },           // 0x4dce40
    { "initEULA", (BUTTONFUNC)initEULA, 1 },                 // 0x4dce80
    { "mp_change_screen", (BUTTONFUNC)mp_change_screen, 1 }, // 0x4dc350
    { "eula_accept", (BUTTONFUNC)eula_accept, 1 },           // 0x4dcef0
    { "EULA_UP", (BUTTONFUNC)EULA_DN, -1 },                  // 0x4dcf20
    { "EULA_DN", (BUTTONFUNC)EULA_DN, 1 },                   // 0x4dcf20
    { "scroll_EULA", (BUTTONFUNC)scroll_EULA, 1 },           // 0x4dcf40
    { "", 0, 0 },
};

// The faces of the pilots (0x48 bytes; the index is PLAYER+0x2264): the
// face, its image and the sex (1: female).
struct FACEDEF {
    int face;
    char image[0x40];                           // +0x04
    int female;                                 // +0x44
};

FACEDEF g_Faces[12] = {                                      // 0x6433a0
    { 0, "IMAGEFACE_M01", 0 },
    { 1, "IMAGEFACE_M02", 0 },
    { 2, "IMAGEFACE_M03", 0 },
    { 3, "IMAGEFACE_M04", 0 },
    { 4, "IMAGEFACE_M05", 0 },
    { 5, "IMAGEFACE_M06", 0 },
    { 6, "IMAGEFACE_M07", 0 },
    { 7, "IMAGEFACE_M08", 0 },
    { 8, "IMAGEFACE_M09", 0 },
    { 0, "IMAGEFACE_F01", 1 },
    { 1, "IMAGEFACE_F02", 1 },
    { 2, "IMAGEFACE_F03", 1 },
};

// 0x643700: the default loadouts (the names of the weapons, each one ends
// with a zero): [0] is the argument of InitPlayer, [1]..[5] are the five
// loadouts of a player.
char g_DefLoadout[6][0x258] = {                              // 0x643700
    "WPN_CAR15AUTO\0WPN_CAR15\0WPN_colt45\0WPN_AT4\0WPN_GRENADEFB\0WPN_GRENADEHE\0WPN_GRENADESM\0WPN_KNIFE",
    "WPN_CAR15AUTO\0WPN_CAR15\0WPN_colt45\0WPN_AT4\0WPN_GRENADEFB\0WPN_GRENADEHE\0WPN_GRENADESM\0WPN_KNIFE",
    "WPN_CAR15AUTO\0WPN_colt45\0WPN_SATCHEL_CHARGE\0WPN_SATCHEL_DETONATOR\0WPN_GRENADEFB\0WPN_GRENADEHE\0WPN_GRENADESM\0WPN_KNIFE",
    "WPN_CAR15AUTO\0WPN_colt45\0WPN_GRENADEFB\0WPN_GRENADEHE\0WPN_GRENADESM\0WPN_KNIFE\0WPN_MEDPACK",
    "WPN_M21\0WPN_M9Beretta\0WPN_CLAYMORE\0WPN_GRENADEFB\0WPN_GRENADEHE\0WPN_GRENADESM\0WPN_KNIFE",
    "WPN_M60\0WPN_RemmingtonSG\0WPN_AT4\0WPN_GRENADEFB\0WPN_GRENADEHE\0WPN_GRENADESM\0WPN_KNIFE",
};

char *g_DefGameName = "Untitled";                            // 0x646888 (.data; the text 0x64688c)

int g_NumKeys;                                               // 0xa11758
KEYDEF g_KeyDefs[190];                                          // 0xa11760
TEXTRES *g_GameText;                                         // 0xa146e0
TEXTRES *g_MissionText;                                      // 0xa146e4
PLAYER g_Players[5];                                         // 0xa146e8

OPTIONS g_Options;                                           // 0xa341b8
int g_PlayersFlag;                                           // 0xa346f4
char *g_UnknownText;                                              // 0xa346f8
int g_a34708;                                                // 0xa34708
int g_MenusInit;                                             // 0xa3470c
int g_a34710;                                                // 0xa34710
int g_a34714;                                                // 0xa34714
int g_a34718;                                                // 0xa34718
int g_a34720;                                                // 0xa34720
HANDLE g_MenuMutex;                                          // 0xa3471c
PLAYER *g_Pilot;                                             // 0xa34828
#ifdef DFSRC_LC
extern char g_GameDir[];                                     // 0x95b8c8 (main.cpp)
int g_HaveIntro;                                             // dfbhdlc.exe 0xa2e26c: dfbhdi.BIK is there
#endif

// 0x4d7590: copies src to dst, at most size characters (and the zero
// that ends src).
void CopyString(char *dst, char *src, int size)
{
    char *s = src;
    char *d = dst;
    char last = 0;
    int i = 0;

    if (d && s) {
        for (; i < size; i++) {
            *d = *s;
            if (*s == 0 && last == 0)
                break;
            last = *s++;
            d++;
        }
    }
}

// 0x4d75d0: the text of a name of game.bin; "??name??" if there is none.
char **GetText(TEXTRES *res, char *label, char *name)
{
    TEXTENTRY *e;

    e = text_Find(res, label, name);
    if (e)
        return &e->text;
    if (!g_UnknownText)
        g_UnknownText = (char *)malloc(0x100);
    sprintf(g_UnknownText, "??%s??", name);
    return &g_UnknownText;
}

// 0x4d7620
void menus_Init(void)
{
    int i;
#ifdef DFSRC_LC
    char path[0x80];
    FILE *f;
#endif

    menus_Load();
    LoadPlayers();
    g_a34708 = 1;
    DefaultVideo2(g_Options.unknown13c);
#ifdef DFSRC_LC
    // dfbhdlc.exe: no prolog.BIK; the intro only when the disc has it
    sprintf(path, "%s\\%s\\%s", g_GameDir, "dfbhd", "dfbhdi.BIK");
    f = fopen(path, "rb");
    if (!f) {
        g_HaveIntro = 0;
        return;
    }
    fclose(f);
    g_HaveIntro = 1;
    if (g_Pilot->intro && !g_a34714) {
        PlayMovie("dfbhdi.BIK");
        if (g_Pilot->intro == -1) {
            for (i = 0; i < 5; i++)
                g_Players[i].intro = 0;
            SavePlayers();
        }
    }
#else
    if (!g_a34714) {
        PlayMovie("prolog.BIK");
        if (g_Pilot->intro) {
            PlayMovie("dfbhdi.BIK");
            if (g_Pilot->intro == -1) {
                for (i = 0; i < 5; i++)
                    g_Players[i].intro = 0;
                SavePlayers();
            }
        }
    }
#endif
}

// 0x4d77f0
int menus_Load(void)
{
    if (!g_MenusInit) {
        g_MenuMutex = CreateMutexA(NULL, FALSE, NULL);
        key_Flush();
        if (!g_GameText)
            g_GameText = text_Load("game.bin", 0x2000);
        input_HideCursor();
        InitGSys(0x400);
        SetGameFog(0, 0, 1);
        Ghw_SetBackColor(0xffffff);
        Ghw_SetBlendMode(0);
        InitLights();
        Unknown4d66d0();
        mnu_Init(g_ScreenW, g_ScreenH);
        mnu_SetSoundFunc(menus_Sound);
        mnu_Load("dfvmenus.mnu");
        mnu_Bind(g_MenuCallbacks);
        g_MenusInit = 1;
    }
    return 1;
}

// 0x4d78c0
void menus_Free(void)
{
    if (g_MenusInit) {
        snd_Unknown56ba30();
        menus_StopSound();
        CloseHandle(g_MenuMutex);
        mnu_DestroyAll();
        FreeLights();
        FreeEnvCubes();
        Unknown4d66f0();
        g_MenusInit = 0;
    }
}

// 0x4d7900: writes the options to dfv.cfg.
void SaveOptions(void)
{
    FILE *f;

    f = fopen("dfv.cfg", "w");
    if (!f)
        return;
    fprintf(f, "// DISPLAY\n");
    fprintf(f, "windowed         = %i\n", g_Options.windowed);
    fprintf(f, "hw3d_deviceno    = %i\n", g_VideoCard);
    fprintf(f, "hw3d_name        = \"%s\"\n", g_Options.hw3d_name);
    fprintf(f, "hw3d_guid        = \"%s\"\n", g_Options.hw3d_guid);
    fprintf(f, "hw3d_matchz      = %i\n", g_Options.hw3d_matchz);
    fprintf(f, "hw3d_res512x384  = %i\n", g_Options.res512x384);
    fprintf(f, "hw3d_res640x480  = %i\n", g_Options.res640x480);
    fprintf(f, "hw3d_res800x600  = %i\n", g_Options.res800x600);
    fprintf(f, "hw3d_res1024x768 = %i\n", g_Options.res1024x768);
    fprintf(f, "hw3d_res1280x1024 = %i\n", g_Options.res1280x1024);
    fprintf(f, "hw3d_res1600x1200 = %i\n", g_Options.res1600x1200);
    fprintf(f, "hw3d_res1920x1440 = %i\n", g_Options.res1920x1440);
    fprintf(f, "hw3d_res2048x1536 = %i\n", g_Options.res2048x1536);
    fprintf(f, "game_res         = %i\n", g_Options.game_res);
    fprintf(f, "gamma            = %.1f\n", g_GameGamma);
    fprintf(f, "no_anim          = %i\n", g_Options.no_anim);
    fprintf(f, "window_size      = %i\n", g_Options.window_size);
    fprintf(f, "version          = %i\n", g_Options.version);
    fprintf(f, "turbo            = %i\n", g_Options.turbo);
    fprintf(f, "bit_depth        = %i\n", g_Options.bit_depth);
    fprintf(f, "windows_volume   = %i\n", g_Options.windows_volume);
    fprintf(f, "music_volume     = %i\n", g_Options.music_volume);
    fprintf(f, "SFXLevel         = %i\n", g_Options.SFXLevel);
    fprintf(f, "DialogueLevel    = %i\n", g_Options.DialogueLevel);
    fprintf(f, "rotor_volume     = %i\n", g_Options.rotor_volume);
    fprintf(f, "audio_channels   = %i\n", g_Options.audio_channels);
    fprintf(f, "terrain_detail   = %i\n", g_Options.terrain_detail);
    fprintf(f, "object_detail    = %i\n", g_Options.object_detail);
    fprintf(f, "texture_res      = %i\n", g_Options.texture_res);
    fprintf(f, "water_quality    = %i\n", g_Options.water_quality);
    fprintf(f, "shadow_quality   = %i\n", g_Options.shadow_quality);
    fprintf(f, "particle_density = %i\n", g_Options.particle_density);
    fprintf(f, "antialias_mode   = %i\n", g_Options.antialias_mode);
    fprintf(f, "foliage          = %i\n", g_Options.foliage);
    fprintf(f, "rotorwash        = %i\n", g_Options.rotorwash);
    fprintf(f, "grouping         = %i\n", g_Options.grouping);
    fprintf(f, "disable_vshaders = %i\n", g_Options.disable_vshaders);
    fprintf(f, "disable_pshaders = %i\n", g_Options.disable_pshaders);
    fprintf(f, "hud_color_index  = %i\n", g_Options.hud_color_index);
    fprintf(f, "hud_detail       = %i\n", g_Options.hud_detail);
    fprintf(f, "NoBlood          = %i\n", g_Options.NoBlood);
    fprintf(f, "NoCasings        = %i\n", g_Options.NoCasings);
    fprintf(f, "NoSmoke\t      = %i\n", g_Options.NoSmoke);
    fprintf(f, "\n");
    fprintf(f, "// CONTROLS\n");
    fprintf(f, "crosshairs       = %i\n", g_Options.crosshairs);
    fprintf(f, "crosshairs_color = %i\n", g_Options.crosshairs_color);
    fprintf(f, "showgun          = %i\n", g_Options.showgun);
    fprintf(f, "picinpic         = %i\n", g_Options.picinpic);
    fprintf(f, "\n");
    fprintf(f, "// MULTIPLAYER\n");
    fprintf(f, "mp_eula_accepted = %i\n", g_Options.mp_eula_accepted);
    fprintf(f, "mpattrib         = %i\n", g_Options.mpattrib);
    fprintf(f, "mp_gameport      = %i\n", g_Options.mp_gameport);
    fprintf(f, "mp_vonport       = %i\n", g_Options.mp_vonport);
    fprintf(f, "mp_usealtnwport  = %i\n", g_Options.mp_usealtnwport);
    fprintf(f, "join_password    = \"%s\"\n", g_Options.join_password);
    fprintf(f, "host_password    = \"%s\"\n", g_Options.host_password);
    fprintf(f, "team_password    = \"%s\"\n", g_Options.team_password);
    fprintf(f, "game_name        = \"%s\"\n", g_Options.game_name);
    fprintf(f, "phone_number     = \"%s\"\n", g_Options.phone_number);
    fprintf(f, "internet_address = \"%s\"\n", g_Options.internet_address);
    fprintf(f, "mp_service       = %i\n", g_Options.mp_service);
    fprintf(f, "mp_difficulty    = %i\n", g_Options.mp_difficulty);
    fprintf(f, "mp_gametype      = %i\n", g_Options.mp_gametype);
    fprintf(f, "maxplayers       = %i\n", g_Options.maxplayers);
    fprintf(f, "dedicated        = %i\n", g_Options.dedicated);
    fprintf(f, "com_port         = %i\n", g_Options.com_port);
    fprintf(f, "baud_rate        = %i\n", g_Options.baud_rate);
    fprintf(f, "max_team_lives   = %i\n", g_Options.max_team_lives);
    fprintf(f, "max_kills        = %i\n", g_Options.max_kills);
    fprintf(f, "team_req         = %i\n", g_Options.team_req);
    fprintf(f, "startdelay       = %i\n", g_Options.startdelay);
    fprintf(f, "destroybuild     = %i\n", g_Options.destroybuild);
    fprintf(f, "hostrequiresnovaworldlogin = %ld\n", g_Options.hostrequiresnovaworldlogin);
    fprintf(f, "oneshotonekill = %ld\n", g_Options.oneshotonekill);
    fprintf(f, "fatbullets = %ld\n", g_Options.fatbullets);
    fprintf(f, "nwisptype = %ld\n", g_Options.nwisptype);
    fprintf(f, "lanmode = %ld\n", g_Options.lanmode);
    fprintf(f, "allowcustomskins = %ld\n", g_Options.allowcustomskins);
    fprintf(f, "servermsg        = \"%s\"\n", g_Options.servermsg);
    fprintf(f, "minping          = %ld\n", g_Options.minping);
    fprintf(f, "dominpingcheck   = %ld\n", g_Options.dominpingcheck);
    fprintf(f, "maxping          = %ld\n", g_Options.maxping);
    fprintf(f, "domaxpingcheck   = %ld\n", g_Options.domaxpingcheck);
    fprintf(f, "dirtyupstream = %ld\n", g_Options.dirtyupstream);
    fprintf(f, "dirtyupstreampost = %ld\n", g_Options.dirtyupstreampost);
    fprintf(f, "deathmes         = %i\n", g_Options.deathmes);
    fprintf(f, "numallowablefriendlykills = %ld\n", g_Options.numallowablefriendlykills);
    fprintf(f, "replay           = %i\n", g_Options.replay);
    fprintf(f, "time_limit       = %i\n", g_Options.time_limit);
    fprintf(f, "koth_limit       = %i\n", g_Options.koth_limit);
    fprintf(f, "timeout          = %i\n", g_Options.timeout);
    fprintf(f, "mp_numteams      = %i\n", g_Options.mp_numteams);
    fprintf(f, "showtags         = %i\n", g_Options.showtags);
    fprintf(f, "contest          = %i\n", g_Options.contest);
    fprintf(f, "flagreturntime   = %i\n", g_Options.flagreturntime);
    fprintf(f, "level_restricted = %i\n", g_Options.level_restricted);
    fprintf(f, "min_level        = %i\n", g_Options.min_level);
    fprintf(f, "max_level        = %i\n", g_Options.max_level);
    fprintf(f, "ping             = %i\n", g_Options.ping);
    fprintf(f, "sendplayerlist   = %ld\n", g_Options.sendplayerlist);
    fprintf(f, "teamchange_time  = %ld\n", g_Options.teamchange_time);
    fprintf(f, "\n");
    fprintf(f, "// MAP\n");
    fprintf(f, "map_infrared     = %i\n", g_Options.map_infrared);
    fprintf(f, "map_iff          = %i\n", g_Options.map_iff);
    fprintf(f, "map_AWAC         = %i\n", g_Options.map_AWAC);
    fprintf(f, "\n");
    fprintf(f, "// SYSTEM\n");
    fprintf(f, "player_index\t  = %i\n", g_Options.player_index);
    fprintf(f, "preempt_pff      = %i\n", g_Options.preempt_pff);
    fprintf(f, "whichbrowser     = %i\n", g_Options.whichbrowser);
    fprintf(f, "country          = \"%s\"\n", g_Options.country);
    fprintf(f, "msg              = \"%s\"\n", g_Options.msg);
    fprintf(f, "red_password     = \"%s\"\n", g_Options.red_password);
    fprintf(f, "blue_password    = \"%s\"\n", g_Options.blue_password);
    fprintf(f, "yellow_password  = \"%s\"\n", g_Options.yellow_password);
    fprintf(f, "violet_password  = \"%s\"\n", g_Options.violet_password);
    fprintf(f, "mp_verbose       = %i\n", g_Options.mp_verbose);
    fprintf(f, "play_exit_credits     = %i\n", g_Options.play_exit_credits);
    fprintf(f, "mp_NoCharAbilities = %i\n", g_Options.mp_NoCharAbilities);
    fprintf(f, "mp_NoCrossHairSpread = %i\n", g_Options.mp_NoCrossHairSpread);
    fprintf(f, "mp_NoScopeDrift  = %i\n", g_Options.mp_NoScopeDrift);
    fprintf(f, "mp_NoWeaponRecoil= %i\n", g_Options.mp_NoWeaponRecoil);
    fprintf(f, "mp_gpsicons      = %i\n", g_Options.mp_gpsicons);
    fprintf(f, "mp_wind          = %i\n", g_Options.mp_wind);
    fprintf(f, "mp_DroppedWeaponDisappear = %i\n", g_Options.mp_DroppedWeaponDisappear);
    fprintf(f, "mp_NoDropWeapons = %i\n", g_Options.mp_NoDropWeapons);
    fprintf(f, "mp_NoRespawnWithPrimary = %i\n", g_Options.mp_NoRespawnWithPrimary);
    fprintf(f, "mp_ServerGamePort = %i\n", g_Options.mp_ServerGamePort);
    fprintf(f, "mp_ClientGamePort = %i\n", g_Options.mp_ClientGamePort);
    fprintf(f, "AltLock     = %i\n", g_Options.AltLock);
    fprintf(f, "AltLockType = %i\n", g_Options.AltLockType);
    fprintf(f, "\n");
    fclose(f);
#ifdef DFSRC_MODERN
    /* the settings of the modern display: modern.ini (display.cpp) */
    display_SaveOptions(g_Options.windowed, g_Options.antialias_mode);
#endif
}

// 0x4d8400: the default options.
void ResetOptions(void)
{
    int index;
    int i;

    index = g_Options.player_index;
    memset(&g_Options, 0, sizeof(g_Options));
    g_Options.player_index = index;
    g_Options.version = 8;
    g_Options.unknown18c = 0;
    g_Options.preempt_pff = 0;
    g_Options.windowed = 0;
    g_Options.no_anim = 0;
    g_Options.window_size = 1;
    g_Options.game_res = 5;
    g_Options.unknown084 = 6;
    g_Options.gamma = 0.8f;
    g_Options.dual_cpu = 1;
    g_Options.turbo = 0;
    g_Options.disable_vshaders = 0;
    g_Options.disable_pshaders = 0;
    g_Options.bit_depth = 3;
    if (g_VideoMem < 0xc0)
        g_Options.texture_res = 1;
    if (g_VideoMem < 0x80)
        g_Options.texture_res = 2;
    g_Options.audio_channels = 2;
    g_Options.crosshairs_color = 2;
    g_Options.mp_eula_accepted = -1;
    g_Options.music_volume = 0xc0;
    g_Options.SFXLevel = 0xc0;
    g_Options.DialogueLevel = 0xc0;
    g_Options.rotor_volume = 0xc0;
    g_Options.showgun = 3;
    g_Options.windows_volume = 0xff;
    g_Options.crosshairs = 1;
    g_Options.picinpic = 0;
    strcpy(g_Options.game_name, g_DefGameName);
    g_Options.mp_service = 1;
    g_Options.mp_difficulty = 0;
    g_Options.whichbrowser = 0;
    g_Options.mp_gameport = 0;
    g_Options.mp_vonport = 0;
    g_Options.max_team_lives = 100;
    g_Options.max_kills = 20;
    g_Options.team_req = 0;
    g_Options.startdelay = 0;
    g_Options.destroybuild = 0;
    g_Options.hostrequiresnovaworldlogin = 0;
    g_Options.oneshotonekill = 0;
    g_Options.fatbullets = 1;
    g_Options.unknown3a0 = 0;
    g_Options.nwisptype = 0;
    g_Options.lanmode = 4;
    strcpy(g_Options.servermsg, "Put your message here");
    g_Options.replay = 2;
    g_Options.mp_numteams = 2;
    g_Options.minping = 0;
    g_Options.dominpingcheck = 0;
    g_Options.maxping = 1500;
    g_Options.domaxpingcheck = 1;
    g_Options.dirtyupstream = 1;
    g_Options.dirtyupstreampost = 1;
    g_Options.deathmes = 1;
    g_Options.numallowablefriendlykills = 3;
    g_Options.time_limit = 30;
    g_Options.koth_limit = 5;
    g_Options.timeout = 20;
    g_Options.flagreturntime = 210;
    strcpy(g_Options.internet_address, "0.0.0.0");
    strcpy(g_Options.country, g_NoText);
    strcpy(g_Options.msg, g_NoText);
    strcpy(g_Options.red_password, g_NoText);
    strcpy(g_Options.blue_password, g_NoText);
    strcpy(g_Options.yellow_password, g_NoText);
    strcpy(g_Options.violet_password, g_NoText);
    g_Options.ping = 1;
    g_Options.sendplayerlist = 1;
    g_Options.map_infrared = 1;
    g_Options.map_iff = 1;
    g_Options.map_AWAC = 1;
    g_Options.hud_detail = 1;
    g_Options.mp_verbose = 1;
    g_Options.AltLock = 1;
    g_Options.AltLockType = 1;
    g_Options.unknown004 = 1;
    g_Options.teamchange_time = 15;
    g_Options.unknown190 = 0x20000;
    g_Options.unknown194 = 0;
    g_Options.unknown198 = 0;
    g_Options.unknown19c = 0;
    g_Options.hud_color_index = 2;
    g_Options.maxplayers = 16;
    g_Options.showtags = 0;
    g_Options.contest = 0;
    g_Options.play_exit_credits = -1;
    g_Options.mpattrib = 0x3a06;
    for (i = 0; i < 60; i++)
        g_Options.avail[i] = 1;
#ifdef DFSRC_MODERN
    /* the display of the modern build: a borderless window of the size
     * of the desktop (docs/MODERN.md, "The display") */
    g_Options.windowed = DISPLAY_BORDERLESS;
    display_Reset();
#endif
}

// 0x4d87d0: reads dfv.cfg; the defaults if it is not of version 8.
void LoadOptions(void)
{
    ResetOptions();
    g_Options.version = -1;
    ParseTextFile("dfv.cfg", ParseOptions);
    if (g_Options.version != 8)
        ResetOptions();
#ifdef DFSRC_MODERN
    /* the settings of the modern display: modern.ini (display.cpp) */
    display_LoadOptions(&g_Options.windowed, &g_Options.antialias_mode);
#endif
    CheckOptions();
    g_GameGamma = g_Options.gamma;
    SetResolutions();
    g_HaveFgn2 = file_ExistsEx("fgn2.bin") != 0;
}

// 0x4d8830: keeps the options in their limits.
void CheckOptions(void)
{
    if (g_Options.terrain_detail < 0)
        g_Options.terrain_detail = 0;
    else if (g_Options.terrain_detail > 3)
        g_Options.terrain_detail = 3;
    if (g_Options.object_detail < 0)
        g_Options.object_detail = 0;
    else if (g_Options.object_detail > 2)
        g_Options.object_detail = 2;
    if (g_Options.texture_res < 0)
        g_Options.texture_res = 0;
    else if (g_Options.texture_res > 2)
        g_Options.texture_res = 2;
    if (g_Options.water_quality < 1)
        g_Options.water_quality = 1;
    else if (g_Options.water_quality > 3)
        g_Options.water_quality = 3;
    if (g_Options.shadow_quality < 0)
        g_Options.shadow_quality = 0;
    else if (g_Options.shadow_quality > 3)
        g_Options.shadow_quality = 3;
    if (g_Options.particle_density < 0)
        g_Options.particle_density = 0;
    else if (g_Options.particle_density > 2)
        g_Options.particle_density = 2;
    if (g_Options.antialias_mode < 1)
        g_Options.antialias_mode = 1;
    else if (g_Options.antialias_mode > 16)
        g_Options.antialias_mode = 16;
#ifdef DFSRC_MODERN
    /* the modern build: 32-bit colour only (docs/MODERN.md, "The display") */
    g_Options.bit_depth = 3;
#else
    if (g_Options.bit_depth < 1)
        g_Options.bit_depth = 1;
    else if (g_Options.bit_depth > 3)
        g_Options.bit_depth = 3;
#endif
    if (g_Options.gamma < 0.5)
        g_Options.gamma = 0.5f;
    else if (g_Options.gamma > 2.0)
        g_Options.gamma = 2.0f;
}

// 0x4d8970: the keys of dfv.cfg that ParseOptions does not know.
int ParseOptions2(TOKENS *t, int line)
{
    int found;

    found = 0;
    if (!_stricmp(t->token[0], "red_password")) {
        strncpy(g_Options.red_password, t->token[2], 0x10);
        found = 1;
    } else if (!_stricmp(t->token[0], "blue_password")) {
        strncpy(g_Options.blue_password, t->token[2], 0x10);
        found = 1;
    } else if (!_stricmp(t->token[0], "yellow_password")) {
        strncpy(g_Options.yellow_password, t->token[2], 0x10);
        found = 1;
    } else if (!_stricmp(t->token[0], "violet_password")) {
        strncpy(g_Options.violet_password, t->token[2], 0x10);
        found = 1;
    } else if (!_stricmp(t->token[0], "mp_verbose")) {
        g_Options.mp_verbose = atoi(t->token[2]);
        found = 1;
    } else if (!_stricmp(t->token[0], "mp_NoCharAbilities")) {
        g_Options.mp_NoCharAbilities = atoi(t->token[2]);
        found = 1;
    } else if (!_stricmp(t->token[0], "mp_NoCrossHairSpread")) {
        g_Options.mp_NoCrossHairSpread = atoi(t->token[2]);
        found = 1;
    } else if (!_stricmp(t->token[0], "mp_NoScopeDrift")) {
        g_Options.mp_NoScopeDrift = atoi(t->token[2]);
        found = 1;
    } else if (!_stricmp(t->token[0], "mp_NoWeaponRecoil")) {
        g_Options.mp_NoWeaponRecoil = atoi(t->token[2]);
        found = 1;
    } else if (!_stricmp(t->token[0], "mp_gpsicons")) {
        g_Options.mp_gpsicons = atoi(t->token[2]);
        found = 1;
    } else if (!_stricmp(t->token[0], "mp_wind")) {
        g_Options.mp_wind = atoi(t->token[2]);
        found = 1;
    } else if (!_stricmp(t->token[0], "mp_DroppedWeaponDisappear")) {
        g_Options.mp_DroppedWeaponDisappear = atoi(t->token[2]);
        found = 1;
    } else if (!_stricmp(t->token[0], "mp_NoDropWeapons")) {
        g_Options.mp_NoDropWeapons = atoi(t->token[2]);
        found = 1;
    } else if (!_stricmp(t->token[0], "mp_NoRespawnWithPrimary")) {
        g_Options.mp_NoRespawnWithPrimary = atoi(t->token[2]);
        found = 1;
    }
    return found;
}

// 0x4d8c30: a line of dfv.cfg.
int ParseOptions(TOKENS *t, int line)
{
    int i;

    if (!t)
        return 0;
    if (!_stricmp(t->token[0], "windowed")) {
        g_Options.windowed = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "version")) {
        g_Options.version = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "hw3d_deviceno")) {
        g_VideoCard = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "hw3d_name")) {
        strcpy(g_Options.hw3d_name, t->token[2]);
    } else if (!_stricmp(t->token[0], "hw3d_guid")) {
        strcpy(g_Options.hw3d_guid, t->token[2]);
    } else if (!_stricmp(t->token[0], "hw3d_matchz")) {
        g_Options.hw3d_matchz = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "hw3d_res512x384")) {
        if (atoi(t->token[2]) == 1)
            g_Options.res512x384 = 1;
    } else if (!_stricmp(t->token[0], "hw3d_res640x480")) {
        if (atoi(t->token[2]) == 1)
            g_Options.res640x480 = 1;
    } else if (!_stricmp(t->token[0], "hw3d_res800x600")) {
        if (atoi(t->token[2]) == 1)
            g_Options.res800x600 = 1;
    } else if (!_stricmp(t->token[0], "hw3d_res1024x768")) {
        if (atoi(t->token[2]) == 1)
            g_Options.res1024x768 = 1;
    } else if (!_stricmp(t->token[0], "hw3d_res1280x1024")) {
        if (atoi(t->token[2]) == 1)
            g_Options.res1280x1024 = 1;
    } else if (!_stricmp(t->token[0], "hw3d_res1600x1200")) {
        if (atoi(t->token[2]) == 1)
            g_Options.res1600x1200 = 1;
    } else if (!_stricmp(t->token[0], "hw3d_res1920x1440")) {
        if (atoi(t->token[2]) == 1)
#ifdef DFSRC_MODERN
            g_Options.res1920x1440 = 1;     // retail: 1600x1200 (RETAIL_BUGS.md)
#else
            g_Options.res1600x1200 = 1;
#endif
    } else if (!_stricmp(t->token[0], "hw3d_res2048x1536")) {
        // Retail bug: the keys of 1920x1440 and 2048x1536 set the bit of
        // 1600x1200.
        if (atoi(t->token[2]) == 1)
#ifdef DFSRC_MODERN
            g_Options.res2048x1536 = 1;
#else
            g_Options.res1600x1200 = 1;
#endif
    } else if (!_stricmp(t->token[0], "game_res")) {
        g_Options.game_res = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "window_size")) {
        g_Options.window_size = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "no_anim")) {
        g_Options.no_anim = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "windows_volume")) {
        g_Options.windows_volume = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "music_volume")) {
        g_Options.music_volume = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "SFXLevel")) {
        g_Options.SFXLevel = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "DialogueLevel")) {
        g_Options.DialogueLevel = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "rotor_volume")) {
        g_Options.rotor_volume = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "audio_channels")) {
        g_Options.audio_channels = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "gamma")) {
        g_Options.gamma = (float)atof(t->token[2]);
    } else if (!_stricmp(t->token[0], "turbo")) {
        g_Options.turbo = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "dual_cpu")) {
        g_Options.dual_cpu = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "bit_depth")) {
        g_Options.bit_depth = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "terrain_detail")) {
        g_Options.terrain_detail = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "object_detail")) {
        g_Options.object_detail = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "texture_res")) {
        g_Options.texture_res = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "water_quality")) {
        g_Options.water_quality = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "shadow_quality")) {
        g_Options.shadow_quality = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "particle_density")) {
        g_Options.particle_density = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "antialias_mode")) {
        g_Options.antialias_mode = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "foliage")) {
        g_Options.foliage = 1;
    } else if (!_stricmp(t->token[0], "rotorwash")) {
        g_Options.rotorwash = 1;
    } else if (!_stricmp(t->token[0], "grouping")) {
        g_Options.grouping = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "disable_vshaders")) {
        g_Options.disable_vshaders = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "disable_pshaders")) {
        g_Options.disable_pshaders = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "hud_color_index")) {
        g_Options.hud_color_index = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "hud_detail")) {
        g_Options.hud_detail = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "NoBlood")) {
        g_Options.NoBlood = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "NoCasings")) {
        g_Options.NoCasings = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "NoSmoke")) {
        g_Options.NoSmoke = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "crosshairs")) {
        g_Options.crosshairs = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "crosshairs_color")) {
        g_Options.crosshairs_color = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "showgun")) {
        g_Options.showgun = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "picinpic")) {
        g_Options.picinpic = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "mp_eula_accepted")) {
        g_Options.mp_eula_accepted = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "mpattrib")) {
        g_Options.mpattrib = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "mp_gameport")) {
        g_Options.mp_gameport = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "mp_vonport")) {
        g_Options.mp_vonport = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "mp_usealtnwport")) {
        g_Options.mp_usealtnwport = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "join_password")) {
        strncpy(g_Options.join_password, t->token[2], 0x10);
    } else if (!_stricmp(t->token[0], "host_password")) {
        strncpy(g_Options.host_password, t->token[2], 0x10);
    } else if (!_stricmp(t->token[0], "team_password")) {
        strncpy(g_Options.team_password, t->token[2], 0x10);
    } else if (!_stricmp(t->token[0], "game_name")) {
        if (strlen(t->token[2]))
            strcpy(g_Options.game_name, t->token[2]);
    } else if (!_stricmp(t->token[0], "phone_number")) {
        strcpy(g_Options.phone_number, t->token[2]);
    } else if (!_stricmp(t->token[0], "internet_address")) {
        strcpy(g_Options.internet_address, t->token[2]);
    } else if (!_stricmp(t->token[0], "mp_service")) {
        g_Options.mp_service = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "mp_difficulty")) {
        g_Options.mp_difficulty = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "mp_gametype")) {
        g_Options.mp_gametype = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "maxplayers")) {
        g_Options.maxplayers = atoi(t->token[2]);
        if (g_Options.maxplayers > 50)
            g_Options.maxplayers = 50;
    } else if (!_stricmp(t->token[0], "dedicated")) {
        g_Options.dedicated = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "com_port")) {
        g_Options.com_port = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "baud_rate")) {
        g_Options.baud_rate = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "max_team_lives")) {
        g_Options.max_team_lives = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "max_kills")) {
        g_Options.max_kills = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "team_req")) {
        g_Options.team_req = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "startdelay")) {
        g_Options.startdelay = atoi(t->token[2]);
        if (g_Options.startdelay < 0)
            g_Options.startdelay = 0;
        if (g_Options.startdelay > 3)
            g_Options.startdelay = 3;
    } else if (!_stricmp(t->token[0], "destroybuild")) {
        g_Options.destroybuild = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "hostrequiresnovaworldlogin")) {
        g_Options.hostrequiresnovaworldlogin = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "oneshotonekill")) {
        g_Options.oneshotonekill = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "fatbullets")) {
        g_Options.fatbullets = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "nwisptype")) {
        g_Options.nwisptype = atoi(t->token[2]);
        if (g_Options.nwisptype < 0)
            g_Options.nwisptype = 18;
        if (g_Options.nwisptype > 18)
            g_Options.nwisptype = 0;
    } else if (!_stricmp(t->token[0], "lanmode")) {
        g_Options.lanmode = atoi(t->token[2]);
        if (g_Options.lanmode != 1 && g_Options.lanmode != 2 && g_Options.lanmode != 4)
            g_Options.lanmode = 4;
    } else if (!_stricmp(t->token[0], "allowcustomskins")) {
        g_Options.allowcustomskins = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "servermsg")) {
        StrCopy(g_Options.servermsg, t->token[2], 0x80);
    } else if (!_stricmp(t->token[0], "minping")) {
        g_Options.minping = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "dominpingcheck")) {
        g_Options.dominpingcheck = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "maxping")) {
        g_Options.maxping = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "dirtyupstream")) {
        g_Options.dirtyupstream = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "dirtyupstreampost")) {
        g_Options.dirtyupstreampost = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "domaxpingcheck")) {
        g_Options.domaxpingcheck = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "numallowablefriendlykills")) {
        g_Options.numallowablefriendlykills = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "deathmes")) {
        g_Options.deathmes = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "replay")) {
        g_Options.replay = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "time_limit")) {
        g_Options.time_limit = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "koth_limit")) {
        g_Options.koth_limit = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "timeout")) {
        g_Options.timeout = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "mp_numteams")) {
        g_Options.mp_numteams = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "showtags")) {
        g_Options.showtags = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "contest")) {
        g_Options.contest = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "mp_flagreturntime")) {
        g_Options.flagreturntime = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "level_restricted")) {
        g_Options.level_restricted = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "min_level")) {
        g_Options.min_level = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "max_level")) {
        g_Options.max_level = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "ping")) {
        g_Options.ping = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "sendplayerlist")) {
        g_Options.sendplayerlist = atol(t->token[2]);
    } else if (!_strnicmp(t->token[0], "avail_", 6)) {
        i = FindLoadout(t->token[0] + 6);
        if (i != -1)
            g_Options.avail[i] = atoi(t->token[1]);
    } else if (!_stricmp(t->token[0], "map_infrared")) {
        g_Options.map_infrared = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "map_iff")) {
        g_Options.map_iff = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "map_AWAC")) {
        g_Options.map_AWAC = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "player_index")) {
        g_Options.player_index = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "preempt_pff")) {
        g_Options.preempt_pff = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "whichbrowser")) {
        g_Options.whichbrowser = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "country")) {
        strcpy(g_Options.country, t->token[2]);
    } else if (!_stricmp(t->token[0], "msg")) {
        strcpy(g_Options.msg, t->token[2]);
    } else if (!_stricmp(t->token[0], "mp_ServerGamePort")) {
        g_Options.mp_ServerGamePort = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "mp_ClientGamePort")) {
        g_Options.mp_ClientGamePort = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "play_exit_credits")) {
        g_Options.play_exit_credits = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "AltLock")) {
        g_Options.AltLock = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "AltLockType")) {
        g_Options.AltLockType = atoi(t->token[2]);
    } else if (!_stricmp(t->token[0], "teamchange_time")) {
        g_Options.teamchange_time = atol(t->token[2]);
    } else {
        ParseOptions2(t, line);
    }
    return 0;
}

// 0x4da140: writes the players to dfvplr.sav.
void SavePlayers(void)
{
    PLAYERHDR h = {0};
    int i;

    h.magic = 0x43425046;
    *(int *)h.version = *(int *)"0133";
    h.unknown0c[3] = 0;
    if (g_PlayersFlag)
        h.flags |= 1;
    file_Create("dfvplr.sav");
    file_Write(&h, sizeof(h));
    for (i = 0; i < 5; i++)
        file_Write(&g_Players[i], sizeof(PLAYER));
    file_Write(g_a63b61c, 8);
    file_Close();
}

// 0x4da1d0: a new player: the default options, macros, loadouts and keys.
// near: only the five inline CopyString copies: retail keeps dst in ecx
// and copies it for the loop (mov ecx,edi; sub eax,edi), ours has dst in
// edi from the start (lea ...,edi; sub eax,edi); retail tests the first
// dst with cmp edi(0),ecx. CopyString has two pointers now (the store is
// (d - s)[s] as in retail). Tried: *(dst + i), src[i] in place of s
// (worse); the test on dst and d = dst after it (the store goes back to
// dst[i]); the same body as a static inline function (worse).
void InitPlayer(PLAYER *p, char *loadout)
{
    char name[] = "MACRO_0";
    int i;

    memset(p, 0, sizeof(PLAYER));
    memcpy(p->keys, g_KeyDefs, sizeof(p->keys));
    *(int *)p->version = *(int *)"0133";
    p->numKeys = g_NumKeys;
    p->unknown23c4 = 1;
    p->unknown23f8 = 0x80;
    p->unknown2420 = 1;
    p->unknown2424 = 0x7f;
    p->unknown14 = 5;
    p->unknown2264 = 0;
    p->unknown23f0 = 1;
    p->intro = -1;
    p->unknown2434 = 1;
    p->unknown2438 = 0;
    p->unknown244c = 1;
    p->unknown2454 = 1;
    p->unknown2458 = 1;
    p->unknown23cc = 0;
    p->unknown245c = 1;
    if (g_JoyCaps.has[0]) {
        p->unknown2450 = 1;
        if (g_JoyCaps.has[2])
            p->unknown2418 = 1;
        if (g_JoyCaps.has[1])
            p->unknown2408 = 1;
    }
    p->unknown2448 = 1;
    p->unknown2444 = 1;
    p->unknown23f4 = 1;
    for (i = 0; i < 10; i++) {
        name[6] = '0' + i;
        strncpy(p->macros[i], *GetText(g_GameText, "Macros", name), 0x27);
        p->macros[i][0x27] = 0;
    }
    CopyString(p->loadout[0], g_DefLoadout[1], 0x258);
    CopyString(p->loadout[1], g_DefLoadout[2], 0x258);
    CopyString(p->loadout[2], g_DefLoadout[3], 0x258);
    CopyString(p->loadout[3], g_DefLoadout[4], 0x258);
    CopyString(p->loadout[4], g_DefLoadout[5], 0x258);
}

// 0x4da470: fills a list of names from names (each ends with a zero,
// the list with two).
void SetNames(NAMEITEM *list, char *names)
{
    int i, n;

    memset(list, 0, 60 * sizeof(NAMEITEM));
    if (names) {
        for (i = 0, n = 0; names[i]; n++) {
            list[n].used = 1;
            strncpy(list[n].name, names + i, 0x20);
            i += strlen(list[n].name) + 1;
        }
    }
}

// 0x4da4d0: copies the bindings of the keys of src to the same keys of
// dst (the same id and name).
void MergeKeys(KEYDEF *dst, KEYDEF *src, int n)
{
    int i;
    KEYDEF *k;

    for (; n > 0; n--, src++) {
        for (i = 0; i < g_NumKeys; i++) {
            k = &dst[i];
            if (src->id == k->id && !_stricmp(src->name, k->name)) {
                k->bind[0] = src->bind[0];
                k->bind[1] = src->bind[1];
                k->bind[2] = src->bind[2];
                k->bind[3] = src->bind[3];
                k->bind1c = src->bind1c;
                k->bind1d = src->bind1d;
                break;
            }
        }
    }
}

// 0x4da560: the default players, then those of dfvplr.sav (with the keys
// of today's key map); the current player.
void LoadPlayers(void)
{
    KEYDEF keys[190];
    int index;
    int i;

    index = g_Options.player_index;
    PLAYERHDR h = {0};
    g_Options.player_index = 0;
    InitPlayer(&g_Players[0], g_DefLoadout[0]);
    strcpy(g_Players[0].name, *GetText(g_GameText, "Menu", "CS_DEFAULTNAME"));
    for (i = 1; i < 5; i++) {
        InitPlayer(&g_Players[i], g_DefLoadout[0]);
        strcpy(g_Players[i].name, *GetText(g_GameText, "Menu", "CS_NONAME"));
    }
    if (file_Exists("dfvplr.sav")) {
        file_Open("dfvplr.sav");
        file_Read(&h, sizeof(h));
        if (h.magic == 0x43425046 && *(int *)"0133" == *(int *)h.version) {
            if (h.flags & 1)
                g_PlayersFlag = 1;
            for (i = 0; i < 5; i++) {
                file_Read(&g_Players[i], sizeof(PLAYER));
                memcpy(keys, g_KeyDefs, sizeof(keys));
                MergeKeys(keys, g_Players[i].keys, g_Players[i].numKeys);
                memcpy(g_Players[i].keys, keys, sizeof(keys));
                g_Players[i].numKeys = g_NumKeys;
            }
        }
        file_Close();
    }
    g_Options.player_index = index;
    // Retail bug: index 5 is not a player (g_Players has 5).
#ifdef DFSRC_MODERN
    if (g_Options.player_index < 0 || g_Options.player_index >= 5)  // 5 players (RETAIL_BUGS.md)
#else
    if (g_Options.player_index < 0 || g_Options.player_index > 5)
#endif
        g_Options.player_index = 0;
    g_Pilot = &g_Players[g_Options.player_index];
}

// The statistics of the game (srvgame.cpp, 0x9eaa30; 0x84 bytes).
struct GAMESTATS {
    int n[0x84 / 4];
};

// The end of the game that the server sends (client.h's GAMEOVER, 0xdc
// bytes).
struct GAMEOVER {
    int n[0xdc / 4];
};

extern GAMESTATS g_Stats;                                    // 0x9eaa30 (srvgame.cpp)
extern GAMEOVER g_GameOver;                              // 0x71f1a8 (clientmsg.cpp)
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_GameType;                                       // 0x9f21a4
extern int g_9f22d0;                                         // 0x9f22d0
extern "C++" int g_Player9f2468;                             // 0x9f2468 (gameloop.cpp)
#define g_9f2468 (*(int *)((char *)&g_Player9f2468))         // 0x9f2468
extern int g_9f3710;                                         // 0x9f3710

// A field of a pilot (PLAYER) that menu.h does not name.
#define PILOTF(p, T, off) (*(T *)((char *)(p) + (off)))

extern "C" void UpdatePilotStats(void);

// near: 9 bytes over (the registers of the search of the record).
// 0x4da7a0: adds the statistics of the game that ended to the pilot: of a
// mission (its record: the count of the plays and of the wins, the best
// score and its values) and the totals of the single player game, or the
// totals and the wins and losses of the multiplayer game. Then it writes
// the players (SavePlayers).
void UpdatePilotStats(void)
{
    GAMEOVER go = g_GameOver;
    GAMESTATS st = g_Stats;
    MISSIONREC *rec;
    MISSIONREC *r;
    int i;
    int score;

    if (g_Multiplayer) {
        PILOTF(g_Pilot, int, 0x2270) += go.n[17];
        PILOTF(g_Pilot, int, 0x2274) += go.n[18];
        PILOTF(g_Pilot, int, 0x2278) += go.n[19];
        PILOTF(g_Pilot, int, 0x227c) += go.n[20];
        PILOTF(g_Pilot, int, 0x2280) += go.n[21];
        PILOTF(g_Pilot, int, 0x2288) += go.n[23];
        PILOTF(g_Pilot, int, 0x228c) += go.n[24];
        PILOTF(g_Pilot, int, 0x2290) += go.n[25];
        PILOTF(g_Pilot, int, 0x2294) += go.n[26];
        PILOTF(g_Pilot, int, 0x2298) += go.n[27];
        PILOTF(g_Pilot, int, 0x229c) += go.n[28];
        PILOTF(g_Pilot, int, 0x22a0) += go.n[29];
        PILOTF(g_Pilot, int, 0x22a4) += go.n[30];
        PILOTF(g_Pilot, int, 0x22a8) += go.n[31];
        PILOTF(g_Pilot, int, 0x22ac) += go.n[32];
        PILOTF(g_Pilot, int, 0x22b4) += go.n[34];
        PILOTF(g_Pilot, int, 0x22b8) += go.n[35];
        PILOTF(g_Pilot, int, 0x22bc) += go.n[36];
        PILOTF(g_Pilot, int, 0x22c0) += go.n[37];
        PILOTF(g_Pilot, int, 0x22c4) += go.n[38];
        PILOTF(g_Pilot, int, 0x22c8) += go.n[39];
        PILOTF(g_Pilot, int, 0x22cc) += go.n[40];
        PILOTF(g_Pilot, int, 0x22d0) += go.n[41];
        PILOTF(g_Pilot, int, 0x22d4) += go.n[42];
        PILOTF(g_Pilot, int, 0x22d8) += go.n[43];
        PILOTF(g_Pilot, int, 0x22dc) += go.n[44];
        PILOTF(g_Pilot, int, 0x22e0) += go.n[45];
        if (g_GameType && g_GameType != 4 && g_GameType != 9) {
            if (go.n[2] == go.n[5]) {
                PILOTF(g_Pilot, int, 0x2308)++;
                memset(&g_GameOver, 0, sizeof(g_GameOver));
                goto save;
            }
            PILOTF(g_Pilot, int, 0x230c)++;
        }
        memset(&g_GameOver, 0, sizeof(g_GameOver));
    } else {
        if (!g_9f3710)
            return;
        if (g_CurMission && SAVECAMPAIGN(g_CurMission) > 0) {
            if (go.n[2] == 1) {
                PILOTF(g_Pilot, int, 0x30 + SAVECAMPAIGN(g_CurMission) * 4) = g_9f2468;
                if (g_Pilot->progress[SAVECAMPAIGN(g_CurMission) - 1] < PILOTF(g_CurMission, int, 0x108))
                    g_Pilot->progress[SAVECAMPAIGN(g_CurMission) - 1] = (char)PILOTF(g_CurMission, int, 0x108);
                PILOTF(g_Pilot, int, 0x23a4)++;
            }
            rec = PLAYERMISSIONS(g_Pilot);
            for (i = 0, r = rec; i < 128; i++, r++)
                if (r->used == (unsigned)SAVECAMPAIGN(g_CurMission)
                    && r->unknown01 == (unsigned)PILOTF(g_CurMission, int, 0x108))
                    goto found;
            for (i = 0; i < 128; i++, rec++) {
                if (!rec->used && !rec->unknown01) {
                    memset(rec, 0, sizeof(MISSIONREC));
                    rec->used = (unsigned char)SAVECAMPAIGN(g_CurMission);
                    rec->unknown01 = (unsigned char)PILOTF(g_CurMission, int, 0x108);
                    r = rec;
                    goto found;
                }
            }
            goto totals;
found:
            r->unknown02++;
            if (go.n[2] != 1)
                r->unknown03++;
            score = st.n[7] + st.n[9] + st.n[11] + st.n[13] + st.n[15] + st.n[17] + st.n[19] + st.n[21]
                + st.n[23] + st.n[25] + st.n[27] + st.n[29];
            if (!r->unknown04 || r->unknown04 < score) {
                r->unknown04 = score;
                r->unknown15 = ((unsigned char *)&st)[4];
                r->unknown14 = ((unsigned char *)&st)[0x48];
                r->unknown16 = (short)st.n[28] + (short)st.n[16];
                r->unknown18 = (short)st.n[26] + (short)st.n[14];
                r->unknown0a = (short)st.n[22] + (short)st.n[10];
                r->unknown0e = (short)st.n[3];
                r->unknown08 = (short)st.n[20] + (short)st.n[8];
                r->unknown10 = (short)st.n[4];
                r->unknown0c = (short)st.n[24] + (short)st.n[12];
                r->unknown12 = (short)st.n[5];
            }
        }
totals:
        PILOTF(g_Pilot, int, 0x2310) += go.n[17];
        PILOTF(g_Pilot, int, 0x2314) += go.n[18];
        PILOTF(g_Pilot, int, 0x2318) += go.n[19];
        PILOTF(g_Pilot, int, 0x231c) += go.n[20];
        PILOTF(g_Pilot, int, 0x2320) += go.n[21];
        PILOTF(g_Pilot, int, 0x2328) += go.n[23];
        PILOTF(g_Pilot, int, 0x232c) += go.n[24];
        PILOTF(g_Pilot, int, 0x2330) += go.n[25];
        PILOTF(g_Pilot, int, 0x2334) += go.n[26];
        PILOTF(g_Pilot, int, 0x2338) += go.n[27];
        PILOTF(g_Pilot, int, 0x233c) += go.n[28];
        PILOTF(g_Pilot, int, 0x2340) += go.n[29];
        PILOTF(g_Pilot, int, 0x2344) += go.n[30];
        PILOTF(g_Pilot, int, 0x2348) += go.n[31];
        PILOTF(g_Pilot, int, 0x234c) += go.n[32];
        PILOTF(g_Pilot, int, 0x2354) += go.n[34];
        PILOTF(g_Pilot, int, 0x2358) += go.n[35];
        PILOTF(g_Pilot, int, 0x235c) += go.n[36];
        PILOTF(g_Pilot, int, 0x2360) += go.n[37];
        PILOTF(g_Pilot, int, 0x2364) += go.n[38];
        PILOTF(g_Pilot, int, 0x2368) += go.n[39];
        PILOTF(g_Pilot, int, 0x236c) += go.n[40];
        PILOTF(g_Pilot, int, 0x2370) += go.n[41];
        PILOTF(g_Pilot, int, 0x2374) += go.n[42];
        PILOTF(g_Pilot, int, 0x2378) += go.n[43];
        PILOTF(g_Pilot, int, 0x237c) += go.n[44];
        PILOTF(g_Pilot, int, 0x2380) += go.n[45];
    }
save:
    PILOTF(g_Pilot, int, 0x241c) = g_9f22d0;
    SavePlayers();
}

// The game globals that ApplyGameOptions sets (gameloop.cpp and others).
extern float g_GameGamma;                                    // 0x95b8c0
extern TEXTRES *g_GameTexts;                                 // 0x95b8dc
extern int g_95bb18;                                         // 0x95bb18
extern char g_StateData3[];                                  // 0x9ed6dc
extern char g_PlayerName[];                                  // 0x9f1f28
extern int g_Player9f1f38;                                   // 0x9f1f38
extern int g_Player9f1f3c;                                   // 0x9f1f3c
extern char g_9f1f51[];                                      // 0x9f1f51
extern char g_9f1f62[];                                      // 0x9f1f62
#define g_9f1f82 ((char *)((char *)&g_9f1f62 + 0x20))        // 0x9f1f82
extern char g_Unknown9f1fe8[];                               // 0x9f1fe8
extern char g_SessionName[];                                 // 0x9f2008
extern char g_9f2028[];                                      // 0x9f2028
#define g_9f2039 ((char *)((char *)&g_9f2028 + 0x11))        // 0x9f2039
#define g_9f204a ((char *)((char *)&g_9f2028 + 0x22))        // 0x9f204a
#define g_9f205b ((char *)((char *)&g_9f2028 + 0x33))        // 0x9f205b
#define g_9f206c ((char *)((char *)&g_9f2028 + 0x44))        // 0x9f206c
#define g_9f207d ((char *)((char *)&g_9f2028 + 0x55))        // 0x9f207d
#define g_9f2081 ((char *)((char *)&g_9f2028 + 0x59))        // 0x9f2081
extern int g_Unknown9f209c;                                  // 0x9f209c
extern int g_Unknown9f20a0;                                  // 0x9f20a0
extern float g_9f20a4;                                       // 0x9f20a4, the gamma
extern int g_9f20a8;                                         // 0x9f20a8
extern int g_9f20ac;                                         // 0x9f20ac
struct OPTDETAIL {
    int v[10];
};
#include "blk_detail.h"
extern int g_9f20dc;                                         // 0x9f20dc
extern int g_9f20e0;                                         // 0x9f20e0
extern int g_MouseSpeed;                                     // 0x9f20e4
extern int g_9f20e8;                                         // 0x9f20e8
extern int g_JoyOn;                                          // 0x9f20f0
extern int g_InvertAxis1;                                    // 0x9f20f4
extern int g_9f20f8;                                         // 0x9f20f8
extern int g_InvertAxis2;                                    // 0x9f20fc
extern int g_9f2100;                                         // 0x9f2100
extern int g_InvertAxis3;                                    // 0x9f2104
extern int g_9f2108;                                         // 0x9f2108
extern int g_9f2114;                                         // 0x9f2114
extern int g_Unknown9f211c;                                  // 0x9f211c
extern int g_9f2120;                                         // 0x9f2120
extern int g_Unknown9f2124;                                  // 0x9f2124
extern int g_9f2128;                                         // 0x9f2128
extern int g_9f212c;                                         // 0x9f212c
extern int g_9f2130;                                         // 0x9f2130
extern int g_9f2134;                                         // 0x9f2134
extern int g_DialogVolume;                                   // 0x9f2138
extern int g_SoundVolume;                                    // 0x9f213c
extern int g_9f2140;                                         // 0x9f2140
extern int g_9f2144;                                         // 0x9f2144
extern int g_Player9f2148;                                   // 0x9f2148
extern int g_9f214c;                                         // 0x9f214c
extern unsigned char g_9f2150;                               // 0x9f2150 (links.cpp; here an int)
extern int g_OptionNoFlags;                                  // 0x9f2154
extern int g_OptionNoRecoil;                                 // 0x9f2158
extern int g_OptionNoXhair;                                  // 0x9f215c
extern int g_OptionNoScope;                                  // 0x9f2160
extern int g_9f2164;                                         // 0x9f2164
extern int g_9f2168;                                         // 0x9f2168
extern int g_9f216c;                                         // 0x9f216c
extern int g_9f2170;                                         // 0x9f2170
extern int g_9f2174;                                         // 0x9f2174
extern int g_9f2178;                                         // 0x9f2178
extern int g_9f217c;                                         // 0x9f217c
extern int g_9f2180;                                         // 0x9f2180
extern int g_AutoReload;                                     // 0x9f2184
extern int g_9f218c;                                         // 0x9f218c
extern int g_MaxPlayers;                                     // 0x9f2198
extern int g_9f219c;                                         // 0x9f219c
extern int g_9f21a8;                                         // 0x9f21a8
extern int g_9f21ac;                                         // 0x9f21ac
extern int g_9f21b0;                                         // 0x9f21b0
extern int g_9f21b4;                                         // 0x9f21b4
extern int g_9f21b8;                                         // 0x9f21b8
extern int g_9f21bc;                                         // 0x9f21bc
extern int g_9f21c0;                                         // 0x9f21c0
extern int g_9f21c4;                                         // 0x9f21c4
extern int g_9f21c8;                                         // 0x9f21c8
extern int g_9f21cc;                                         // 0x9f21cc
extern int g_9f21d0;                                         // 0x9f21d0
extern int g_9f21d4;                                         // 0x9f21d4
extern int g_9f21d8;                                         // 0x9f21d8
extern int g_9f21e0;                                         // 0x9f21e0
extern int g_FlagReturn;                                     // 0x9f21e4
extern int g_9f21ec;                                         // 0x9f21ec
extern int g_9f21f0;                                         // 0x9f21f0
extern int g_9f21f4;                                         // 0x9f21f4
extern int g_9f21f8;                                         // 0x9f21f8
extern int g_9f21fc;                                         // 0x9f21fc
extern int g_9f2200;                                         // 0x9f2200
extern int g_9f2204;                                         // 0x9f2204
extern int g_9f2208;                                         // 0x9f2208
extern int g_MinPing;                                        // 0x9f220c
extern int g_MinPingOn;                                      // 0x9f2210
extern int g_MaxPing;                                        // 0x9f2214
extern int g_MaxPingOn;                                      // 0x9f2218
extern int g_DirtyLevel;                                     // 0x9f221c
extern int g_DirtyMode;                                      // 0x9f2220
extern char g_CustomText[];                                  // 0x9f2224
extern int g_9f22a4;                                         // 0x9f22a4
extern int g_9f22a8;                                         // 0x9f22a8
extern int g_9f22cc;                                         // 0x9f22cc
struct MACROS {
    char text[10][0x28];
};
extern MACROS g_9f22d8;                                      // 0x9f22d8, the macros of the pilot
extern "C++" char g_9f2470[0x12c];                           // (its file)
#define g_9f2574 (*(int *)((char *)&g_9f2470 + 0x104))       // 0x9f2574
extern int g_Unknown9f259c;                                  // 0x9f259c
extern int g_Unknown9f25a0;                                  // 0x9f25a0
extern int g_9f25a4;                                         // 0x9f25a4
extern char g_9f25a8;                                        // 0x9f25a8
extern char g_9f25aa;                                        // 0x9f25aa
extern char g_9f25ab;                                        // 0x9f25ab
extern char g_9f2f11[0x258];                                 // 0x9f2f11 (not defined yet)
extern int g_SideState[60];                                  // 0x9f316c (gameloop.cpp)
extern char g_StateData1[];                                  // 0x9fa138
extern char g_StateData2[];                                  // 0x9fa93c
extern int g_StateSize1;                                     // 0x9fb3dc
extern int g_StateSize2;                                     // 0x9fb3e0
extern int g_StateSize3;                                     // 0x9fb3e4
extern TEXTRES *g_MissionText;                               // 0xa146e4
extern int g_9f22d0;                                         // 0x9f22d0
extern int g_Player9f2468;                                   // 0x9f2468
extern int g_MissionsOver;                                   // 0x9f52bc
extern "C" char g_NoText[];                                  // 0x71e014 (dcb.cpp)
extern struct SERVERINFO g_ServerInfo;                       // 0x71e4c8 (client.h)
#define g_AirCfg5 ((unsigned char *)&g_ServerInfo + 0x28)    // 0x71e4f0, SERVERINFO.aircfg
extern int g_IsHost;                                         // 0x9f2190
extern "C" {
void LoadoutAvail(int *out, int *def, char *names);          // 0x45f6e0
int ibrowse_GetCookieValue(char *name, char *buf, int size); // IBrowse.dll
int ibrowse_GetCookieBufferData(char *name, char *buf, int size); // IBrowse.dll
}

extern "C" void ApplyGameOptions(void);

// near: the size is equal. The first difference: retail keeps the zero in
// ebx from the first stores (xor ebx,ebx; mov ebx,0x9f209c) and the 1 in
// edx only for the three early stores; ours keeps the 1 in ebx and the
// zero in edx. The cause is later: in the path of a game that is not a
// network game, retail keeps g_CurMission in ebx and its two inline
// CopyString copies use esi and edi (mov $g_9f2f11,ecx; mov ecx,edi;
// sub eax,edi; mov cl,(edi,eax)), ours keeps the mission in edi and the
// copies store with 0x9f2f11(eax) and bl. The copies of the network path
// agree with retail. Tried: a local for the mission, a switch for the
// difficulty (gives a range check), unsigned, eight forms of a second
// inline copy function for that path, orders of the first stores (the
// NoBlood store is after the block copy in retail, but its position
// follows the registers). A test with a global in place of the two late
// constants 1 gave retail's registers for the head: the late 1 must not
// win ebx.
// 0x4daf30: sets the globals of the game from the options and the pilot:
// the display, the sound, the controls, the character and the loadout (of
// the class in a network game), the cookies of the browser (a game of
// NovaWorld), the settings of the server, the title of the mission.
void ApplyGameOptions(void)
{
    char *p;
    TEXTENTRY *e;
    char **t;
    char c;
    int n;
#ifndef DFSRC_LC
    char name[0x10];
#endif

    g_9f25a8 = (char)g_Options.NoBlood;
    g_Unknown9f20a0 = g_Options.game_res;
    g_9f20a4 = g_GameGamma;
    g_9f20ac = g_Options.window_size;
    g_9f2130 = g_Options.turbo;
    g_9f20a8 = g_Options.unknown084;
    g_9f2120 = g_Options.hud_color_index;
    g_Unknown9f2124 = g_Options.hud_detail;
    g_Unknown9f211c = g_Options.crosshairs;
    g_9f212c = g_Options.showgun;
    g_Unknown9f259c = g_Options.crosshairs_color;
    g_9f2128 = g_Options.picinpic;
    g_Unknown9f209c = 0;
    g_Unknown9f25a0 = 1;
    *(OPTDETAIL *)&g_Details = *(OPTDETAIL *)&g_Options.terrain_detail;
    g_9f25ab = (char)g_Options.NoSmoke;
    g_9f25aa = (char)g_Options.NoCasings;
    g_SoundVolume = g_Options.SFXLevel;
    g_DialogVolume = g_Options.DialogueLevel;
    g_9f2140 = PILOTF(g_Pilot, int, 0x2428);
    g_9f2144 = PILOTF(g_Pilot, int, 0x242c);
    g_JoyOn = g_Pilot->unknown2400;
    g_InvertAxis1 = g_Pilot->unknown2404;
    if (g_Pilot->unknown2400 && (g_9f2114 = 1, g_Pilot->unknown240c))
        ;
    else
        g_9f2114 = 0;
    if ((g_Pilot->unknown2448 & 1) || (g_9f20dc = 0, g_Pilot->unknown2444 & 1))
        g_9f20dc = 1;
    g_9f20e0 = g_Pilot->unknown23fc;
    g_MouseSpeed = PILOTF(g_Pilot, int, 0x23f8);
    g_9f20e8 = g_Pilot->unknown2430 + 0x80;
    g_9f22d0 = g_Pilot->unknown241c;
    g_9f2100 = g_Pilot->unknown2418;
    g_InvertAxis3 = g_Pilot->unknown2410;
    g_9f20f8 = g_Pilot->unknown2408;
    g_InvertAxis2 = g_Pilot->unknown2414;
    g_9f2108 = g_Pilot->unknown2450;
    g_9f25a4 = g_Options.player_index;
    StrCopy(g_PlayerName, g_Pilot->name, 0x10);
    if (g_Multiplayer) {
        if (!g_MissionsOver) {
            if (g_Pilot->unknown14 < 5)
                g_Pilot->unknown14 = 5;
            else if (g_Pilot->unknown14 > 12)
                g_Pilot->unknown14 = 12;
            *(int *)&g_9f2150 = g_Pilot->unknown14;
        }
    } else {
        if (!g_CurMission || ((*(int *)&g_9f2150 = PILOTF(g_CurMission, int, 0x728)) != 1
                              && *(int *)&g_9f2150 != 2 && *(int *)&g_9f2150 != 3 && *(int *)&g_9f2150 != 4))
            *(int *)&g_9f2150 = 1;
    }
    if (g_Multiplayer) {
            if (g_MissionsOver)
                goto skip;
            n = g_Pilot->unknown14;
            if (n >= 5 && n <= 8)
                p = g_Pilot->loadout[n - 4];
            else if (n >= 9 && n <= 12)
                p = g_Pilot->loadout[n - 8];
            else
                p = g_NoText;
            if (*p)
                CopyString(g_9f2f11, p, 0x258);
            else {
                switch (*(int *)&g_9f2150) {
                case 5:
                case 9:
                    CopyString(g_9f2f11, g_DefLoadout[2], 0x258);
                    break;
                case 6:
                case 10:
                    CopyString(g_9f2f11, g_DefLoadout[3], 0x258);
                    break;
                case 7:
                case 11:
                    CopyString(g_9f2f11, g_DefLoadout[4], 0x258);
                    break;
                case 8:
                case 12:
                    CopyString(g_9f2f11, g_DefLoadout[5], 0x258);
                    break;
                }
            }
            LoadoutAvail(g_SideState, g_Options.avail, 0);
            goto skip;
    }
    p = g_Pilot->loadout[0];
    if (!*p) {
        if (!g_CurMission || !*(p = g_CurMission->loadout))
            CopyString(g_9f2f11, g_DefLoadout[1], 0x258);
        else
            CopyString(g_9f2f11, p, 0x258);
    } else
        CopyString(g_9f2f11, p, 0x258);
    LoadoutAvail(g_SideState, g_CurMission ? (int *)((char *)g_CurMission + 0x61c) : 0, 0);
skip:
    g_9f2574 = g_Options.unknown004;
    g_AutoReload = g_Pilot->unknown245c;
    if (g_95bb18)
        g_AutoReload = 0;
    g_StateSize1 = 0;
    g_StateSize2 = 0;
    g_StateSize3 = 0;
#ifndef DFSRC_LC
    if (g_9f218c == 1) {
        name[0] = 0;
        ibrowse_GetCookieValue("CHAR", name, 0xf);
        if (name[0])
            strcpy(g_PlayerName, name);
        g_StateSize1 = ibrowse_GetCookieBufferData("NW*", g_StateData1, 0x800);
        g_StateSize3 = ibrowse_GetCookieBufferData("PUB*", g_StateData3, 0x800);
        g_StateSize2 = ibrowse_GetCookieBufferData("PUB*", g_StateData2, 0x800);
    }
#endif
    g_MaxPlayers = g_Options.maxplayers;
    if (g_Options.dedicated)
        g_MaxPlayers = g_Options.maxplayers + 1;
    if (g_Options.mp_service == 1 && g_Options.maxplayers > 0x33)
        g_MaxPlayers = 0x33;
    g_9f21a8 = g_Options.max_team_lives;
    g_9f21e0 = g_Options.mp_usealtnwport;
    g_9f21ac = 65000;
    if (g_Options.max_kills != 500)
        g_9f21ac = g_Options.max_kills;
    g_9f21b0 = g_Options.team_req;
    g_9f21c0 = g_Options.mp_numteams;
    g_9f21d0 = g_Options.startdelay;
    g_9f21d4 = g_Options.destroybuild;
    g_9f21f8 = g_Options.hostrequiresnovaworldlogin;
    g_9f21fc = g_Options.oneshotonekill;
    g_9f2200 = g_Options.fatbullets;
    g_9f2204 = g_Options.unknown3a0;
    g_9f2208 = g_Options.lanmode;
    g_9f21f4 = g_Options.allowcustomskins;
    StrCopy(g_CustomText, g_Options.servermsg, 0x80);
    g_9f21f0 = g_Options.sendplayerlist;
    g_MinPingOn = g_Options.dominpingcheck;
    g_MinPing = g_Options.minping;
    g_MaxPing = g_Options.maxping;
    g_MaxPingOn = g_Options.domaxpingcheck;
    g_DirtyLevel = g_Options.dirtyupstream;
    if (g_Options.dirtyupstream < 0)
        g_DirtyLevel = 0;
    else if (g_Options.dirtyupstream > 5)
        g_DirtyLevel = 5;
    g_9f22a4 = g_Options.numallowablefriendlykills;
    g_DirtyMode = g_Options.dirtyupstreampost;
    g_9f21b4 = g_Options.time_limit;
    g_9f219c = g_Options.replay;
    g_FlagReturn = g_Options.flagreturntime;
    g_9f21bc = g_Options.timeout;
    g_9f21d8 = g_Options.deathmes;
    g_9f21b8 = g_Options.koth_limit;
    g_9f21c4 = g_Options.mp_verbose;
    strcpy(g_9f1f51, g_Options.team_password);
    g_9f22a8 = g_Options.teamchange_time;
    g_9f21ec = g_Options.ping;
    if (!g_Multiplayer) {
        g_OptionNoFlags = PILOTF(g_Pilot, int, 0x23b0);
        g_OptionNoRecoil = PILOTF(g_Pilot, int, 0x23b4);
        g_OptionNoXhair = PILOTF(g_Pilot, int, 0x23bc);
        g_OptionNoScope = PILOTF(g_Pilot, int, 0x23b8);
        g_Player9f2148 = g_Pilot->unknown23c4;
        g_9f214c = PILOTF(g_Pilot, int, 0x23c0);
        g_9f21c8 = PILOTF(g_Pilot, int, 0x23c8);
        g_9f217c = g_Pilot->unknown23cc;
    } else if (!g_IsHost) {
        g_OptionNoFlags = g_Options.mp_NoCharAbilities;
        g_OptionNoRecoil = g_Options.mp_NoWeaponRecoil;
        g_OptionNoXhair = g_Options.mp_NoCrossHairSpread;
        g_OptionNoScope = g_Options.mp_NoScopeDrift;
        g_Player9f2148 = g_Options.mp_gpsicons;
        g_9f214c = g_Options.mp_wind;
        g_9f2164 = g_Options.mp_DroppedWeaponDisappear;
        g_9f21c8 = g_Options.mp_NoDropWeapons;
        g_9f21cc = g_Options.mp_NoRespawnWithPrimary;
        g_9f217c = 0;
    } else {
        g_OptionNoFlags = g_Options.mp_NoCharAbilities;
        g_OptionNoRecoil = g_Options.mp_NoWeaponRecoil;
        g_OptionNoXhair = g_Options.mp_NoCrossHairSpread;
        g_OptionNoScope = g_Options.mp_NoScopeDrift;
        g_Player9f2148 = g_Options.mp_gpsicons;
        g_9f214c = g_Options.mp_wind;
        g_9f2164 = g_Options.mp_DroppedWeaponDisappear;
        g_9f21c8 = g_Options.mp_NoDropWeapons;
        g_9f21cc = g_Options.mp_NoRespawnWithPrimary;
        g_9f217c = 0;
    }
    g_Player9f1f38 = g_Faces[g_Pilot->unknown2264].face;
    g_Player9f1f3c = g_Faces[g_Pilot->unknown2264].female;
    g_9f21c0 = g_Options.mp_numteams;
    g_9f21b0 = g_Options.team_req;
    if (g_CurMission && SAVECAMPAIGN(g_CurMission))
        g_Player9f2468 = 0;
    strncpy(g_Unknown9f1fe8, g_Options.game_name, 0x1f);
    strncpy(g_SessionName, g_Options.game_name, 0x1f);
    strncpy(g_9f2028, g_Options.host_password, 0x1f);
    strncpy(g_9f207d, g_Options.country, 3);
    strncpy(g_9f2081, g_Options.msg, 0x20);
    strncpy(g_9f1f51, g_Options.team_password, 0x11);
    strncpy(g_9f2039, g_Options.red_password, 0x11);
    strncpy(g_9f204a, g_Options.blue_password, 0x11);
    strncpy(g_9f205b, g_Options.yellow_password, 0x11);
    strncpy(g_9f206c, g_Options.violet_password, 0x11);
    g_9f22cc = 0;
    g_9f22d8 = *(MACROS *)g_Pilot->macros;
    if (g_GameTexts) {
        fmem_Free(g_GameTexts);
        g_GameTexts = 0;
    }
    sprintf(g_9f1f82, g_9f1f62);
    p = strtok(g_9f1f82, ".");
    if (p)
        sprintf(g_9f1f82, p);
    t = GetText(g_MissionText, "TITLE", g_9f1f82);
    if (*t) {
        strncpy(g_9f1f82, *t, 0x3f);
        p = strrchr(g_9f1f82, '\r');
        if (p)
            *p = 0;
    }
    e = 0;
    p = strrchr(g_9f1f62, '.');
    if (p) {
        c = *p;
        *p = 0;
        e = text_Find(g_MissionText, "TITLE", g_9f1f62);
        *p = c;
    }
    memset(g_Unknown9f1fe8, 0, 0x20);
    if (!e) {
        n = 0x1f;
        p = g_9f1f62;
    } else {
        p = strchr(e->text, '\r');
        if (!p || (n = p - e->text) > 0x1f)
            n = 0x1f;
        p = e->text;
    }
    strncpy(g_Unknown9f1fe8, p, n);
    if (g_Pilot->unknown2434 == 0) {
        g_9f2134 = 0;
        g_9f212c = 2;
    } else if (g_Pilot->unknown2434 == 1) {
        g_9f2134 = 0;
        g_9f212c = 3;
    } else if (g_Pilot->unknown2434 == 2)
        g_9f2134 = 1;
    if (g_Pilot->unknown2438 == 0)
        g_9f2168 = 6;
    else if (g_Pilot->unknown2438 == 1)
        g_9f2168 = 4;
    g_9f2170 = g_Pilot->unknown2440;
    if (g_Pilot->unknown2444)
        g_9f216c = 1;
    g_9f2174 = g_Pilot->unknown2454;
    g_9f2178 = g_Pilot->unknown2458;
    g_9f2180 = g_Pilot->unknown2460;
    g_AirCfg5[0] = 1;
    g_AirCfg5[1] = 1;
    g_AirCfg5[2] = 1;
    g_AirCfg5[3] = 1;
    g_AirCfg5[4] = 1;
    g_9f217c = g_Pilot->unknown23cc;
}
