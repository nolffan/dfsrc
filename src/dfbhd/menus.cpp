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

extern "C" int ParseTextFile(char *file, PARSEFN fn);       // 0x4c63f0
extern "C" int Unknown45eac0(char *name);                    // 0x45eac0
extern "C" void StrCopy(char *dst, char *src, int size);     // 0x446ed0

extern int g_VideoMem;                                       // 0x95b83c
extern int g_VideoCard;                                      // 0x95b84c
extern char *g_DefGameName;                                  // 0x646888
extern char g_HaveFgn2;                                      // 0x9f2f0c
extern char *g_a63b61c;                                      // 0x63b61c
extern char g_DefLoadout[6][0x258];                          // 0x643700
extern char g_HaveJoyAxis0;                                  // 0xe93730
extern char g_HaveJoyAxis1;                                  // 0xe93731
extern char g_HaveJoyAxis2;                                  // 0xe93732

int g_NumKeys;                                               // 0xa11758
KEYDEF g_KeyDefs[190];                                          // 0xa11760
TEXTRES *g_GameText;                                         // 0xa146e0
PLAYER g_Players[5];                                         // 0xa146e8

OPTIONS g_Options;                                           // 0xa341b8
int g_PlayersFlag;                                           // 0xa346f4
char *g_UnknownText;                                              // 0xa346f8
int g_a34708;                                                // 0xa34708
int g_MenusInit;                                             // 0xa3470c
int g_a34714;                                                // 0xa34714
int g_a34718;                                                // 0xa34718
int g_a34720;                                                // 0xa34720
HANDLE g_MenuMutex;                                          // 0xa3471c
PLAYER *g_Pilot;                                             // 0xa34828

// 0x4d7590: copies src to dst, at most size characters (and the zero
// that ends src).
void CopyString(char *dst, char *src, int size)
{
    char *s = src;
    char last = 0;
    int i = 0;

    if (dst && s) {
        for (; i < size; i++) {
            dst[i] = *s;
            if (*s == 0 && last == 0)
                break;
            last = *s++;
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

    menus_Load();
    menus_Open();
    g_a34708 = 1;
    Unknown467ca0(g_Options.unknown13c);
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
        Unknown4f90c0(0x400);
        Unknown4fc100(0, 0, 1);
        Ghw_SetBackColor(0xffffff);
        Ghw_SetBlendMode(0);
        Unknown50c7f0();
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
        Unknown50c8c0();
        Unknown4f9910();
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
    fprintf(f, "gamma            = %.1f\n", g_Gamma);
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
}

// 0x4d87d0: reads dfv.cfg; the defaults if it is not of version 8.
void LoadOptions(void)
{
    ResetOptions();
    g_Options.version = -1;
    ParseTextFile("dfv.cfg", ParseOptions);
    if (g_Options.version != 8)
        ResetOptions();
    CheckOptions();
    g_Gamma = g_Options.gamma;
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
    if (g_Options.bit_depth < 1)
        g_Options.bit_depth = 1;
    else if (g_Options.bit_depth > 3)
        g_Options.bit_depth = 3;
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
            g_Options.res1600x1200 = 1;
    } else if (!_stricmp(t->token[0], "hw3d_res2048x1536")) {
        // Retail bug: the keys of 1920x1440 and 2048x1536 set the bit of
        // 1600x1200.
        if (atoi(t->token[2]) == 1)
            g_Options.res1600x1200 = 1;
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
        i = Unknown45eac0(t->token[0] + 6);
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
    if (g_HaveJoyAxis0) {
        p->unknown2450 = 1;
        if (g_HaveJoyAxis2)
            p->unknown2418 = 1;
        if (g_HaveJoyAxis1)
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
    if (g_Options.player_index < 0 || g_Options.player_index > 5)
        g_Options.player_index = 0;
    g_Pilot = &g_Players[g_Options.player_index];
}
