// gameloop.cpp -- the frame of the game: the description of the session
// (its key, its id, its names), the loop that runs one frame of the game
// ("Game Loop"), the end of a game and the menus that the frame opens.
// Reconstructed for dfsrc from dfbhd.exe (0x4b4380..0x4b57e0). The name
// of the file is ours.

#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "object.h"
#include "game.h"

extern "C" {
void StrCopy(char *dst, char *src, int size);                // 0x446ed0
void DebugPrint(char *text);                                 // 0x5aaff0
char *CurrentMenu(void);                                     // 0x4bf250
void SetGameMenu(char *name);                                  // 0x4bf120
void FreeObject(OBJECT *obj);                                // 0x4418b0
int Unknown423730(char *buffer, int size, int a);            // 0x423730
void Unknown4238a0(int msg, int a, int b, char *buffer, int size); // 0x4238a0
void Unknown4255d0(void);                                    // 0x4255d0
void Unknown568fc0(void);                                    // 0x568fc0
int ReadKey(void);                                           // 0x56a320
void Unknown423f90(void);                                    // 0x423f90
void Unknown449410(void);
void Unknown4b6bd0(void);
void Unknown460240(void);
void Unknown460200(void);
void Unknown4a8060(void);
void Unknown48b530(void);
void Unknown40f460(void);
void Unknown48b000(void);
void Unknown4bd8a0(void);
void Unknown5610b0(void);
void Unknown56ba30(void);
void Unknown4bd7c0(void);
void Unknown4f65c0(void);
void Unknown52aef0(void);
void Unknown4ebc30(void);
void Unknown5382e0(void);
void Unknown501550(void);
void Unknown55ceb0(void);
void Unknown518980(void);
void Unknown51ea70(void);
void Unknown542570(void);
void Unknown4ebbe0(void);
void Unknown527160(void);
void Unknown55cec0(void);
void Unknown518a90(void);
void Unknown51eb80(void);
void Unknown5425a0(void);
void Unknown4f6640(void);
void Unknown52a970(void);
void Unknown4ed760(void);
void Unknown51eb60(void);
void Unknown536190(void);
void Unknown5425c0(void);
void Unknown536f60(void);
void Unknown445090(void);
void Unknown4da7a0(void);
void Unknown4a3180(void);
void Unknown4f6b60(void *p);
void Unknown518730(void);
void Unknown467a70(void);
void Unknown542640(void);
void Unknown5acdc0(int a);
void Unknown51de40(void);
void Unknown4f6560(void);
void Unknown527190(void);
void Unknown50e7d0(void);
void Unknown5016d0(void);
void Unknown4ea620(void);
void Unknown46c1f0(void);
void Unknown4f9910(void);
void Unknown406860(void);
void Unknown4085c0(void);
void Unknown414c30(void);
void Unknown55c820(void);
void Unknown466cf0(void);
void Unknown5a9370(void);
void Unknown413090(void);
void Unknown567600(int a);
void Unknown5ab250(int a, int b);
int Unknown52ce00(void);
void Unknown480340(void);
int Unknown4dc2b0(void);
void Unknown5678f0(void);
void Unknown431c90(void);
void Unknown443140(int a);
int Unknown4c7b20(void);
void Unknown428b00(void);
int Unknown4a44f0(void);
void Unknown461f90(int frame);
void Unknown4240c0(void);
void Unknown4be2b0(void);
void Unknown4be290(void);
void Unknown48b030(void);
void Unknown4aabd0(void);
int Unknown425830(void);
void Unknown472ab0(int frame);
void Unknown444890(void);
void Unknown4f69f0(void);
void Unknown536f90(int x, int y, int z);
void Unknown4280f0(void);
void Unknown428230(void);
void Unknown43bd80(void);
void Unknown4c8df0(void);
void Unknown55c830(int frame);
void Unknown5432c0(void);
void Unknown462c60(void);
void Unknown425810(int *p);
void Unknown4bdbf0(int frame);
void Unknown449470(int frame);
void Unknown4bd850(void);
void Unknown4b9460(int a);

int GameLoop(void);
void *TextFind(int table, char *section, char *key);         // 0x565120
EFFECT *SpawnParticle(PARTICLE *particle, int flags);        // 0x55bf40
EFFECT *SpawnNamedEffect(int a, int b, int x, int y, int z, char *name); // 0x55c130
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void PlaceMatrixEx(MATRIX *m, PLACE *place, int a);          // 0x55f260
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out);       // 0x560240
void Unknown441a80(OBJECT *obj);
void Unknown4ec190(OBJECT *obj);
char *GameText(char *section, char *key);
char *MenuTextDefault(char *section, char *key, char *def);
char *MenuText(char *section, char *key);
char *GameText2(char *section, char *key);
char *MenuText2Default(char *section, char *key, char *def);
void GameLoopInit(void);
void StartPointEffects(OBJECT *obj);
void Unknown4b5100(void);
int CharItem(int character, int slot);                       // 0x418f20
int ItemIndex(int id);                                       // 0x466cc0
void LoadItem(int item);                                     // 0x43d6a0
void Unknown43d680(void);
int Unknown5a9410(void);
void DrawLoadScreen(int value);                              // 0x4b8ba0
void Unknown467680(void);
void Unknown423ab0(int index, int a, int b);
void Unknown441ad0(OBJECT *obj);
void LoadAnimMap(char *name, int magic, int a);              // 0x413260
void Unknown414840(MODEL *model);
void Unknown414960(OBJECT *obj);
int Unknown444ff0(void);
void Unknown443730(void);
void ReloadObjects(int show);
void StartAllPointEffects(void);
void EndGame(void);
void Unknown4b4900(void);
void Unknown4b4960(void);
}

class CScore;
struct CLIENTSTATE {
    void Unknown427bb0(void);                                // 0x427bb0
};
struct SCOREINFO {
    void Unknown4c24b0(void);                                // 0x4c24b0
};

struct UNKNOWN0C {
    int a, b, c;
};

extern int g_IsServer;                                       // 0x9f2188
extern int g_Multiplayer;                                    // 0x9f2190
extern int g_Dedicated;                                      // 0x9f2194
extern int g_MaxPlayers;                                     // 0x9f2198
extern int g_GameType9f219c;                                 // 0x9f219c
extern int g_Unknown9f21a4;                                  // 0x9f21a4
extern char g_SessionName[];                                 // 0x9f2008
extern char g_Unknown9f1f62[];                               // 0x9f1f62
extern char g_Unknown9f1fe8[];                               // 0x9f1fe8
extern int g_Unknowna34390;                                  // 0xa34390
extern int g_Unknown9ed5dc;                                  // 0x9ed5dc
extern int g_Unknown7c7274;                                  // 0x7c7274
extern char g_Unknown71e0b8[];                               // 0x71e0b8
extern int g_Unknown71e4b8;                                  // 0x71e4b8
extern int g_Unknown71e4c0;                                  // 0x71e4c0
extern int g_Unknown9f36a0;                                  // 0x9f36a0
extern int g_Unknown9f369c;                                  // 0x9f369c
extern SCOREINFO g_ScoreInfo;                                // 0xa033c8
extern int g_Unknown9fa938;                                  // 0x9fa938
extern int g_GameState;                                      // 0x9f3704
extern char g_Unknown9f2f0d;                                 // 0x9f2f0d
extern CLIENTSTATE g_Client;                                 // 0x71f288
extern int g_Unknownf65528;                                  // 0xf65528
extern int g_Unknown95b850;                                  // 0x95b850
extern int g_Unknown9f209c;                                  // 0x9f209c
extern int g_Unknown9f20a0;                                  // 0x9f20a0
extern int g_Unknown9f72e0;                                  // 0x9f72e0
extern int g_Unknown9f3744;                                  // 0x9f3744
extern int g_Unknown9f2468;                                  // 0x9f2468
extern UNKNOWN0C g_Unknown95b9b0[4];                         // 0x95b9b0
extern int g_Unknown9fb148;                                  // 0x9fb148
extern OBJECT *g_Objects;                                    // 0x715900
extern OBJECT *g_ObjectsB;                                   // 0x715904
extern OBJECT *g_Objects2;                                   // 0x715908
extern int g_Unknown9f25a0;                                  // 0x9f25a0
extern int g_Unknown9f259c;                                  // 0x9f259c
extern int g_Unknown9f211c;                                  // 0x9f211c
extern int g_Unknowna03398;                                  // 0xa03398
extern int g_Unknownf65504;                                  // 0xf65504
extern int g_Unknown655d7c;                                  // 0x655d7c
extern int g_Unknown9f528c;                                  // 0x9f528c
extern int g_Unknown9fb14c;                                  // 0x9fb14c
extern int g_Unknown9fb290;                                  // 0x9fb290
extern int g_Unknown9f5294;                                  // 0x9f5294
extern int g_MouseX;                                         // 0xf655ec
extern int g_MouseY;                                         // 0xf655f0
extern int g_Unknowna02248;                                  // 0xa02248
extern int g_Unknowna0224c;                                  // 0xa0224c
extern int g_Unknown9f3750;                                  // 0x9f3750
extern int g_Unknown9fb280;                                  // 0x9fb280
extern int g_Unknown7c72bc;                                  // 0x7c72bc
extern int g_Unknown7c72c0;                                  // 0x7c72c0
extern int g_Unknown9f3748;                                  // 0x9f3748
extern int g_Frame;                                          // 0x9f374c
extern int g_Unknown9dae0c;                                  // 0x9dae0c
extern int g_Unknown9f3740;                                  // 0x9f3740
extern int g_Unknown9f3710;                                  // 0x9f3710
extern OBJECT *g_Player;                                     // 0x96c290
extern short g_Unknown7c7248;                                // 0x7c7248
extern short g_Unknown7c7246;                                // 0x7c7246
extern int g_Unknown7f2dd4;                                  // 0x7f2dd4
extern int g_Unknown9fb400;                                  // 0x9fb400
extern int g_Unknown9f3720;                                  // 0x9f3720
extern int g_Unknown9f3724;                                  // 0x9f3724
extern int g_Unknown9f3728;                                  // 0x9f3728
extern int g_Unknown9f3734;                                  // 0x9f3734
extern int g_Unknown9f3738;                                  // 0x9f3738
extern int g_Unknownf655a8;                                  // 0xf655a8
extern int g_Unknown9f372c;                                  // 0x9f372c
extern int g_Unknown9f36b0;                                  // 0x9f36b0
extern int g_Unknown95baf0;                                  // 0x95baf0
extern int g_MenuTexts;                                      // 0x95b8d4
extern int g_MenuTexts2;                                     // 0x95b8d8
extern int g_GameTexts;                                      // 0x95b8dc
extern int g_DebugFlags;                                     // 0x9f3718
extern char g_EmptyText1[];                                  // 0x9fb404
extern char g_EmptyText2[];                                  // 0x9fb408
extern char g_EmptyText3[];                                  // 0x9fb410
extern int g_Unknown9fb3f8;                                  // 0x9fb3f8
extern int g_NumObjectsB;                                    // 0x70dddc
extern int g_NumObjects2;                                    // 0x683f14
extern int g_NumObjects;                                     // 0x683f10
extern int g_Unknown71571c;                                  // 0x71571c
extern unsigned char g_Character;                            // 0x9f2150
extern int g_LoadProgress;                                   // 0x9fb424
extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8

// The description of the session (0xb0 bytes, g_Session at 0x9fb150).
struct SESSION {
    unsigned char key[32];                      // +0x00, random
    int id;                                     // +0x20, random, not 0
    int maxplayers;                             // +0x24, at most 51
    int unknown28;                              // +0x28
    int port;                                   // +0x2c
    char name[32];                              // +0x30
    char unknown50[32];                         // +0x50
    char unknown70[32];                         // +0x70
    unsigned char key2[32];                     // +0x90, random

    SESSION() { memset(this, 0, sizeof(*this)); Reset(); }
    void Reset(void);
    void Start(void);
};

SESSION g_Session;                                           // 0x9fb150

// 0x4b43f0: clears the session and sets the number of players.
void SESSION::Reset(void)
{
    memset(this, 0, sizeof(*this));
    id = 0;
    maxplayers = g_MaxPlayers;
    if (!g_Dedicated)
        maxplayers--;
    if (maxplayers > 51)
        maxplayers = 51;
    unknown28 = g_Unknown9f21a4;
}

// 0x4b4440: starts a session: on a server makes its keys and its id; on
// a client waits for the answer of the server.
void SESSION::Start(void)
{
    int i;
    int time;

    memset(this, 0, sizeof(*this));
    id = 0;
    maxplayers = g_MaxPlayers;
    if (!g_Dedicated)
        maxplayers--;
    if (maxplayers > 51)
        maxplayers = 51;
    unknown28 = g_Unknown9f21a4;
    if (g_Multiplayer) {
        for (i = 0; i < 32; i++)
            key[i] = (unsigned char)((GetTickCount() * rand()) >> 8);
        id = (GetTickCount() * GetTickCount()) & 0xffff;
        while (!id)
            id = (GetTickCount() * GetTickCount()) & 0xffff;
        if (g_IsServer)
            port = g_Unknowna34390;
        else
            port = 0x4204;
        StrCopy(name, g_SessionName, 32);
        StrCopy(unknown50, g_Unknown9f1f62, 32);
        StrCopy(unknown70, g_Unknown9f1fe8, 32);
        for (i = 0; i < 32; i++)
            key2[i] = (unsigned char)((GetTickCount() * rand()) >> 8);
        g_Unknown7c7274 = ++g_Unknown9ed5dc;
        return;
    }
    g_Unknown71e4b8 = Unknown423730(g_Unknown71e0b8, 0x400, 0);
    Unknown4238a0(0x39, 1, -1, g_Unknown71e0b8, g_Unknown71e4b8);
    g_Unknown71e4c0 = 0;
    time = GetTickCount();
    Unknown4255d0();
    while (!g_Unknown71e4c0) {
        int c;

        if (g_Unknown9f36a0)
            return;
        Unknown568fc0();
        c = ReadKey();
        if (c && (char)c == 27) {
            g_Unknown9f36a0 = 1;
            return;
        }
        Unknown423f90();
        if (g_Unknown9f369c)
            return;
        if ((int)GetTickCount() - time > 50) {
            time = GetTickCount();
            Unknown4255d0();
        }
    }
}

// near: the blocks of the client and of the listen server are in the
// other order (VC6 puts the short block first; source shape not found).
// 0x4b4610: ends the game and frees what the mission loaded.
void EndGame(void)
{
    int reload;
    int i;

    Unknown449410();
    g_ScoreInfo.Unknown4c24b0();
    DebugPrint("Sniper_Clear()\n");
    reload = 0;
    if (CurrentMenu() == "Post Menu") {
        if (g_IsServer && g_Multiplayer && (g_GameType9f219c == 1 || g_GameType9f219c == 2))
            reload = 0;
        else
            reload = 1;
    }
    if (!g_Unknown9fa938 && reload) {
        Unknown4b6bd0();
        GetTickCount();
    }
    Unknown460240();
    Unknown460200();
    Unknown4a8060();
    Unknown48b530();
    Unknown40f460();
    if (g_GameState == 8) {
        g_Unknown9f2f0d = 1;
        Unknown48b000();
    } else
        g_Unknown9f2f0d = 0;
    Unknown4bd8a0();
    Unknown5610b0();
    Unknown56ba30();
    Unknown4bd7c0();
    if (g_IsServer && g_Multiplayer && !g_Dedicated) {
        Unknown55ceb0();
        Unknown518980();
        Unknown542570();
    } else {
        g_Client.Unknown427bb0();
        Unknown4f65c0();
        Unknown52aef0();
        Unknown4ebc30();
        Unknown5382e0();
        Unknown501550();
        Unknown5382e0();
        Unknown55ceb0();
        Unknown518980();
        Unknown51ea70();
        Unknown5382e0();
        Unknown542570();
        Unknown4ebbe0();
        Unknown527160();
        Unknown55cec0();
        Unknown518a90();
        Unknown51eb80();
        Unknown5382e0();
        Unknown5425a0();
        Unknown4f6640();
        Unknown52a970();
        Unknown4ed760();
        Unknown5382e0();
        Unknown51eb60();
        Unknown536190();
        Unknown5425c0();
    }
    Unknown536f60();
    if (g_Multiplayer)
        Unknown445090();
    g_Unknown9f209c = g_Unknownf65528;
    g_Unknown9f20a0 = g_Unknown95b850;
    if (!g_IsServer && g_Unknown9f72e0 == 1)
        g_Unknown9f2468 = g_Unknown9f3744;
    Unknown4da7a0();
    if (g_Multiplayer)
        Unknown4a3180();
    Unknown4f6b60(&g_Unknown95b9b0[0]);
    Unknown4f6b60(&g_Unknown95b9b0[1]);
    Unknown4f6b60(&g_Unknown95b9b0[2]);
    Unknown4f6b60(&g_Unknown95b9b0[3]);
    Unknown518730();
    Unknown467a70();
    Unknown542640();
    if (g_Unknown9fb148) {
        Unknown5acdc0(g_Unknown9fb148);
        g_Unknown9fb148 = 0;
    }
    Unknown51de40();
    Unknown4f6560();
    Unknown527190();
    Unknown50e7d0();
    Unknown5016d0();
    Unknown4ea620();
    Unknown46c1f0();
    Unknown4f9910();
    Unknown406860();
    Unknown4085c0();
    for (i = 0; i < 256; i++)
        FreeObject(&g_Objects[i]);
    for (i = 0; i < 1200; i++)
        FreeObject(&g_ObjectsB[i]);
    for (i = 0; i < 1200; i++)
        FreeObject(&g_Objects2[i]);
    Unknown414c30();
    Unknown55c820();
    Unknown466cf0();
    Unknown5a9370();
    Unknown413090();
    Unknown567600(0);
    ClipCursor(0);
    Unknown5ab250(0, 0);
}

// 0x4b4900
void Unknown4b4900(void)
{
    if (Unknown52ce00()) {
        if (++g_Unknown9f25a0 > 10)
            g_Unknown9f25a0 = 0;
    } else if (++g_Unknown9f259c > 10) {
        if (g_Unknown9f211c)
            g_Unknown9f211c = 0;
        else {
            g_Unknown9f211c = 1;
            g_Unknown9f259c = 0;
        }
    }
}

// 0x4b4960
void Unknown4b4960(void)
{
    Unknown480340();
}

// near: register allocation (retail keeps the mouse delta in esi and
// saves ebx only in the block that divides).
// 0x4b4970: one frame of the game. Returns 1 when it opened a menu.
int GameLoop(void)
{
    int x, y, dx, dy, n;
    int i;

    if (g_Unknowna03398 && g_Unknownf65504 && g_Unknown655d7c) {
        Unknown568fc0();
        if (Unknown4dc2b0()) {
            g_Unknown9f528c = 0;
            g_Unknown9fb14c = 0;
            g_Unknown9fb290 = 0;
            g_Unknown9f5294 = 0;
        } else {
            Unknown5678f0();
            x = g_MouseX * 4;
            y = g_MouseY * 4;
            n = g_Unknowna02248;
            dx = x / n;
            dy = y / n;
            n--;
            g_Unknown9fb14c = x - dx * n;
            g_Unknown9f528c = dx;
            g_Unknown9f5294 = y - dy * n;
            g_Unknown9fb290 = dy;
        }
    } else if (g_Unknowna0224c && g_Unknownf65504 && g_Unknown655d7c) {
        g_Unknown9f528c = g_Unknown9fb14c;
        g_Unknown9fb290 = g_Unknown9f5294;
    }
    g_MouseX = g_Unknown9f3750 + g_Unknown9f528c;
    g_MouseY = g_Unknown9fb280 + g_Unknown9fb290;
    g_Unknown9f3750 = g_Unknown9f528c;
    g_Unknown9fb280 = g_Unknown9fb290;
    if (CurrentMenu())
        return 1;
    Unknown431c90();
    if (!g_Unknown7c72bc) {
        Unknown443140(g_Unknown9f3748);
        g_Unknown9f3748 = 0;
        g_Frame++;
        if (!g_Unknown9dae0c)
            g_Unknown9dae0c = Unknown4c7b20();
    }
    Unknown428b00();
    if (g_Multiplayer && !g_Unknown7c72bc && !g_Unknown7c72c0 && !Unknown4a44f0()
        && g_Unknown9f3740 > 0)
        g_Unknown9f3740--;
    Unknown568fc0();
    if (!Unknown4dc2b0())
        Unknown461f90(g_Frame);
    Unknown4240c0();
    Unknown4be2b0();
    Unknown4be290();
    Unknown48b030();
    if (g_Multiplayer && !g_Unknown7c72bc)
        Unknown4aabd0();
    if (!Unknown425830() && (!g_IsServer || !g_Unknown9f3710)) {
        Unknown472ab0(g_Frame);
        Unknown444890();
    }
    Unknown4f69f0();
    if (g_Player)
        Unknown536f90(g_Player->pos.x, g_Player->pos.y, g_Player->pos.z);
    if (g_Unknown7c7248 == g_Unknown7c7246)
        Unknown4280f0();
    else
        Unknown428230();
    if (g_Unknown7f2dd4)
        Unknown43bd80();
    if (!g_Unknown7c72bc) {
        Unknown4c8df0();
        Unknown55c830(g_Frame);
        Unknown5432c0();
    }
    Unknown462c60();
    if (++g_Unknown9fb400 >= 62) {
        g_Unknown9f3724 = g_Unknown9f3720;
        g_Unknown9f3720 = 0;
        g_Unknown9fb400 -= 62;
        g_Unknown9f3734 = g_Unknownf655a8 - g_Unknown9f3728;
        g_Unknown9f3728 = g_Unknownf655a8;
        Unknown425810(&g_Unknown9f3738);
    }
    if (g_Unknowna0224c) {
        Unknown4bdbf0(g_Frame);
        Unknown449470(g_Frame);
    }
    g_Unknown9f372c++;
    if (g_GameState == 8)
        goto menu;
    if (g_GameState == 4) {
        if (!g_IsServer) {
            g_Unknown9f36b0 = 0;
            g_Unknown9f372c = 0;
            Unknown4bd850();
            Unknown5610b0();
            for (i = 0; i < 256; i++)
                FreeObject(&g_Objects[i]);
            for (i = 0; i < 1200; i++)
                FreeObject(&g_ObjectsB[i]);
            for (i = 0; i < 1200; i++)
                FreeObject(&g_Objects2[i]);
            Unknown414c30();
            Unknown55c820();
            if (g_Multiplayer)
                Unknown445090();
            g_Unknown9f209c = g_Unknownf65528;
            g_Unknown9f20a0 = g_Unknown95b850;
            if (!g_IsServer && g_Unknown9f72e0 == 1)
                g_Unknown9f2468 = g_Unknown9f3744;
            Unknown4da7a0();
            Unknown4a3180();
            Unknown4b9460(1);
            return 0;
        }
        if (!g_Multiplayer) {
menu:
            SetGameMenu("Game Loop");
            return 1;
        }
    }
    if (g_Unknown95baf0) {
        SetGameMenu(0);
        return 1;
    }
    if (!g_GameState)
        return 0;
    SetGameMenu("Post Menu");
    return 1;
}

// The texts of the game: the text of a key of a section of the string
// tables. With the flag 0x10000 of g_DebugFlags the game shows "&" for
// each text.

// 0x4b4dc0
char *GameText(char *section, char *key)
{
    static char none[] = "&";
    char **text;

    if (g_GameTexts) {
        if (g_DebugFlags & 0x10000)
            return none;
        text = (char **)TextFind(g_GameTexts, section, key);
        if (text && *text)
            return *text;
    }
    return g_EmptyText1;
}

// 0x4b4e10
char *MenuTextDefault(char *section, char *key, char *def)
{
    static char none[] = "&";
    char **text;

    if (g_MenuTexts) {
        if (g_DebugFlags & 0x10000)
            return none;
        text = (char **)TextFind(g_MenuTexts, section, key);
        if (text && *text)
            return *text;
    }
    return def;
}

// 0x4b4e50
char *MenuText(char *section, char *key)
{
    static char none[] = "&";
    char **text;

    if (g_MenuTexts) {
        if (g_DebugFlags & 0x10000)
            return none;
        text = (char **)TextFind(g_MenuTexts, section, key);
        if (text && *text)
            return *text;
    }
    return g_EmptyText2;
}

// 0x4b4ea0
char *GameText2(char *section, char *key)
{
    static char none[] = "&";
    char **text;

    if (g_GameTexts) {
        if (g_DebugFlags & 0x10000)
            return none;
        text = (char **)TextFind(g_GameTexts, section, key);
        if (text && *text)
            return *text;
    }
    return g_EmptyText3;
}

// 0x4b4ef0: the text of the second menu table (it tests the first).
char *MenuText2Default(char *section, char *key, char *def)
{
    static char none[] = "&";
    char **text;

    if (g_MenuTexts) {
        if (g_DebugFlags & 0x10000)
            return none;
        text = (char **)TextFind(g_MenuTexts2, section, key);
        if (text && *text)
            return *text;
    }
    return def;
}

// 0x4b4f40: the start of the menu "Game Loop".
void GameLoopInit(void)
{
    Unknown4b9460(0);
    g_Unknown9fb3f8 = 0;
}

// 0x4b4f60: starts the effects of the user points of the model of an
// object that have the name of its definition, or else its named effect.
void StartPointEffects(OBJECT *obj)
{
    MODEL *model;
    MODELPOINT *points;
    MODELPOINT *point;
    char *name;
    int i;
    int count;
    VECTOR v;
    PARTICLE p;

    model = obj->def->model;
    count = 0;
    if (model) {
        points = (MODELPOINT *)model->points;
        name = (char *)obj->def + 0x2b4;
        point = points;
        for (i = 0; i < model->numpoints; i++, point++) {
            memset(&p, 0, sizeof(p));
            p.unknown08 = (int)((char *)obj->def + 0x294);
            if (_stricmp(point->name, name))
                continue;
            if (!(obj->flags & 0x80000)) {
                if (obj->unknown12c)
                    PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
                else if (obj->def && obj->def->unknown184)
                    PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
                else
                    PlaceMatrix(OBJMATRIX(obj), &obj->place);
            }
            v.x = point->pos.x;
            v.y = point->pos.y;
            v.z = point->pos.z;
            TransformPoint(OBJMATRIX(obj), &v, &p.pos);
            v.x = point->dir.x;
            v.y = point->dir.y;
            v.z = point->dir.z;
            TransformDir(OBJMATRIX(obj), &v, &p.dir);
            p.type = 2;
            p.target = obj;
            obj->effect = SpawnParticle(&p, 0);
            count++;
        }
        if (count)
            goto done;
    }
    obj->effect = SpawnNamedEffect((int)obj, 0, obj->pos.x, obj->pos.y, obj->pos.z,
                                   (char *)obj->def + 0x294);
done:
    Unknown441a80(obj);
}

// 0x4b5100: the objects (things and vehicles) whose model has ... (+0xb8).
void Unknown4b5100(void)
{
    int i;
    OBJECT *obj;

    for (i = 0; i < g_NumObjectsB; i++) {
        obj = &g_ObjectsB[i];
        if (obj->used && obj->model && *(int *)((char *)obj->model + 0xb8))
            Unknown4ec190(obj);
    }
    for (i = 0; i < g_NumObjects2; i++) {
        obj = &g_Objects2[i];
        if (obj->used && obj->model && *(int *)((char *)obj->model + 0xb8))
            Unknown4ec190(obj);
    }
}

// Shows the progress of the load when show is not 0.
inline void LoadProgress(int value)
{
    Unknown568fc0();
    if (!Unknown5a9410())
        DrawLoadScreen(value);
}

// The index of an object in the object block.
#define OBJINDEX(obj) (((char *)(obj) - (char *)g_Objects) / sizeof(OBJECT))

// 0x4b5190: loads again the definitions of the objects of the mission
// and their models; show: show the progress.
void ReloadObjects(int show)
{
    int i;
    int item;
    int hide;
    OBJECT *obj;

    if (g_IsServer) {
        LoadItem(ItemIndex((int)(float)CharItem(5, 10)));
        LoadItem(ItemIndex((int)(float)CharItem(6, 10)));
        LoadItem(ItemIndex((int)(float)CharItem(7, 10)));
        LoadItem(ItemIndex((int)(float)CharItem(8, 10)));
        LoadItem(ItemIndex((int)(float)CharItem(9, 10)));
        LoadItem(ItemIndex((int)(float)CharItem(10, 10)));
        LoadItem(ItemIndex((int)(float)CharItem(11, 10)));
        LoadItem(ItemIndex((int)(float)CharItem(12, 10)));
    } else {
        switch (g_Unknown71571c) {
        case 1:
            item = ItemIndex((int)(float)CharItem(g_Character, 10));
            break;
        case 2:
            item = ItemIndex((int)(float)CharItem(g_Character, 12));
            break;
        default:
            item = ItemIndex((int)(float)CharItem(g_Character, 11));
            break;
        }
        LoadItem(item);
    }
    LoadItem(ItemIndex(0x85f));
    Unknown43d680();
    if (show)
        LoadProgress(g_LoadProgress);
    Unknown5382e0();
    if (show)
        LoadProgress(g_LoadProgress);
    Unknown467680();
    if (show)
        LoadProgress(g_LoadProgress);
    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++) {
        if (!obj->used)
            continue;
        hide = 0;
        if (!g_Multiplayer && !(obj->flags & 1) && (obj->flags & 0xc))
            hide = 1;
        LoadItem(obj->used);
        obj->def = OBJDEFAT(obj->used);
        obj->model = obj->def->model;
        obj->unknown2c = DEFFIELD(obj->def, 0xc0);
        OBJFIELD(obj, 0x30) = DEFFIELD(obj->def, 0xc4);
        OBJFIELD(obj, 0x154) = DEFFIELD(obj->def, 0x170);
        obj->health = obj->def->maxhealth;
        *(short *)((char *)obj + 0xe4) = *(short *)((char *)obj->def + 0x15e);
        Unknown441a80(obj);
        if (hide) {
            obj->flags &= ~0xc;
            obj->health = 0;
            Unknown423ab0(OBJINDEX(obj), 0, 1);
        }
    }
    if (show)
        LoadProgress(g_LoadProgress);
    for (i = 0, obj = g_Objects2; i < g_NumObjects2; i++, obj++) {
        if (!obj->used)
            continue;
        hide = 0;
        if (!g_Multiplayer && !(obj->flags & 1) && (obj->flags & 0xc))
            hide = 1;
        LoadItem(obj->used);
        obj->def = OBJDEFAT(obj->used);
        obj->model = obj->def->model;
        obj->unknown2c = DEFFIELD(obj->def, 0xc0);
        OBJFIELD(obj, 0x30) = DEFFIELD(obj->def, 0xc4);
        OBJFIELD(obj, 0x154) = DEFFIELD(obj->def, 0x170);
        obj->health = obj->def->maxhealth;
        *(short *)((char *)obj + 0xe4) = *(short *)((char *)obj->def + 0x15e);
        Unknown441a80(obj);
        if (hide) {
            obj->flags &= ~0xc;
            obj->health = 0;
            Unknown423ab0(OBJINDEX(obj), 0, 1);
        }
    }
    if (show)
        LoadProgress(g_LoadProgress);
    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++) {
        if (!obj->used)
            continue;
        hide = 0;
        if (!g_Multiplayer && !(obj->flags & 1) && (obj->flags & 0xc))
            hide = 1;
        if (obj->flags & 1)
            obj->used = ItemIndex((int)(float)CharItem(*((unsigned char *)obj + 0x244), 10));
        LoadItem(obj->used);
        obj->def = OBJDEFAT(obj->used);
        obj->model = obj->def->model;
        obj->unknown2c = DEFFIELD(obj->def, 0xc0);
        OBJFIELD(obj, 0x30) = DEFFIELD(obj->def, 0xc4);
        Unknown441ad0(obj);
        *(short *)((char *)obj + 0xe4) = *(short *)((char *)obj->def + 0x15e);
        if (*((char *)obj->def + 0x9c)) {
            LoadAnimMap((char *)obj->def + 0x9c, 0x2a5a8ead, 0);
            Unknown414840(obj->def->model);
            Unknown414840((MODEL *)DEFFIELD(obj->def, 0xc8));
            Unknown414960(obj);
        }
        Unknown441a80(obj);
        if (hide) {
            obj->flags &= ~0xc;
            obj->health = 0;
            Unknown423ab0(OBJINDEX(obj), 0, 1);
        }
    }
    if (Unknown444ff0())
        Unknown443730();
}

// 0x4b5740: starts the effects of the user points of all the things and
// vehicles whose definition names one.
void StartAllPointEffects(void)
{
    int i;

    for (i = 0; i < g_NumObjectsB; i++)
        if (g_ObjectsB[i].used && *((char *)g_ObjectsB[i].def + 0x294)
            && !(g_ObjectsB[i].def->flags & 2))
            StartPointEffects(&g_ObjectsB[i]);
    for (i = 0; i < g_NumObjects2; i++)
        if (g_Objects2[i].used && *((char *)g_Objects2[i].def + 0x294)
            && !(g_Objects2[i].def->flags & 2))
            StartPointEffects(&g_Objects2[i]);
}
