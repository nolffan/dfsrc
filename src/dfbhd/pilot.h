// pilot.h -- the files of package P4 (docs/DFBHD.md) other than the item
// definitions (items.h): the key names, the help and loadout menus, the
// pilot, the overlays and the game's start-up. Only the fields that the
// code uses are named; the others keep their offsets. The functions of
// the game have C linkage.

#ifndef PILOT_H
#define PILOT_H

#include <stdio.h>
#include "menu.h"
#include "world.h"

// A command of the keyboard (100 bytes): its category, its keys and its
// text. The defaults are a table of 768 (g_KeyCmdDefs, 0x627bf0, pilot.cpp);
// the help menu sorts a copy of them (g_HelpKeys, 0x8598a0).
struct KEYCMD {
    short id;                                   // +0x00, the command
    char unknown02[0x04 - 0x02];
    unsigned int flags;                         // +0x04
    unsigned char type;                         // +0x08, the help page: 0 none
    char unknown09[0x0c - 0x09];
    int order;                                  // +0x0c, on the page; 0 last
    short key;                                  // +0x10
    short key2;                                 // +0x12
    unsigned char button;                       // +0x14, of the mouse: 1..
    char unknown15;
    short key3;                                 // +0x16
    short key4;                                 // +0x18
    unsigned char button2;                      // +0x1a
    char text[0x43 - 0x1b];                     // +0x1b, the English text
    char name[0x64 - 0x43];                     // +0x43, the key of the text
};

// A page of the help menu (0x5c bytes): its title and its commands.
struct HELPPAGE {
    char title[0x50];                           // +0x00
    int type;                                   // +0x50
    int first;                                  // +0x54
    int last;                                   // +0x58
};

// The pages of the help menu (0x858d18).
struct HELP {
    int count;                                  // +0x00
    int page;                                   // +0x04, the page shown
    HELPPAGE pages[32];                         // +0x08
};

// An icon of the legend of the map (0x2c bytes; g_MapLegend, 0x626dc8).
struct LEGENDICON {
    char name[0x20];                            // +0x00, "" ends the table
    int frame;                                  // +0x20
    float size;                                 // +0x24
    unsigned char color[4];                     // +0x28
};

// A weapon of the loadouts (0x78 bytes; g_Loadouts, 0x870420, 60 of
// them). The menus use the fields from +0x20 (0x870440: selectable, text).
struct LOADOUT {
    char name[0x20];                            // +0x00
    int selectable;                             // +0x20
    int subclasses;                             // +0x24, the next ones go with it
    char *text;                                 // +0x28
    char desc[0x40];                            // +0x2c, the name of its description
    int wclass;                                 // +0x6c, 0 accessory, 1 primary, 2 secondary, 3 grenade
    unsigned int flags;                         // +0x70, of g_WeaponFlags
    unsigned int classes;                       // +0x74, the kinds of soldier (charfilter)
};

// A flag of the weapons by its name (8 bytes; g_WeaponFlags, 0x6425a8).
struct WEAPONFLAG {
    char *name;
    unsigned int flag;
};

// The data of a string of the string resources (string_Find).
struct STRINGDATA {
    char unknown00[0x24];
    char *text;                                 // +0x24
};

// SAVEGAME fields that menu.h does not name: the count of the saves of
// a mission, and the weapons that it gives (1).
#define MISSIONSAVES(m) (*(int *)((char *)(m) + 0x72c))
#define MISSIONWEAPON(m, i) (((int *)((char *)(m) + 0x61c))[i])

// The functions of a menu element, by its name (0x14 bytes).
struct ELEMFNS {
    char name[8];
    void *fn[3];
};

// A command that waits to be done (0x20 bytes).
struct CMD {
    int cmd;                                    // +0x00
    int target;                                 // +0x04
    int a;                                      // +0x08
    int b;                                      // +0x0c
    int c;                                      // +0x10
    char unknown14[0x20 - 0x14];
};

// The commands of a frame (0x8733f8, 0x878810).
struct CMDQUEUE {
    int count;
    CMD cmds[32];
};

// A command in the record file (0x14 bytes).
struct CMDREC {
    int cmd;
    int target;
    int a;
    int b;
    int c;
};

// A line of a log of text (0x80 bytes).
struct LOGLINE {
    char text[0x78];
    int color;                                  // +0x78
    int time;                                   // +0x7c, the frames that it stays
};

// A log of text (0x1404 bytes; four at 0x873800).
struct TEXTLOG {
    LOGLINE lines[40];
    int count;
};

// A text that the player said (0x44 bytes; the last 16 at 0x8723b8).
struct CHATLINE {
    unsigned int time;
    char text[0x40];
};

typedef void (*ASKFN)(char *text);

// The question of a text to the player (0x879a0c).
struct ASK {
    ASKFN fn;                                   // 0x879a0c
    int unknown04;
    char text[100];                             // 0x879a14, the answer
    char title[100];                            // 0x879a78
    char last[100];                             // 0x879adc, the last answer
    int active;                                 // 0x879b40, 1 a text, 3 the name of a save
    int max;                                    // 0x879b44
    int hist;                                   // 0x879b48, the line of the history (-1)
    int slot;                                   // 0x879b4c, the slot of the save
};

#include "gamefont.h"
struct VIEWPORT;
struct TOKENS;
struct BUTTONPRIM;
class GImage;

extern "C" {
// keynames.cpp
void KeyCmdName(KEYCMD *cmd, char *out);                     // 0x45c2b0
void KeyName(char *name, char *def, int key);                // 0x45c5f0

// helpmenu.cpp
void BuildHelpPage(void);                                    // 0x45dcc0
void TurnHelpPage(int next);                                 // 0x45de30
void BuildHelpPages(void);                                   // 0x45ded0
void InitHelp(void);                                         // 0x45e100
void DrawHudIcon(int x, int y, int w, int h, int angle, unsigned int color, int frame); // 0x45e170
void DrawMapLegend(int x, int y);                            // 0x45e250
void DrawHelp(void);                                         // 0x45e4c0

// loadout.cpp
void LoadLoadouts(void);                                     // 0x45e5e0
int FindLoadout(char *name);                                 // 0x45eac0
void SetLoadout(char *names);                                // 0x45eb10
void LoadoutTexts(char *names);                              // 0x45edb0
void LoadoutNames(char *out);                                // 0x45ef90
void LoadoutMenuStart(void);                                 // 0x45f230
void ClassLoadout(void);                                     // 0x45f2e0
void SelectLoadout(struct BUTTONPRIM *b, int i);             // 0x45f350
void NextLoadout(struct BUTTONPRIM *b, int *sel, int wclass, int dir); // 0x45f440
void LoadoutPrimary(struct BUTTONPRIM *b, int dir);          // 0x45f510
void LoadoutSecondary(struct BUTTONPRIM *b, int dir);        // 0x45f530
void LoadoutItem(struct BUTTONPRIM *b, int dir);             // 0x45f550
void LoadoutButtonName(struct BUTTONPRIM *b);                // 0x45f570
void LoadoutFromMission(struct BUTTONPRIM *b, int state);    // 0x45f5c0
void LoadoutClass(struct BUTTONPRIM *b, int state);          // 0x45f660
void LoadoutAvail(int *out, int *def, char *names);          // 0x45f6e0

// overlay.cpp
extern ASK g_Ask;                                            // 0x879a0c
extern CHATLINE g_ChatHist[16];                              // 0x8723b8
extern unsigned int g_LastChat;                              // 0x879b50
void ResetCommands(void);                                    // 0x462230
char *AskTitle(void);                                        // 0x462290
char *AskAnswer(void);                                       // 0x4622a0
void AskText(char *title, char *text, ASKFN fn, int max);    // 0x4622b0
void SortKeyCmds(void);                                      // 0x462790
int Asking(void);                                            // 0x462820
int CmdActive(int i);                                        // 0x462830
void ClipCursorToMenu(void);                                 // 0x4628b0
void ChatSend2(char *text);                                  // 0x4628f0
void ChatSend5(char *text);                                  // 0x4629a0
void ChatSend1(char *text);                                  // 0x462a50
void ChatSend7(char *text);                                  // 0x462b00
void ChatSend4(char *text);                                  // 0x462bb0
void TickTextLogs(void);                                     // 0x462c60
void ShowText(char *text, int color, int time);              // 0x462cb0
void Report(char *text, int color, int time);                // 0x462eb0
int ChatFilter(char *text);                                  // 0x463f50
void LoadPlayerRec(char *name);                              // 0x464060

// rcfile.cpp
void StartRecord(void);                                      // 0x464080
int CommandEvent(int event, int cmd, int a, int b, int c, int d, int joy); // 0x4640f0
void HideOverlays(void);                                     // 0x464310

// pilot.cpp
extern KEYCMD g_KeyCmdDefs[768];                             // 0x627bf0
extern ELEMFNS g_DefElemFns[2];                              // 0x63a7f0
extern int g_NumDefElemFns;                                  // 0x63a818
extern int g_CmdMode;                                        // 0x87a7c0
extern CMDQUEUE g_Cmds;                                      // 0x8733f8
extern CMDQUEUE g_Cmds2;                                     // 0x878810
extern FILE *g_CmdRecord;                                    // 0x87239c
extern FILE *g_CmdReplay;                                    // 0x8723a0
extern int g_NumHeldCmds;                                    // 0x872358
extern unsigned int g_AxisMask;                              // 0x87235c
extern int g_NumJoyCmds;                                     // 0x8737fc
extern int g_JoyCmds[];                                      // 0x879bbc
extern int g_HeldCmds[];                                     // 0x8727f8
extern unsigned char g_CmdFilter;                                     // 0x872398
extern TEXTLOG g_TextLogs[4];                                // 0x873800
void FindElemFns(char *name, char *elem);                    // 0x45f7e0
void SetCmdMode(int mode);                                   // 0x45f8b0
void QueueCommand(int cmd, int target, int a, int b, int c); // 0x45f8c0
void QueueCommand2(int cmd, int target, int a, int b, int c); // 0x45f9c0
int MouseCommand(int i, int target);                         // 0x45fa30
int JoyAxisCommand(int i, int target);                       // 0x45fae0
void JoyCommands(int target);                                // 0x45fbe0
void HeldKeyCommands(int target);                            // 0x45fd30
void ClearTextLogs(void);                                    // 0x4601b0
void StopReplay(void);                                       // 0x460200
void StopRecord(void);                                       // 0x460240

// other packages
void WritePlayerRec(void);                                   // 0x419250 (chardefs.cpp)
// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern "C++" CLIENTCLOCK g_Clock;                            // 0x7c72b8
#define g_Time7c72c8 (*(unsigned int *)((char *)&g_Clock + 0x10)) // 0x7c72c8
#define g_f65504 (g_Sys.active)                              // 0xf65504 (nlib.h)
// 0xf655e8: g_Mouse.buttons (nlib.h; the buttons of the mouse, not of a
// joystick).
#define g_JoyButtons (*(unsigned int *)&g_Mouse.buttons)
extern int g_CmdBuf[0x80];                                   // 0x872158
int BuildCharText(char *buf, int size, char c, char *s);     // 0x4230d0 (clientmsg.cpp)
void NetSend(int type, int a, int to, void *data, int len);  // 0x4238a0 (clientmsg.cpp)
void ReadPlayerRec(char *name);                              // 0x419180 (chardefs.cpp)
extern ELEMFNS g_ElemFns[];                                  // 0x63b418
extern int g_NumElemFns;                                     // 0x63b4f0
extern int g_MouseCount[][5];                                // 0x879b54
// The state of the keys: fields of g_Keys (keyboard.c, nlib.h).
#define g_KeyDown ((char *)g_Keys.down)                      // 0xf64ecc
#define g_KeyTime (g_Keys.unknown20c)                        // 0xf650cc
extern int g_95b9e4;                                         // 0x95b9e4
extern "C" WEAPONFLAG g_WeaponFlags[15];                         // 0x6425a8
extern int g_MultiPlayer;                                    // 0x95bafc
extern int g_a78f10;                                         // 0xa78f10
void changecharacter(struct BUTTONPRIM *b, int state);         // 0x4e77b0 (P8)
extern LEGENDICON g_MapLegend[];                             // 0x626dc8
extern unsigned int g_Time7c72d0;                            // 0x7c72d0
#define g_Time7c72d0 (*(unsigned int *)((char *)&g_Clock + 0x18)) // 0x7c72d0
extern GAMEFONT g_SmallFont;                                 // 0x95b9bc
char *MenuText(char *section, char *key);                    // 0x4b4e50 (gameloop.cpp)
void DrawTextBox3(VIEWPORT *view, int x, int y, int x2, int y2, char *text, int color); // 0x4b5b70
void ViewPoint(VIEWPORT *view, int *x, int *y);              // 0x52ced0 (P10)
void DrawTextAt(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6c10
void DrawTextAt2(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6c50
void DrawTextAt3(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6c90
void DrawFontText(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6cd0
extern "C++" void DrawFrameBox(float x1, float y1, float x2, float y2, int width, unsigned char alpha); // 0x50b780 (hudmisc.cpp)
void GImage_DrawScaled(GImage *img, int *rect, unsigned long color, int frame); // 0x5aceb0
char *MenuText2Default(char *section, char *key, char *def); // 0x4b4ef0 (gameloop.cpp)
}

extern LOADOUT g_Loadouts[60];                               // 0x870420 (loadout.cpp)
extern GAMEFONT g_GameFonts[4];                              // 0x95b9b0 (main.cpp)
#define g_SmallFont (g_GameFonts[1])                         // 0x95b9bc
// The settings of the game (links.cpp): C++ linkage.
extern int g_JoyOn;                                          // 0x9f20f0
extern int g_InvertAxis1;                                    // 0x9f20f4
extern int g_InvertAxis2;                                    // 0x9f20fc
extern int g_InvertAxis3;                                    // 0x9f2104
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_9f2194;                                         // 0x9f2194
// gameloop.cpp: C++ linkage.
extern int g_ReportColor;                                    // 0x9f3660
extern int g_ChatColor;                                      // 0x9f3668
extern int g_TeamColor;                                      // 0x9f366c
extern int g_TextColor;                                      // 0x9f3690
extern int g_Unknown9f36a4;                                  // 0x9f36a4
extern int g_Unknown9f36a8;                                  // 0x9f36a8
extern int g_Unknown9f36ac;                                  // 0x9f36ac
extern int g_Unknown9f36b0;                                  // 0x9f36b0
extern int g_ShowHelp;                                       // 0x9f36b4
extern int g_ShowLegend;                                     // 0x9f36b8
extern int g_ShowMap;                                        // 0x9f36bc
extern int g_Unknown9f36c0;                                  // 0x9f36c0
extern int g_Unknown9f36c4;                                  // 0x9f36c4
extern int g_Unknown9f36cc;                                  // 0x9f36cc
extern int g_Unknown9f36d0;                                  // 0x9f36d0
extern int g_Unknown9f36d4;                                  // 0x9f36d4
extern int g_ViewTop;                                        // 0x9f36e8
extern int g_ViewBottom;                                     // 0x9f36ec
extern int g_Frame;                                          // 0x9f374c
extern VIEWPORT g_Viewport;                                  // 0x9f72c0

// glib.cpp: C++ linkage.
void Ghw_SetZ(float z);                                      // 0x5a9d50

extern GImage *g_HudImage1;                                  // 0xbeb050 (hud.cpp)

#endif
